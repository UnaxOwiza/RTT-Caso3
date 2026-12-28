// FuenteTrafico.ned
simple FuenteTrafico
{
    parameters:
        int clase;                                           // 0=VoIP, 1=Video, 2=Datos
        string tipoTrafico = default("CBR");                 // "CBR", "RAFAGAS", "POISSON"
        double tiempoEntrePaquetes @unit(s) = default(0.02s);
        int tamanoPaquete @unit(B) = default(200B);
        int paquetesPorRafaga = default(5);                  // Solo para RAFAGAS
        double tiempoEntreRafagas @unit(s) = default(0.072s);// Silencio medio entre rafagas
        double tiempoEnRafaga @unit(s) = default(0.002s);    // Separacion entre paquetes de una rafaga
        double tiempoInicio @unit(s) = default(0s);
        @display("i=block/source");
    gates:
        output out;
}
