# Manual de configuración y uso

## Programa
Abrir `codigo/estacion6/estacion6.ino` en Arduino IDE. Seleccionar Arduino Uno (o Nano clásico si corresponde), el puerto y cargar el sketch. Abrir el monitor serie a **115200 baudios**.

## Asignación de pines según el código

| Arduino | Señal |
| --- | --- |
| D9 (PWM) | ENB del L298N |
| D8 | IN3 del L298N |
| D7 | IN4 del L298N |
| A0 | Salida del divisor de tensión del LDR |
| D6 | Control de buzzer |
| GND | Referencia común del circuito de baja tensión |

El motor corresponde al canal B (OUT3/OUT4). Verificar la configuración del módulo y retirar el jumper ENB si se controla mediante PWM, con alimentación desconectada. La tabla representa el código, no certifica el cableado de las fotografías. Verificar la corriente nominal del buzzer; si excede la capacidad del pin, usar una etapa de control adecuada. Evitar manipular bornes de red eléctrica y recurrir a supervisión técnica para la fuente.

## Configuración inicial

| Parámetro | Valor actual |
| --- | --- |
| Tiempo de avance | 3000 ms (provisional) |
| Pausa de análisis | 5000 ms |
| Límite de bloqueo | 2500 ms (provisional) |
| PWM | 180 de 255 |
| Muestreo del LDR | 10 ms |
| Estabilidad de señal | 40 ms |
| Mínimo de ciclos aceptados | 5 |

## Calibración y aprendizaje

1. Con el motor detenido y el haz libre, enviar **C**.
2. Tapar el haz, enviar **B** y esperar la confirmación. Se requiere una diferencia de al menos 80 unidades ADC entre ambas referencias.
3. Retirar el obstáculo y esperar que el sensor se estabilice.
4. Preparar una fruta para que cruce el haz una sola vez durante el avance y lo deje libre antes de la pausa.
5. Enviar **M** para ejecutar un ciclo de aprendizaje supervisado.
6. Si el ciclo llega a validación y se verificó físicamente como normal, enviar **A**; de lo contrario, enviar **N** si está en validación. Repetir hasta tener al menos cinco ciclos aceptados.
7. Enviar **P** para consultar el estado y **I** para iniciar el modo automático.

## Comandos

| Comando | Acción |
| --- | --- |
| C / B | Calibrar luz libre / tapada |
| M | Aprendizaje |
| A / N | Aceptar / descartar ciclo en validación |
| I | Iniciar modo automático |
| S | Detener motor (no reconoce alarmas pendientes) |
| R | Reconocer alarma y permanecer detenido |
| P | Consultar estado y estadísticas |

Si se genera una alarma, revisar físicamente la causa, enviar R y reiniciar con I o M solo cuando sea seguro. Cambiar el tiempo de avance o PWM invalida el modelo almacenado y exige recalibración y aprendizaje.
