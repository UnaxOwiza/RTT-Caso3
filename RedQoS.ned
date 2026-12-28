// RedQoS.ned
import ned.DatarateChannel;

channel CanalCuelloBotella extends DatarateChannel
{
    datarate = default(1Mbps);
    delay = default(5ms);
}

network RedQoS
{
    @display("bgb=650,350");
    submodules:
        fuenteVoip: FuenteTrafico {
            clase = 0;
            tipoTrafico = "CBR";
            @display("p=100,80");
        }
        fuenteVideo: FuenteTrafico {
            clase = 1;
            tipoTrafico = "RAFAGAS";
            @display("p=100,175");
        }
        fuenteDatos: FuenteTrafico {
            clase = 2;
            tipoTrafico = "POISSON";
            @display("p=100,270");
        }
        router: RouterQoS {
            @display("p=320,175");
        }
        receptor: ReceptorMetricas {
            @display("p=540,175");
        }
    connections:
        fuenteVoip.out --> router.in++;
        fuenteVideo.out --> router.in++;
        fuenteDatos.out --> router.in++;
        router.out --> CanalCuelloBotella --> receptor.in;
}