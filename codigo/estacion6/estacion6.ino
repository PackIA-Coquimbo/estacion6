// ESTACION 6 - PackIA | Correa transportadora (version final, diciembre 2026)
// Arduino Uno, puente H L298N (canal B), motor DC, LDR y buzzer.
//
// Funcionamiento:
//  1. Al encender mide la luz ambiente durante 2 s y emite un pitido.
//  2. Espera a que el LDR reciba el haz de luz y arranca la cinta.
//  3. Si el haz se corta mas de 50 ms (paso de una fruta), detiene el motor 5 s.
//  4. Reanuda el motor; si la luz no vuelve en 1 s, se detiene y pita cada 1 s
//     hasta que el haz quede libre, y entonces vuelve a avanzar.
// Monitor serie: 9600 baudios. Cada vez que cambia el estado, y al menos una vez
// por segundo, envia una linea para el dashboard de PackIA:
//   E6;<ESTADO>;<lectura LDR>      ej: E6;AVANZANDO;620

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
    estadoInformado = estado;
    tInforme = ahora;
    Serial.print(F("E6;"));
    Serial.print(NOMBRES[estado]);
    Serial.print(';');
    Serial.println(lectura);
  }
}

void motor(bool encender) {
  analogWrite(PIN_ENB, encender ? VELOCIDAD : 0);
}

void pitido() {
  tone(PIN_BUZZER, 2000, DURACION_BEEP);
}
