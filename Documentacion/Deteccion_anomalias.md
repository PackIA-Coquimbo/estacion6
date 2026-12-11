> **Nota:** este documento describe la versión anterior del control, con aprendizaje estadístico ([`codigo/version_anterior_welford/`](../codigo/version_anterior_welford/version_anterior_welford.ino)). El modelo final usa la lógica descrita en el [README](../README.md#lógica-de-control-final).

# Detección de anomalías

El Arduino mide dos variables: duración del bloqueo del haz durante un paso de fruta (ms) y promedio de iluminación durante la pausa (ADC de 0 a 1023).

## Algoritmo incremental de Welford

Por cada ciclo normal aceptado manualmente:

1. Incrementar el contador n.
2. Calcular delta = x - media anterior.
3. Actualizar media = media anterior + delta/n.
4. Actualizar M2 = M2 anterior + delta × (x - media actual).
5. Calcular desviación poblacional = raíz cuadrada de M2/n.

Esto permite conservar tres valores por variable sin almacenar todas las observaciones. La duración de paso se considera irregular cuando su diferencia con la media supera el mayor valor entre tres desviaciones estándar y 150 ms. Para iluminación, después de cinco ciclos, se usa el mayor valor entre tres desviaciones estándar y 35 unidades ADC. Antes de cinco ciclos se compara la iluminación con la referencia libre calibrada usando el margen definido en el sketch.

Se utiliza histéresis y estabilidad temporal para reducir cambios espurios del estado del haz. La EEPROM guarda calibración y estadísticas de ciclos aceptados, incluyendo una firma y checksum de integridad.

## Alcance

- La combinación de umbrales, reglas y aprendizaje estadístico permite detectar desviaciones respecto del funcionamiento normal.
- El modo automático no modifica el modelo; el aprendizaje requiere aceptación manual.
- Una sola fotocelda no distingue con certeza atasco, fruta mal ubicada, sombra ambiental o falla del sensor.
- Los valores de avance y bloqueo deben ajustarse experimentalmente. Una única ubicación del LDR no garantiza la posición ni el paso en todas las estaciones.
- La pausa de cinco segundos es temporizada. No hay comunicación ni confirmación de adquisición de datos de otros módulos implementada en este sketch.
- El código no ha sido validado aquí en hardware ni compilado en Arduino IDE.
