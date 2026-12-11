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
