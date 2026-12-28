// RouterQoS.cc
#include <omnetpp.h>
#include <string>
#include <queue>
#include <algorithm>
#include "PaqueteQoS_m.h"

using namespace omnetpp;

class RouterQoS : public cSimpleModule
{
  private:
    std::string disciplina;
    int capacidadCola = 30;
    double pesos[3] = {0.5, 0.3, 0.2};

    cQueue colaFifo;
    cQueue colas[3];
    cMessage *finTransmision = nullptr;

    // Estado para Round Robin
    int turnoRR = 0;

    // Estado para WFQ (Self-Clocked Fair Queueing)
    double tiempoVirtual = 0.0;
    double ultimoFinishTag[3] = {0.0, 0.0, 0.0};
    std::queue<double> finishTags[3];

    // Metricas de perdidas y ocupacion
    long perdidos[3] = {0, 0, 0};
    long transmitidos[3] = {0, 0, 0};
    simsignal_t longColaSignal[3];

    void encolarPaquete(PaqueteQoS *pkt);
    PaqueteQoS *seleccionarSiguientePaquete();
    void intentarEnviar();

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

  public:
    virtual ~RouterQoS();
};

Define_Module(RouterQoS);

RouterQoS::~RouterQoS()
{
    cancelAndDelete(finTransmision);
    while (!colaFifo.isEmpty()) {
        delete colaFifo.pop();
    }
    for (int i = 0; i < 3; i++) {
        while (!colas[i].isEmpty()) {
            delete colas[i].pop();
        }
    }
}

void RouterQoS::initialize()
{
    disciplina = par("disciplina").stdstringValue();
    capacidadCola = par("capacidadCola");
    pesos[0] = par("pesoVoip");
    pesos[1] = par("pesoVideo");
    pesos[2] = par("pesoDatos");

    longColaSignal[0] = registerSignal("longCola0");
    longColaSignal[1] = registerSignal("longCola1");
    longColaSignal[2] = registerSignal("longCola2");

    finTransmision = new cMessage("finTransmision");
}

void RouterQoS::encolarPaquete(PaqueteQoS *pkt)
{
    int c = pkt->getClase();
    if (c < 0 || c > 2) {
        error("Clase de paquete invalida: %d", c);
    }

    if (disciplina == "FIFO") {
        if (colaFifo.getLength() >= capacidadCola * 3) {
            perdidos[c]++;
            delete pkt;
            return;
        }
        colaFifo.insert(pkt);
        emit(longColaSignal[0], (long)colaFifo.getLength());
    }
    else {
        if (colas[c].getLength() >= capacidadCola) {
            perdidos[c]++;
            delete pkt;
            return;
        }
        colas[c].insert(pkt);

        if (disciplina == "WFQ") {
            double startTag = std::max(tiempoVirtual, ultimoFinishTag[c]);
            double fTag = startTag + ((double)pkt->getByteLength() / pesos[c]);
            ultimoFinishTag[c] = fTag;
            finishTags[c].push(fTag);
        }

        emit(longColaSignal[c], (long)colas[c].getLength());
    }
}

PaqueteQoS *RouterQoS::seleccionarSiguientePaquete()
{
    if (disciplina == "FIFO") {
        if (colaFifo.isEmpty()) return nullptr;
        PaqueteQoS *pkt = check_and_cast<PaqueteQoS *>(colaFifo.pop());
        emit(longColaSignal[0], (long)colaFifo.getLength());
        return pkt;
    }

    if (disciplina == "PQ") {
        for (int c = 0; c < 3; c++) {
            if (!colas[c].isEmpty()) {
                PaqueteQoS *pkt = check_and_cast<PaqueteQoS *>(colas[c].pop());
                emit(longColaSignal[c], (long)colas[c].getLength());
                return pkt;
            }
        }
        return nullptr;
    }

    if (disciplina == "RR") {
        for (int k = 0; k < 3; k++) {
            int idx = (turnoRR + k) % 3;
            if (!colas[idx].isEmpty()) {
                turnoRR = (idx + 1) % 3;
                PaqueteQoS *pkt = check_and_cast<PaqueteQoS *>(colas[idx].pop());
                emit(longColaSignal[idx], (long)colas[idx].getLength());
                return pkt;
            }
        }
        return nullptr;
    }

    if (disciplina == "WFQ") {
        int mejorClase = -1;
        double menorTag = 0.0;

        for (int c = 0; c < 3; c++) {
            if (!colas[c].isEmpty()) {
                double tagActual = finishTags[c].front();
                if (mejorClase == -1 || tagActual < menorTag) {
                    menorTag = tagActual;
                    mejorClase = c;
                }
            }
        }

        if (mejorClase == -1) {
            // Todas las colas vacias: reiniciamos el reloj virtual
            tiempoVirtual = 0.0;
            ultimoFinishTag[0] = ultimoFinishTag[1] = ultimoFinishTag[2] = 0.0;
            return nullptr;
        }

        tiempoVirtual = menorTag;
        finishTags[mejorClase].pop();
        PaqueteQoS *pkt = check_and_cast<PaqueteQoS *>(colas[mejorClase].pop());
        emit(longColaSignal[mejorClase], (long)colas[mejorClase].getLength());
        return pkt;
    }

    error("Disciplina desconocida: %s", disciplina.c_str());
    return nullptr;
}

void RouterQoS::intentarEnviar()
{
    if (finTransmision->isScheduled()) {
        return; // El enlace cuello de botella esta ocupado transmitiendo
    }

    PaqueteQoS *pkt = seleccionarSiguientePaquete();
    if (pkt == nullptr) {
        return; // No hay paquetes esperando
    }

    transmitidos[pkt->getClase()]++;
    send(pkt, "out");

    // Programar el aviso justo cuando el canal termine de transmitir el paquete
    cChannel *canal = gate("out")->getTransmissionChannel();
    if (canal != nullptr) {
        simtime_t tFin = canal->getTransmissionFinishTime();
        scheduleAt(tFin, finTransmision);
    }
}

void RouterQoS::handleMessage(cMessage *msg)
{
    if (msg == finTransmision) {
        intentarEnviar();
    }
    else {
        PaqueteQoS *pkt = check_and_cast<PaqueteQoS *>(msg);
        encolarPaquete(pkt);
        intentarEnviar();
    }
}

void RouterQoS::finish()
{
    recordScalar("perdidosVoip", perdidos[0]);
    recordScalar("perdidosVideo", perdidos[1]);
    recordScalar("perdidosDatos", perdidos[2]);
    recordScalar("perdidosTotales", perdidos[0] + perdidos[1] + perdidos[2]);

    recordScalar("transmitidosVoip", transmitidos[0]);
    recordScalar("transmitidosVideo", transmitidos[1]);
    recordScalar("transmitidosDatos", transmitidos[2]);

    const char *nombresPct[3] = {
        "tasaPerdidaVoip_pct",
        "tasaPerdidaVideo_pct",
        "tasaPerdidaDatos_pct"
    };

    long totalPerdidos = 0;
    long totalLlegados = 0;

    for (int i = 0; i < 3; i++) {
        long llegados = perdidos[i] + transmitidos[i];
        double pct = (llegados > 0) ? (100.0 * perdidos[i] / llegados) : 0.0;
        recordScalar(nombresPct[i], pct);
        totalPerdidos += perdidos[i];
        totalLlegados += llegados;
    }

    double pctTotal = (totalLlegados > 0) ? (100.0 * totalPerdidos / totalLlegados) : 0.0;
    recordScalar("tasaPerdidaTotal_pct", pctTotal);
}
