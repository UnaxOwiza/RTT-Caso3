# Evaluación de Calidad de Servicio (QoS) con Colas Diferenciadas

Proyecto Caso 3 de la asignatura **Rendimiento en Redes de Telecomunicación**.

**Autores:**
- Unax Oguiza Gago
- Javier Pérez Bóveda
- Mikel Gómez Lamiquiz

## Descripción

Simulador desarrollado desde cero en **OMNeT++** que modela un enlace cuello de botella compartido (**1 Mbps**, retardo de propagación de **5 ms**) al que convergen tres flujos simultáneos de tráfico:

- **Voz (VoIP, clase 0):** tráfico constante (CBR), paquetes de 200 B cada 0,01 s (~160 kbps).
- **Vídeo (clase 1):** tráfico a ráfagas de 5 paquetes de 1000 B (cada 2 ms) con pausas exponenciales de media 72 ms (~500 kbps).
- **Datos (clase 2):** tráfico Poisson, paquetes de 1500 B con cuatro niveles de carga (`intervaloDatos` = 0,06 s, 0,03 s, 0,02 s y 0,015 s; ~200 a ~800 kbps).

El router implementa y compara cuatro disciplinas de planificación con una memoria total fija de 90 paquetes:
- **FIFO:** cola única compartida de 90 paquetes.
- **PQ (Priority Queuing):** 3 colas de 30 paquetes con prioridad estricta (Voz > Vídeo > Datos).
- **RR (Round Robin):** 3 colas de 30 paquetes atendidas por turnos rotatorios.
- **WFQ (Weighted Fair Queuing):** 3 colas de 30 paquetes con pesos 50 % Voz, 30 % Vídeo y 20 % Datos (implementado mediante reloj virtual / SCFQ).

## Estructura del repositorio

- `PaqueteQoS.msg`: definición del mensaje con clase de tráfico, número de secuencia y marca temporal de creación.
- `FuenteTrafico.ned` / `FuenteTrafico.cc`: generador configurable para tráfico CBR, a ráfagas y Poisson.
- `RouterQoS.ned` / `RouterQoS.cc`: clasificador, gestión de colas, contabilización de pérdidas y planificadores FIFO, PQ, RR y WFQ.
- `ReceptorMetricas.ned` / `ReceptorMetricas.cc`: registro de retardo extremo a extremo, jitter y throughput por clase.
- `RedQoS.ned`: topología de red y canal cuello de botella (`CanalCuelloBotella`).
- `omnetpp.ini`: parámetros de los escenarios, configuraciones (`FIFO`, `RR`, `PQ`, `WFQ`), niveles de carga y repeticiones (`repeat = 5`, `sim-time-limit = 60s`).
- `results.zip`: resultados de las 80 simulaciones (`.sca`, `.vec`, `.vci`) y el archivo de análisis `AnalisisQoS.anf` con todas las gráficas de la memoria.

## Cómo compilar y ejecutar en OMNeT++

1. Clonar o descargar este repositorio.
2. En OMNeT++ IDE: **File → Import → General → Existing Projects into Workspace** y seleccionar la carpeta del proyecto.
3. Compilar el proyecto (**Project → Build Project**). Esto genera automáticamente `PaqueteQoS_m.cc/.h` y el ejecutable.
4. Ejecutar `omnetpp.ini` (**Run As → OMNeT++ Simulation**) eligiendo la configuración deseada (`FIFO`, `RR`, `PQ` o `WFQ`).

## Ver los resultados y gráficas sin re-simular

1. Descomprimir `results.zip` en la raíz del proyecto de modo que quede la carpeta `results/` con los archivos `.sca`, `.vec`, `.vci` y `AnalisisQoS.anf`.
2. Abrir `results/AnalisisQoS.anf` desde OMNeT++ IDE para visualizar las 14 gráficas incluidas en el informe.
