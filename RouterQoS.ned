// RouterQoS.ned
simple RouterQoS
{
    parameters:
        string disciplina = default("FIFO"); // "FIFO", "RR", "PQ", "WFQ"
        int capacidadCola = default(30);     // Paquetes maximos por cola (en FIFO: 3 * capacidadCola)
        double pesoVoip = default(0.5);
        double pesoVideo = default(0.3);
        double pesoDatos = default(0.2);

        @signal[longCola0](type=long);
        @signal[longCola1](type=long);
        @signal[longCola2](type=long);
        @statistic[longCola0](title="Ocupacion Cola 0 (VoIP / FIFO)"; record=vector,mean,max);
        @statistic[longCola1](title="Ocupacion Cola 1 (Video)"; record=vector,mean,max);
        @statistic[longCola2](title="Ocupacion Cola 2 (Datos)"; record=vector,mean,max);

        @display("i=abstract/router");
    gates:
        input in[];
        output out;
}