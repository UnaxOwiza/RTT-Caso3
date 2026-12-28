// PaqueteQoS.msg
packet PaqueteQoS {
    int clase;                // 0 = VoIP, 1 = Video, 2 = Datos
    int seqNum;               // Numero de secuencia por fuente
    simtime_t tiempoCreacion; // Instante exacto de creacion
}