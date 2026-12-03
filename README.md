# PackIA | Estación 6
## Sistema de transporte inteligente de frutas

**Proyecto universitario · Coquimbo · 2026**

La Estación 6 se encarga de desarrollar una correa transportadora para trasladar las frutas entre los módulos de PackIA, proporcionando pausas para que las demás estaciones puedan obtener información del producto. El sistema utiliza Arduino para controlar el movimiento y detectar posibles anomalías mediante un sensor de luz LDR y una alarma sonora.

**Estado al 3 de diciembre de 2026:** estructura física construida, montaje electrónico documentado y programa de control con aprendizaje estadístico disponible. La calibración, las pruebas de funcionamiento y la sincronización con las demás estaciones requieren validación física.

![Prototipo de correa transportadora](Evidencias/Prototipo_fisico/correa_2026-12-03.webp)

## Objetivos

- Transportar la fruta entre las estaciones de PackIA.
- Automatizar el avance de la correa y las pausas de análisis de cinco segundos.
- Identificar condiciones anómalas utilizando la señal del LDR.
- Alertar mediante un buzzer y detener el motor ante una condición irregular.
- Aprender referencias de funcionamiento normal mediante ciclos supervisados.

## Componentes

| Componente | Función |
| --- | --- |
| Arduino Uno R3 (código compatible con Nano clásico) | Control y procesamiento |
| Puente H L298N | Control del motor DC |
| Motor DC | Movimiento de la correa |
| LDR y resistencia | Medición de iluminación y detección del paso |
| Buzzer | Alertas sonoras |
| Protoboard y cables | Interconexión electrónica |
| Fuente de alimentación | Energía del motor; verificar tensión y corriente nominales |
| Estructura, rodillos y banda | Transporte físico |

![Montaje electrónico](Evidencias/Prototipo_fisico/montaje_electronico.webp)

## Funcionamiento

1. Al encender, el motor permanece detenido.
2. Se calibra el sensor con el haz libre y tapado.
3. Se ejecutan y aceptan al menos cinco ciclos normales de aprendizaje.
4. En modo automático, la correa avanza durante tres segundos (valor provisional) y comprueba que haya ocurrido un único paso de fruta.
5. Se detiene cinco segundos para permitir el análisis de los demás módulos.
6. Si las lecturas son normales, comienza otro ciclo. Si se detecta una anomalía, se detiene el motor y se activa la alarma hasta su reconocimiento.

```mermaid
flowchart TD
    A[Motor detenido] --> B[Calibrar LDR]
    B --> C[Aprender y aceptar 5 o más ciclos]
    C --> D[Iniciar modo automático]
    D --> E[Avanzar y detectar paso]
    E --> F{Paso normal?}
    F -- Sí --> G[Pausa de 5 segundos]
    G --> H{Luz y posición normales?}
    H -- Sí --> E
    F -- No --> I[Detener motor y activar buzzer]
    H -- No --> I
    I --> J[Revisión y reconocimiento manual]
    J --> A
```

## Aprendizaje estadístico y detección de anomalías

El código implementa el algoritmo incremental de **Welford**, que calcula la media y desviación estándar de la duración del paso de la fruta y de la iluminación durante la pausa. Con esto se construye un perfil de comportamiento normal sin guardar todas las muestras. Los ciclos de aprendizaje se validan manualmente y los valores se conservan en la memoria EEPROM del Arduino.

Este mecanismo constituye una aproximación a la detección inteligente de anomalías basada en estadística y reglas; no corresponde a una red neuronal ni a un modelo de visión artificial.

| Alerta | Condición sospechada |
| --- | --- |
| Posición | Haz bloqueado en una posición esperada libre |
| Atasco | Bloqueo prolongado durante el avance |
| Ausencia | No se registra un paso de fruta durante el avance |
| Sensor | Iluminación fuera de la referencia esperada |
| Irregular | Duración anómala o múltiples pasos |

El LDR no identifica directamente la causa física; las alertas requieren inspección. El sistema no mide posición absoluta ni recibe confirmación de los demás módulos.

## Evolución del proyecto

| Etapa | Evidencia |
| --- | --- |
| Diseño y planificación | [Plan de construcción](Plan%20de%20Construcci%C3%B3n.txt), [medidas de estructura](Medidas%20Circuito.txt) |
| Simulación | [Enlace a Tinkercad](Link-Tinkercad-Prototipo.txt), [primer código](codigo/Codigo-Tinker-Propotipo-Arduino.txt), [segundo código](codigo/C%C3%B3digo%20Tinker%20Prototipo%202.txt) |
| Diseño mecánico | [Modelo 3D](modelo3D.txt), [medidas electrónicas](Medidas%20Elementos%20Circuito.txt) |
| Primer montaje | [Evidencias iniciales](Evidencias/), [sketch inicial](Evidencias/Prototipo1.ino) |
| Construcción física | [Fotografías del 2 y 3 de diciembre](Evidencias/Prototipo_fisico/) |
| Control inteligente | [Código Arduino actual](codigo/estacion6/estacion6.ino) |
| Validación | [Protocolo de pruebas](Documentacion/Pruebas.md) |

## Documentación técnica

- [Configuración y calibración](Documentacion/Manual.md)
- [Modelo estadístico y limitaciones](Documentacion/Deteccion_anomalias.md)
- [Pruebas de funcionamiento](Documentacion/Pruebas.md)
- [Presentación de avance](PackIA_Estacion6_Presentacion.html)

## Próximos pasos

- Calibrar el sensor en condiciones reales y ajustar el tiempo de avance a la distancia entre estaciones.
- Verificar la respuesta del motor y el buzzer.
- Registrar las pruebas de transporte con fruta y de detección de anomalías.
- Integrar y verificar la coordinación con las demás estaciones de PackIA.

**Seguridad:** utilizar una fuente protegida, verificar cableado con la alimentación desconectada y mantener los terminales de red cubiertos. El control por software no sustituye una parada de emergencia física.
