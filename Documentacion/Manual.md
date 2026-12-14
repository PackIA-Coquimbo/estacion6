# Manual de configuración y uso

## Programa
Abrir `codigo/estacion6/estacion6.ino` en Arduino IDE, seleccionar **Arduino Uno** y el puerto, y cargar el sketch. El monitor serie usa **9600 baudios**. Además del mensaje de inicio, el Arduino envía cada segundo un heartbeat (`HB;E6;...`) y la línea de estado `E6;ESTADO;lectura` para el dashboard de la Estación 5. El formato está en el [README](../README.md#integración-con-la-estación-5-heartbeat-y-dashboard).

## Asignación de pines

| Arduino | Señal |
| --- | --- |
| D9 (PWM) | ENB del L298N |
| D8 | IN3 del L298N |
| D7 | IN4 del L298N |
| D4 | Buzzer |
| A0 | Salida del divisor de tensión del LDR |
| GND | Referencia común con el L298N y la fuente |

El motor va en el canal B (OUT3/OUT4). Retirar el jumper ENB del L298N para controlar la velocidad por PWM. Hacer todos los cambios de cableado con la alimentación desconectada.

## Parámetros

| Constante | Valor | Descripción |
| --- | --- | --- |
| `VELOCIDAD` | 200 | PWM del motor (0 a 255) |
| `TIEMPO_PARADA` | 5000 ms | Pausa al detectar una fruta |
| `TIEMPO_GRACIA` | 1000 ms | Espera a que vuelva la luz antes de la alarma |
| `INTERVALO_BEEP` | 1000 ms | Periodo de los pitidos de alarma |
| `DURACION_BEEP` | 200 ms | Duración de cada pitido |

## Puesta en marcha

1. Con el haz de luz **apagado o tapado**, energizar el Arduino. Durante 2 s mide la luz ambiente; al terminar suena un pitido.
2. Encender el haz sobre el LDR: la cinta arranca.
3. Colocar la fruta sobre la cinta. Al cortar el haz más de 50 ms, la cinta se detiene 5 s y luego reanuda.
4. Si la fruta queda bloqueando el haz, a 1 s de reanudar el motor se detiene y el buzzer pita cada segundo. Retirar la obstrucción: la cinta vuelve a avanzar sola.

Si cambia mucho la iluminación del lugar, reiniciar el Arduino para que vuelva a medir la luz ambiente.

## Seguridad
No introducir las manos en la cinta ni en los rodillos mientras esté energizada. Mantener cubiertos los bornes de la fuente de 12 V. El control por software no reemplaza un interruptor de corte físico.
