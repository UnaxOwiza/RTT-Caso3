// ReceptorMetricas.ned
simple ReceptorMetricas
{
    parameters:
        @signal[retardoVoip](type=simtime_t);
        @signal[retardoVideo](type=simtime_t);
        @signal[retardoDatos](type=simtime_t);

        @signal[jitterVoip](type=simtime_t);
        @signal[jitterVideo](type=simtime_t);
        @signal[jitterDatos](type=simtime_t);

        @statistic[retardoVoip](title="Retardo VoIP"; unit=s; record=vector,mean,max,min);
        @statistic[retardoVideo](title="Retardo Video"; unit=s; record=vector,mean,max,min);
        @statistic[retardoDatos](title="Retardo Datos"; unit=s; record=vector,mean,max,min);

        @statistic[jitterVoip](title="Jitter VoIP"; unit=s; record=vector,mean,max);
        @statistic[jitterVideo](title="Jitter Video"; unit=s; record=vector,mean,max);
        @statistic[jitterDatos](title="Jitter Datos"; unit=s; record=vector,mean,max);

        @display("i=block/sink");
    gates:
        input in;
}