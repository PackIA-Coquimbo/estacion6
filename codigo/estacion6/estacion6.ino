// ESTACION 6 - PackIA | Correa transportadora (version final, diciembre 2026)
// Arduino Uno, puente H L298N (canal B), motor DC, LDR y buzzer.
//
// Funcionamiento:
//  1. Al encender mide la luz ambiente durante 2 s y emite un pitido.
//  2. Espera a que el LDR reciba el haz de luz y arranca la cinta.
//  3. Si el haz se corta mas de 50 ms (paso de una fruta), detiene el motor 5 s.
//  4. Reanuda el motor; si la luz no vuelve en 1 s, se detiene y pita cada 1 s
//     hasta que el haz quede libre, y entonces vuelve a avanzar.
//
// Comunicacion con la Estacion 5 (dashboard), por USB a 9600 baudios:
//  - Linea de estado (compatible con la version anterior), al cambiar de estado
//    y cada 1 s:
//      E6;<ESTADO>;<lectura LDR>                 ej: E6;AVANZANDO;620
//  - Heartbeat del dispositivo y sus componentes, cada 1 s (protocolo v1):
//      HB;E6;1;seq;uptime_s;estado;motor;pwm;buzzer;ldr;ambiente;margen;haz;
//      frutas;alarmas;t_estado_s;vcc_mv;ram_libre;salud
//    ej: HB;E6;1;42;42;AVANZANDO;1;200;0;620;310;237;1;3;0;12;5012;1480;OK
//  Si la Estacion 5 no recibe un HB en 3 s, debe mostrar la estacion como
//  desconectada. El detalle de cada campo esta en el README.

const int PIN_ENB    = 9;
const int PIN_IN3    = 8;
const int PIN_IN4    = 7;
const int PIN_BUZZER = 4;
const int PIN_LDR    = A0;

const int VELOCIDAD = 200;
const unsigned long TIEMPO_PARADA = 5000;   // 5 s de corte
const unsigned long TIEMPO_GRACIA = 1000;   // 1 s antes de la alarma
const unsigned long INTERVALO_BEEP = 1000;  // pitido cada 1 s
const int DURACION_BEEP = 200;

enum Estado { ESPERANDO_LUZ, AVANZANDO, PARADA, REANUDANDO, ALARMA };
Estado estado = ESPERANDO_LUZ;
unsigned long tEstado = 0, tOscuro = 0, tBeep = 0;
int ambiente = 0, margen = 0;

// Informe de estado por USB para el dashboard (mismo orden que el enum Estado)
const char* const NOMBRES[] = {"ESPERANDO_LUZ", "AVANZANDO", "PARADA", "REANUDANDO", "ALARMA"};
unsigned long tInforme = 0;
Estado estadoInformado = ESPERANDO_LUZ;

// Heartbeat
const unsigned long INTERVALO_HB = 1000;   // 1 latido por segundo
const int HB_VERSION = 1;                  // version del formato HB
const long VCC_MIN_MV = 4500, VCC_MAX_MV = 5500;
const int RAM_MIN = 200;
unsigned long tHB = 0, seqHB = 0, tCambio = 0;
unsigned long frutas = 0, alarmas = 0;
bool motorEncendido = false;
int pwmActual = 0;

void setup() {
  pinMode(PIN_ENB, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_IN3, HIGH);
  digitalWrite(PIN_IN4, LOW);
  motor(false);
  Serial.begin(9600);

  long suma = 0;   // mide luz ambiente 2 s
  for (int i = 0; i < 100; i++) { suma += analogRead(PIN_LDR); delay(20); }
  ambiente = suma / 100;
  margen = max(100, max(ambiente, 1023 - ambiente) / 3);

  pitido();
  Serial.println(F("Listo. Esperando luz fuerte."));
  tCambio = millis();
}

