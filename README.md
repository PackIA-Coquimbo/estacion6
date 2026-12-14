# PackIA | Estación 6
## Sistema de transporte inteligente de frutas

**Proyecto universitario · Coquimbo · 2026**

La Estación 6 se encarga de desarrollar una correa transportadora para trasladar las frutas entre los módulos de PackIA, proporcionando pausas para que las demás estaciones puedan obtener información del producto. El sistema utiliza Arduino para controlar el movimiento y detectar posibles anomalías mediante un sensor de luz LDR y una alarma sonora.

**Estado al 11 de diciembre de 2026:** modelo final construido e instalado sobre su estructura, con la caja de control cerrada (fuente de 12 V, Arduino Uno, puente H y protoboard). La cinta avanza de forma automática, se detiene 5 segundos cada vez que una fruta corta el haz de luz del LDR y activa una alarma sonora si el haz sigue bloqueado al reanudar. El proyecto se presenta en la muestra **ICCI CREA 2026** el 16 de diciembre ([póster](Poster/Poster_PackIA_Estacion6_ICCI_CREA_2026.pdf)).

![Modelo final de la correa transportadora](Evidencias/Prototipo_fisico/modelo_final_correa_2026-12-11.webp)

## Modelo final (11 de diciembre)

| Correa y estructura | Caja de control |
| --- | --- |
| ![Vista general](Evidencias/Prototipo_fisico/modelo_final_vista_general_2026-12-11.webp) | ![Caja de control](Evidencias/Prototipo_fisico/modelo_final_caja_control_2026-12-11.webp) |

![Motor, soporte del sensor y caja de control](Evidencias/Prototipo_fisico/modelo_final_motor_y_sensor_2026-12-11.webp)

### Lógica de control final

![Diagrama de flujo del control](Documentacion/diagrama_flujo_control.png)

1. Al encender, el Arduino mide la luz ambiente durante 2 segundos y emite un pitido.
2. Espera a que el LDR reciba el haz de luz y pone en marcha la cinta.
3. Si una fruta corta el haz durante más de 50 ms, el motor se detiene **5 segundos** para que las demás estaciones analicen el producto.
4. El motor se reanuda. Si la luz vuelve, la cinta sigue avanzando con normalidad.
5. Si la luz **no** vuelve en 1 segundo (fruta atascada o sensor bloqueado), el motor se detiene y el buzzer pita cada segundo hasta que el haz quede libre; entonces la cinta retoma el avance.

Código: [`codigo/estacion6/estacion6.ino`](codigo/estacion6/estacion6.ino).

## Objetivos

- Transportar la fruta entre las estaciones de PackIA.
- Automatizar el avance de la correa y las pausas de análisis de cinco segundos.
- Detectar el paso de cada fruta con un sensor LDR y un haz de luz.
- Detener el motor y alertar con un buzzer cuando el haz queda bloqueado.

## Componentes

| Componente | Función |
| --- | --- |
| Arduino Uno R3 (código compatible con Nano clásico) | Control y procesamiento |
| Puente H L298N | Control del motor DC |
| Motor DC | Movimiento de la correa |
| LDR, resistencia y fuente de luz | Haz de luz que la fruta interrumpe al pasar |
| Buzzer | Alertas sonoras |
| Protoboard y cables | Interconexión electrónica |
| Fuente de 12 V | Energía del motor |
| Estructura, rodillos y banda | Transporte físico |

![Montaje electrónico](Evidencias/Prototipo_fisico/montaje_electronico.webp)

## Conexiones

| Arduino | Señal |
| --- | --- |
| D9 (PWM) | ENB del L298N (velocidad, PWM 200) |
| D8 | IN3 del L298N |
| D7 | IN4 del L298N |
| D4 | Buzzer |
| A0 | Divisor de tensión del LDR |
| GND | Tierra común con el L298N y la fuente |

## Parámetros

| Constante | Valor | Uso |
| --- | --- | --- |
| `VELOCIDAD` | 200 / 255 | PWM del motor |
| `TIEMPO_PARADA` | 5000 ms | Pausa al detectar una fruta |
| `TIEMPO_GRACIA` | 1000 ms | Tiempo para que vuelva la luz antes de la alarma |
| `INTERVALO_BEEP` | 1000 ms | Frecuencia de los pitidos de alarma |
| Filtro de detección | 50 ms | Evita detenciones por ruido en el LDR |

El umbral de luz se calcula solo al encender: `margen = max(100, max(ambiente, 1023 - ambiente) / 3)`. Por eso el haz debe estar apagado o tapado durante los 2 s de medición inicial.

## Integración con la Estación 5: heartbeat y dashboard

El Arduino UNO de la Estación 6 envía por USB, una vez por segundo, un **heartbeat** con el estado del dispositivo y de cada componente. La Estación 5 debe leerlo para mostrar la estación en su dashboard.

### Conexión

| Parámetro | Valor |
| --- | --- |
| Puerto | USB del Arduino UNO (`COMx` en Windows, `/dev/ttyACM0` o `/dev/ttyUSB0` en Linux) |
| Velocidad | **9600 baudios**, 8N1 |
| Fin de línea | `\r\n` (cada mensaje ocupa una línea) |
| Separador de campos | `;` |

