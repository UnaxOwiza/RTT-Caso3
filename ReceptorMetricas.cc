// ReceptorMetricas.cc
#include <omnetpp.h>
#include "PaqueteQoS_m.h"

using namespace omnetpp;

class ReceptorMetricas : public cSimpleModule
{
  private:
    simsignal_t retardoSignal[3];
    simsignal_t jitterSignal[3];

    simtime_t ultimoRetardo[3];
    bool tieneAnterior[3] = {false, false, false};

    long recibidos[3] = {0, 0, 0};
    double bytesRecibidos[3] = {0.0, 0.0, 0.0};

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
};

Define_Module(ReceptorMetricas);

void ReceptorMetricas::initialize()
{
    retardoSignal[0] = registerSignal("retardoVoip");
    retardoSignal[1] = registerSignal("retardoVideo");
    retardoSignal[2] = registerSignal("retardoDatos");

    jitterSignal[0] = registerSignal("jitterVoip");
    jitterSignal[1] = registerSignal("jitterVideo");
    jitterSignal[2] = registerSignal("jitterDatos");
}

void ReceptorMetricas::handleMessage(cMessage *msg)
{
    PaqueteQoS *pkt = check_and_cast<PaqueteQoS *>(msg);
    int c = pkt->getClase();

    simtime_t retardo = simTime() - pkt->getTiempoCreacion();
    emit(retardoSignal[c], retardo);

    if (tieneAnterior[c]) {
        simtime_t diff = (retardo >= ultimoRetardo[c])
                             ? (retardo - ultimoRetardo[c])
                             : (ultimoRetardo[c] - retardo);
        emit(jitterSignal[c], diff);
    }

    ultimoRetardo[c] = retardo;
    tieneAnterior[c] = true;

    recibidos[c]++;
    bytesRecibidos[c] += pkt->getByteLength();

    delete pkt;
}

void ReceptorMetricas::finish()
{
    double duracion = simTime().dbl();

    recordScalar("recibidosVoip", recibidos[0]);
    recordScalar("recibidosVideo", recibidos[1]);
    recordScalar("recibidosDatos", recibidos[2]);

    if (duracion > 0) {
        recordScalar("throughputVoip_bps", (bytesRecibidos[0] * 8.0) / duracion);
        recordScalar("throughputVideo_bps", (bytesRecibidos[1] * 8.0) / duracion);
        recordScalar("throughputDatos_bps", (bytesRecibidos[2] * 8.0) / duracion);
    }
}
