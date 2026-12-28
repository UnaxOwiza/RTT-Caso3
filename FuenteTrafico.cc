// FuenteTrafico.cc
#include <omnetpp.h>
#include <string>
#include "PaqueteQoS_m.h"

using namespace omnetpp;

class FuenteTrafico : public cSimpleModule
{
  private:
    cMessage *timerEnvio = nullptr;
    int clase = 0;
    std::string tipoTrafico;
    double tiempoEntrePaquetes = 0.0;
    int tamanoPaquete = 0;
    int paquetesPorRafaga = 0;
    double tiempoEntreRafagas = 0.0;
    double tiempoEnRafaga = 0.0;

    int seqNum = 0;
    int enRafagaRestantes = 0;
    long paquetesGenerados = 0;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;

  public:
    virtual ~FuenteTrafico();
};

Define_Module(FuenteTrafico);

FuenteTrafico::~FuenteTrafico()
{
    cancelAndDelete(timerEnvio);
}

void FuenteTrafico::initialize()
{
    clase = par("clase");
    tipoTrafico = par("tipoTrafico").stdstringValue();
    tiempoEntrePaquetes = par("tiempoEntrePaquetes").doubleValue();
    tamanoPaquete = par("tamanoPaquete");
    paquetesPorRafaga = par("paquetesPorRafaga");
    tiempoEntreRafagas = par("tiempoEntreRafagas").doubleValue();
    tiempoEnRafaga = par("tiempoEnRafaga").doubleValue();

    enRafagaRestantes = paquetesPorRafaga;
    timerEnvio = new cMessage("timerEnvio");

    simtime_t inicio = par("tiempoInicio").doubleValue();
    if (tipoTrafico == "POISSON") {
        inicio += exponential(tiempoEntrePaquetes);
    }
    scheduleAt(inicio, timerEnvio);
}

void FuenteTrafico::handleMessage(cMessage *msg)
{
    if (msg != timerEnvio) {
        delete msg;
        return;
    }

    // 1. Crear y etiquetar el paquete
    const char *nombre = (clase == 0) ? "VoIP" : ((clase == 1) ? "Video" : "Datos");
    PaqueteQoS *pkt = new PaqueteQoS(nombre);
    pkt->setClase(clase);
    pkt->setSeqNum(seqNum++);
    pkt->setTiempoCreacion(simTime());
    pkt->setByteLength(tamanoPaquete);

    // 2. Enviar hacia el router
    send(pkt, "out");
    paquetesGenerados++;

    // 3. Programar el siguiente envio segun el patron de trafico
    simtime_t siguiente;
    if (tipoTrafico == "CBR") {
        siguiente = simTime() + tiempoEntrePaquetes;
    }
    else if (tipoTrafico == "POISSON") {
        siguiente = simTime() + exponential(tiempoEntrePaquetes);
    }
    else if (tipoTrafico == "RAFAGAS") {
        enRafagaRestantes--;
        if (enRafagaRestantes > 0) {
            siguiente = simTime() + tiempoEnRafaga;
        }
        else {
            enRafagaRestantes = paquetesPorRafaga;
            siguiente = simTime() + exponential(tiempoEntreRafagas);
        }
    }
    else {
        error("Tipo de trafico desconocido: %s", tipoTrafico.c_str());
    }

    scheduleAt(siguiente, timerEnvio);
}

void FuenteTrafico::finish()
{
    recordScalar("paquetesGenerados", paquetesGenerados);
}