> **Importante:** al abrir el puerto, el Arduino UNO se reinicia y vuelve a medir la luz ambiente durante 2 s. La Estación 5 debe abrir el puerto **una sola vez** y mantenerlo abierto, con el haz de luz apagado o tapado en ese momento. Solo un programa puede usar el puerto a la vez: cierra el Monitor Serie del Arduino IDE antes de conectar el dashboard.

### Tipos de línea

| Comienza con | Frecuencia | Uso |
| --- | --- | --- |
| `HB;E6;` | Cada 1 s | **Heartbeat** del dispositivo y sus componentes (usar este) |
| `E6;` | Al cambiar de estado y cada 1 s | Línea de estado anterior `E6;ESTADO;lectura`, se mantiene por compatibilidad |
| Otro texto | Al encender | Mensajes informativos (por ejemplo `Listo. Esperando luz fuerte.`): ignorar |

### Formato del heartbeat (versión 1)

```
HB;E6;1;seq;uptime_s;estado;motor;pwm;buzzer;ldr;ambiente;margen;haz;frutas;alarmas;t_estado_s;vcc_mv;ram_libre;salud
```

Ejemplo:

```
HB;E6;1;42;42;AVANZANDO;1;200;0;620;310;237;1;3;0;12;5012;1480;OK
```

| # | Campo | Tipo | Significado | Cómo mostrarlo |
| --- | --- | --- | --- | --- |
| 0 | `HB` | texto | Tipo de mensaje | — |
| 1 | `E6` | texto | Estación que envía | — |
| 2 | `version` | entero | Versión del formato (hoy `1`) | Rechazar si no es `1` |
| 3 | `seq` | entero | Número de latido, parte en 1 al encender | Detectar latidos perdidos y reinicios |
| 4 | `uptime_s` | entero | Segundos desde que se encendió el Arduino | "Encendido hace…" |
| 5 | `estado` | texto | `ESPERANDO_LUZ`, `AVANZANDO`, `PARADA`, `REANUDANDO` o `ALARMA` | Indicador principal de la correa |
| 6 | `motor` | 0/1 | Motor encendido (orden enviada al L298N) | Ícono de motor activo/detenido |
| 7 | `pwm` | 0–255 | Velocidad aplicada al motor (200 en marcha) | Barra o porcentaje (`pwm / 255`) |
| 8 | `buzzer` | 0/1 | Alarma sonora activa (pita cada 1 s) | Ícono de alarma |
| 9 | `ldr` | 0–1023 | Lectura actual del sensor LDR | Valor o gráfico en el tiempo |
| 10 | `ambiente` | 0–1023 | Luz ambiente medida al encender | Línea de referencia del gráfico |
| 11 | `margen` | entero | Diferencia mínima con `ambiente` para considerar que hay haz | Banda de umbral del gráfico |
| 12 | `haz` | 0/1 | 1 = el LDR recibe el haz; 0 = haz cortado | Ícono de sensor libre/bloqueado |
| 13 | `frutas` | entero | Frutas detectadas desde el encendido | Contador |
| 14 | `alarmas` | entero | Alarmas ocurridas desde el encendido | Contador |
| 15 | `t_estado_s` | entero | Segundos en el estado actual | "En PARADA hace 3 s" |
| 16 | `vcc_mv` | entero | Tensión de alimentación del Arduino en mV (±10 %) | Valor; normal entre 4500 y 5500 |
| 17 | `ram_libre` | entero | Memoria RAM libre del Arduino en bytes | Valor de diagnóstico |
| 18 | `salud` | texto | `OK`, `ALERTA` o `FALLA` | Color de la tarjeta de la estación |

Una línea válida tiene **19 campos**. Si llega con otra cantidad (por ejemplo, cortada al conectar), se descarta.

### Reglas para el dashboard

| Situación | Cómo detectarla | Qué mostrar |
| --- | --- | --- |
| Estación conectada | Último `HB` hace menos de 3 s | Tarjeta según `salud` |
| Estación desconectada | Sin `HB` durante 3 s o más | Gris, "Sin conexión" |
| Arduino reiniciado | `seq` o `uptime_s` menor que en el latido anterior | Aviso "Estación reiniciada"; los contadores vuelven a 0 |
| Latidos perdidos | Salto en `seq` mayor que 1 | Opcional: contador de latidos perdidos |

| `salud` | Cuándo | Color sugerido |
| --- | --- | --- |
| `OK` | Funcionamiento normal | Verde |
| `ALERTA` | `vcc_mv` fuera de 4500–5500 o `ram_libre` menor que 200 | Amarillo |
| `FALLA` | Estado `ALARMA`: la luz no volvió tras reanudar (fruta atascada o sensor bloqueado) | Rojo |

| `estado` | Texto sugerido |
| --- | --- |
| `ESPERANDO_LUZ` | Esperando el haz de luz para arrancar |
| `AVANZANDO` | Cinta en movimiento |
| `PARADA` | Fruta detectada, pausa de 5 s |
| `REANUDANDO` | Reanudando; esperando que vuelva la luz (1 s) |
| `ALARMA` | Falla: haz bloqueado, motor detenido |