void loop() {
  unsigned long ahora = millis();
  int lectura = analogRead(PIN_LDR);
  bool hayLuz = abs(lectura - ambiente) > margen;

  switch (estado) {
    case ESPERANDO_LUZ:
      if (hayLuz) { motor(true); tOscuro = 0; estado = AVANZANDO; }
      break;

    case AVANZANDO:
      if (!hayLuz) {
        if (tOscuro == 0) tOscuro = ahora;
        if (ahora - tOscuro >= 50) { motor(false); estado = PARADA; tEstado = ahora; }
      } else tOscuro = 0;
      break;

    case PARADA:
      if (ahora - tEstado >= TIEMPO_PARADA) { motor(true); estado = REANUDANDO; tEstado = ahora; }
      break;

    case REANUDANDO:
      if (hayLuz) { tOscuro = 0; estado = AVANZANDO; }
      else if (ahora - tEstado >= TIEMPO_GRACIA) {
        motor(false); estado = ALARMA; tBeep = ahora - INTERVALO_BEEP;
      }
      break;

    case ALARMA:
      if (hayLuz) { noTone(PIN_BUZZER); motor(true); tOscuro = 0; estado = AVANZANDO; }
      else if (ahora - tBeep >= INTERVALO_BEEP) { tBeep = ahora; pitido(); }
      break;
  }

  // Informe al dashboard: al cambiar de estado o cada 1 s
  if (estado != estadoInformado || ahora - tInforme >= 1000) {
    if (estado != estadoInformado) {
      tCambio = ahora;
      if (estado == PARADA) frutas++;    // solo se llega a PARADA al pasar una fruta
      if (estado == ALARMA) alarmas++;
    }
    estadoInformado = estado;
    tInforme = ahora;
    Serial.print(F("E6;"));
    Serial.print(NOMBRES[estado]);
    Serial.print(';');
    Serial.println(lectura);
  }

  // Heartbeat del dispositivo y sus componentes: cada 1 s
  if (ahora - tHB >= INTERVALO_HB) {
    tHB = ahora;
    enviarHeartbeat(ahora, lectura, hayLuz);
  }
}

void enviarHeartbeat(unsigned long ahora, int lectura, bool hayLuz) {
  long vcc = leerVccMilivolts();
  int ram = ramLibre();
  const char* salud = "OK";
  if (estado == ALARMA) salud = "FALLA";
  else if (vcc < VCC_MIN_MV || vcc > VCC_MAX_MV || ram < RAM_MIN) salud = "ALERTA";

  seqHB++;
  Serial.print(F("HB;E6;"));
  Serial.print(HB_VERSION);                 Serial.print(';');
  Serial.print(seqHB);                      Serial.print(';');
  Serial.print(ahora / 1000);               Serial.print(';');
  Serial.print(NOMBRES[estado]);            Serial.print(';');
  Serial.print(motorEncendido ? 1 : 0);     Serial.print(';');
  Serial.print(pwmActual);                  Serial.print(';');
  Serial.print(estado == ALARMA ? 1 : 0);   Serial.print(';');
  Serial.print(lectura);                    Serial.print(';');
  Serial.print(ambiente);                   Serial.print(';');
  Serial.print(margen);                     Serial.print(';');
  Serial.print(hayLuz ? 1 : 0);             Serial.print(';');
  Serial.print(frutas);                     Serial.print(';');
  Serial.print(alarmas);                    Serial.print(';');
  Serial.print((ahora - tCambio) / 1000);   Serial.print(';');
  Serial.print(vcc);                        Serial.print(';');
  Serial.print(ram);                        Serial.print(';');
  Serial.println(salud);
}

// Tension de alimentacion del Arduino (riel de 5 V) medida con la referencia
// interna de 1,1 V. Precision aproximada de +-10 % segun cada placa.
long leerVccMilivolts() {
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
  delay(2);
  ADCSRA |= _BV(ADSC);
  while (bit_is_set(ADCSRA, ADSC)) {}
  uint8_t bajo = ADCL;
  uint8_t alto = ADCH;
  long resultado = ((long)alto << 8) | bajo;
  if (resultado == 0) return 0;
  return 1125300L / resultado;   // 1,1 V * 1023 * 1000
}

// Memoria RAM libre entre el heap y la pila (bytes)
int ramLibre() {
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

void motor(bool encender) {
  motorEncendido = encender;
  pwmActual = encender ? VELOCIDAD : 0;
  analogWrite(PIN_ENB, pwmActual);
}

void pitido() {
  tone(PIN_BUZZER, 2000, DURACION_BEEP);
}