Notas: `motor` y `pwm` indican la orden que el Arduino envía al L298N; no hay sensor que confirme que la cinta gira. `vcc_mv` se mide con la referencia interna del ATmega328P y puede variar ±10 % entre placas.

### Ejemplo de lectura en Python

Requiere `pip install pyserial`. Ajusta el puerto.

```python
import time
import serial

CAMPOS = ["tipo", "estacion", "version", "seq", "uptime_s", "estado", "motor", "pwm",
          "buzzer", "ldr", "ambiente", "margen", "haz", "frutas", "alarmas",
          "t_estado_s", "vcc_mv", "ram_libre", "salud"]
TEXTO = {"tipo", "estacion", "estado", "salud"}

def leer_heartbeat(linea):
    partes = linea.strip().split(";")
    if len(partes) != len(CAMPOS) or partes[0] != "HB" or partes[1] != "E6" or partes[2] != "1":
        return None
    try:
        return {c: (v if c in TEXTO else int(v)) for c, v in zip(CAMPOS, partes)}
    except ValueError:
        return None

puerto = serial.Serial("COM3", 9600, timeout=0.5)   # se abre una sola vez
ultimo, seq_anterior = 0.0, None
while True:
    linea = puerto.readline().decode("ascii", errors="ignore")
    hb = leer_heartbeat(linea)
    if hb:
        if seq_anterior is not None and hb["seq"] < seq_anterior:
            print("Estación 6 reiniciada")
        seq_anterior, ultimo = hb["seq"], time.time()
        print(hb)  # enviar al dashboard (por ejemplo, como JSON)
    if ultimo and time.time() - ultimo >= 3:
        print("Estación 6 desconectada")
```

Cada heartbeat queda como un diccionario que se puede enviar al dashboard como JSON, por ejemplo `{"estado": "AVANZANDO", "salud": "OK", "frutas": 3, ...}`.

## Versión anterior

Antes del modelo final se desarrolló una versión con aprendizaje estadístico (algoritmo de Welford, calibración por monitor serie y alertas por tipo de anomalía). Se conserva en [`codigo/version_anterior_welford/`](codigo/version_anterior_welford/version_anterior_welford.ino) y está documentada en [Deteccion_anomalias.md](Documentacion/Deteccion_anomalias.md).

## Evolución del proyecto

| Etapa | Evidencia |
| --- | --- |
| Diseño y planificación | [Plan de construcción](Plan%20de%20Construcci%C3%B3n.txt), [medidas de estructura](Medidas%20Circuito.txt) |
| Simulación | [Enlace a Tinkercad](Link-Tinkercad-Prototipo.txt), [primer código](codigo/Codigo-Tinker-Propotipo-Arduino.txt), [segundo código](codigo/C%C3%B3digo%20Tinker%20Prototipo%202.txt) |
| Diseño mecánico | [Modelo 3D](modelo3D.txt), [medidas electrónicas](Medidas%20Elementos%20Circuito.txt) |
| Primer montaje | [Evidencias iniciales](Evidencias/), [sketch inicial](Evidencias/Prototipo1.ino) |
| Construcción física | [Fotografías del 2 y 3 de diciembre](Evidencias/Prototipo_fisico/) |
| Control inteligente | [Versión con aprendizaje estadístico](codigo/version_anterior_welford/version_anterior_welford.ino) |
| Control final | [Código Arduino final](codigo/estacion6/estacion6.ino) |
| Modelo final | [Fotografías del 11 de diciembre](Evidencias/Prototipo_fisico/), [diagrama de flujo](Documentacion/diagrama_flujo_control.png) |
| Validación | [Protocolo de pruebas](Documentacion/Pruebas.md) |
| Integración | [Heartbeat para la Estación 5](#integración-con-la-estación-5-heartbeat-y-dashboard) |
| Difusión | [Póster ICCI CREA 2026 (PDF)](Poster/Poster_PackIA_Estacion6_ICCI_CREA_2026.pdf), [editable (PPTX)](Poster/Poster_PackIA_Estacion6_ICCI_CREA_2026.pptx) |

## Documentación técnica

- [Configuración y calibración](Documentacion/Manual.md)
- [Modelo estadístico de la versión anterior](Documentacion/Deteccion_anomalias.md)
- [Pruebas de funcionamiento](Documentacion/Pruebas.md)
- [Presentación de avance](PackIA_Estacion6_Presentacion.html)
- [Póster ICCI CREA 2026](Poster/Poster_PackIA_Estacion6_ICCI_CREA_2026.pdf)

## Próximos pasos

- Registrar en el [protocolo de pruebas](Documentacion/Pruebas.md) los resultados con fruta real.
- Ajustar `TIEMPO_PARADA` al tiempo que necesiten las demás estaciones para su análisis.
- Integrar y verificar la coordinación con las demás estaciones de PackIA.

**Seguridad:** utilizar una fuente protegida, verificar cableado con la alimentación desconectada y mantener los terminales de red cubiertos. El control por software no sustituye una parada de emergencia física.
