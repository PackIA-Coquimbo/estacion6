// ESTACION 6 - Transporte inteligente de frutas
// Arduino Uno R3 / Nano clasico (ATmega328P), L298N, LDR y buzzer.
// Modelo estadistico incremental de Welford + deteccion de anomalias.
// Monitor serie: 115200 baudios. Motor detenido al encender.
#include <Arduino.h>
#include <EEPROM.h>
#include <math.h>
#include <stddef.h>

const byte ENB = 9, IN3 = 8, IN4 = 7, LDR = A0, BUZZER = 6;

// Ajustar en pruebas fisicas. Si se cambia avance o PWM, recalibrar y aprender.
const unsigned long TIEMPO_AVANCE = 3000; // ms, provisional
const unsigned long TIEMPO_ANALISIS = 5000; // ms, no modificar
const unsigned long MAX_BLOQUEO = 2500; // limite provisional de seguridad
const byte VELOCIDAD = 180; // PWM 0 a 255
const bool BUZZER_ACTIVO = true; // false para un buzzer pasivo
const byte MIN_CICLOS = 5;
const unsigned long MUESTREO = 10, ESTABILIDAD = 40;
const float MARGEN_TIEMPO = 150.0; // evita alarmas por pequenas variaciones (ms)
const float MARGEN_LUZ = 35.0; // unidades ADC (0-1023)
const uint32_t FIRMA = 0xE6000001UL;

struct Estadistica {
  uint32_t n;
  float media, m2;
  void agregar(float x) {
    n++;
    float diferencia = x - media;
    media += diferencia / n;
    m2 += diferencia * (x - media);
  }
  float desviacion() const { return n > 1 ? sqrtf(fmaxf(0, m2 / n)) : 0; }
};

struct Modelo {
  uint32_t firma;
  int libre, tapado;
  Estadistica luz, paso;
  uint32_t avance;
  byte pwm;
  uint16_t checksum;
} modelo = {};

enum Estado { ESPERA, AVANCE, ANALISIS, VALIDACION, ALARMA };
enum Evento { SIN_EVENTO, POSICION, ATASCO, AUSENCIA, SENSOR, IRREGULAR };
Estado estado = ESPERA;
Evento evento = SIN_EVENTO;

bool calibrado = false, pendienteCalibracion = false, aprendizaje = false;
int referenciaLibre = 0, lectura = 0;
bool bloqueado = false, candidatoBloqueo = false, enPaso = false;
unsigned long ultimoMuestreo = 0, desdeCandidato = 0;
unsigned long inicioEstado = 0, inicioPaso = 0, duracionPaso = 0;
unsigned long sumaLuz = 0;
unsigned int muestrasLuz = 0, pasos = 0;
float luzCiclo = 0;
bool sonidoActual = false;

// Prototipos explicitos para Arduino IDE.
uint16_t checksumModelo();
bool estadisticaValida(const Estadistica &e, float maximo);
void alarma(Evento tipo);
void iniciarCiclo(bool aprender);
void actualizarBuzzer();
void imprimirEstado();

uint16_t checksumModelo() {
  const byte* p = reinterpret_cast<const byte*>(&modelo);
  uint16_t s = 0xA635;
  for (size_t i = 0; i < offsetof(Modelo, checksum); i++)
    s = (uint16_t)((s << 5) | (s >> 11)) ^ p[i];
  return s;
}

void guardarModelo() {
  modelo.checksum = checksumModelo();
  EEPROM.put(0, modelo); // solo al confirmar calibracion o ciclo normal
}

bool estadisticaValida(const Estadistica &e, float maximo) {
  return isfinite(e.media) && isfinite(e.m2) && e.m2 >= 0 &&
         e.media >= 0 && e.media <= maximo && e.n <= 100000;
}

void cargarModelo() {
  EEPROM.get(0, modelo);
  calibrado = modelo.firma == FIRMA && modelo.checksum == checksumModelo()
    && modelo.libre >= 0 && modelo.libre <= 1023
    && modelo.tapado >= 0 && modelo.tapado <= 1023
    && abs(modelo.libre - modelo.tapado) >= 80
    && modelo.avance == TIEMPO_AVANCE && modelo.pwm == VELOCIDAD
    && modelo.luz.n == modelo.paso.n
    && estadisticaValida(modelo.luz, 1023)
    && estadisticaValida(modelo.paso, TIEMPO_AVANCE);
  if (!calibrado) modelo = Modelo{};
}

void motorDetenido() {
  analogWrite(ENB, 0);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void motorAvanzar() {
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, VELOCIDAD);
}

void sonido(bool encendido) {
  if (encendido == sonidoActual) return;
  sonidoActual = encendido;
  if (BUZZER_ACTIVO) digitalWrite(BUZZER, encendido ? HIGH : LOW);
  else if (encendido) tone(BUZZER, 2200);
  else noTone(BUZZER);
}

void actualizarBuzzer() {
  if (estado != ALARMA) { sonido(false); return; }
  unsigned long t = (millis() - inicioEstado) % 2200;
  bool activar = false;
  switch (evento) {
    case POSICION: activar = t < 120 || (t >= 260 && t < 380); break;
    case ATASCO: activar = t < 1700; break;
    case AUSENCIA: activar = t < 120 || (t >= 260 && t < 380) ||
                           (t >= 520 && t < 640); break;
    case SENSOR: activar = (t % 500) < 250; break;
    case IRREGULAR: activar = t < 650 || (t >= 800 && t < 950); break;
    default: break;
  }
  sonido(activar);
}

void alarma(Evento tipo) {
  motorDetenido();
  evento = tipo;
  estado = ALARMA;
  inicioEstado = millis();
  Serial.print(F("ALERTA, ms=")); Serial.print(inicioEstado);
  Serial.print(F(", LDR=")); Serial.print(lectura);
  Serial.print(F(", causa sospechada: "));
  switch (tipo) {
    case POSICION: Serial.println(F("fruta fuera de posicion / haz bloqueado")); break;
    case ATASCO: Serial.println(F("posible atasco: bloqueo prolongado")); break;
    case AUSENCIA: Serial.println(F("no hubo paso esperado de fruta")); break;
    case SENSOR: Serial.println(F("iluminacion o sensor fuera de rango")); break;
    case IRREGULAR: Serial.println(F("paso irregular o multiples pasos")); break;
    default: break;
  }
  Serial.println(F("Revisar fisicamente. R para reconocer; luego I o M para iniciar."));
}

int medirPromedio() {
  // Solo se usa con motor detenido y durante calibracion supervisada.
  unsigned long suma = 0;
  for (byte i = 0; i < 60; i++) { suma += analogRead(LDR); delay(10); }
  return suma / 60;
}

bool clasificarBloqueo(int valor, bool anterior) {
  int mitad = (modelo.libre + modelo.tapado) / 2;
  int margen = abs(modelo.libre - modelo.tapado) / 10;
  int diferencia = modelo.libre > modelo.tapado ? mitad - valor : valor - mitad;
  return anterior ? diferencia >= -margen : diferencia > margen;
}

bool actualizarLDR() {
  unsigned long ahora = millis();
  if (ahora - ultimoMuestreo < MUESTREO) return false;
  ultimoMuestreo = ahora;
  lectura = analogRead(LDR);
  if (!calibrado) return true;
  bool nuevo = clasificarBloqueo(lectura, bloqueado);
  if (nuevo != candidatoBloqueo) {
    candidatoBloqueo = nuevo;
    desdeCandidato = ahora;
  }
  if (ahora - desdeCandidato >= ESTABILIDAD) bloqueado = candidatoBloqueo;
  return true;
}

float limiteSuperiorPaso() {
  return modelo.paso.media + fmaxf(3 * modelo.paso.desviacion(), MARGEN_TIEMPO);
}

bool luzAnormal(float x) {
  float centro = modelo.luz.n >= MIN_CICLOS ? modelo.luz.media : modelo.libre;
  float tolerancia = modelo.luz.n >= MIN_CICLOS ?
    fmaxf(3 * modelo.luz.desviacion(), MARGEN_LUZ) :
    fmaxf(MARGEN_LUZ, abs(modelo.libre - modelo.tapado) * 0.35f);
  return fabsf(x - centro) > tolerancia;
}

void iniciarCiclo(bool aprender) {
  if (!calibrado || pendienteCalibracion) {
    Serial.println(F("Calibrar primero: C con haz libre, B con haz tapado.")); return;
  }
  if (!aprender && modelo.paso.n < MIN_CICLOS) {
    Serial.println(F("Faltan ciclos normales. M para aprender y A para aceptar.")); return;
  }
  lectura = analogRead(LDR);
  if (bloqueado || clasificarBloqueo(lectura, false)) { alarma(POSICION); return; }
  // Antes del movimiento, comprobar la iluminacion con haz libre.
  if (luzAnormal(lectura)) { alarma(SENSOR); return; }
  aprendizaje = aprender;
  enPaso = false; pasos = 0; duracionPaso = 0; sumaLuz = 0; muestrasLuz = 0;
  estado = AVANCE;
  inicioEstado = millis();
  motorAvanzar();
  Serial.println(aprender ? F("Avance: ciclo de aprendizaje") : F("Avance: ciclo automatico"));
}

void revisarAvance() {
  unsigned long ahora = millis();
  if (bloqueado && !enPaso) {
    enPaso = true; inicioPaso = ahora;
  } else if (!bloqueado && enPaso) {
    enPaso = false;
    duracionPaso = ahora - inicioPaso;
    pasos++;
    Serial.print(F("Paso, ms=")); Serial.println(duracionPaso);
    if (pasos > 1) { alarma(IRREGULAR); return; }
    if (!aprendizaje) {
      float tolerancia = fmaxf(3 * modelo.paso.desviacion(), MARGEN_TIEMPO);
      if (fabsf((float)duracionPaso - modelo.paso.media) > tolerancia) {
        alarma(IRREGULAR); return;
      }
    }
  }

  if (enPaso) {
    unsigned long bloqueo = ahora - inicioPaso;
    if (bloqueo >= MAX_BLOQUEO ||
        (!aprendizaje && bloqueo > limiteSuperiorPaso())) {
      alarma(ATASCO); return;
    }
  }

  if (ahora - inicioEstado >= TIEMPO_AVANCE) {
    motorDetenido();
    if (bloqueado || enPaso) { alarma(POSICION); return; }
    if (pasos == 0) { alarma(AUSENCIA); return; }
    inicioEstado = millis();
    estado = ANALISIS;
    Serial.println(F("Analisis de estaciones: 5 segundos"));
  }
}

void revisarAnalisis(bool muestraNueva) {
  unsigned long transcurrido = millis() - inicioEstado;
  // El haz debe estar libre en la posicion correcta.
  if (bloqueado) { alarma(POSICION); return; }
  if (muestraNueva && transcurrido >= 100) {
    sumaLuz += lectura;
    muestrasLuz++;
  }
  if (transcurrido >= TIEMPO_ANALISIS) {
    if (!muestrasLuz) { alarma(SENSOR); return; }
    luzCiclo = (float)sumaLuz / muestrasLuz;
    Serial.print(F("Luz media, ADC=")); Serial.println(luzCiclo, 2);
    if (luzAnormal(luzCiclo)) { alarma(SENSOR); return; }
    if (aprendizaje) {
      estado = VALIDACION;
      Serial.println(F("Motor detenido. Aceptar ciclo normal con A o rechazar con N."));
    } else {
      Serial.println(F("Ciclo normal. Siguiente posicion."));
      iniciarCiclo(false);
    }
  }
}

void imprimirEstado() {
  Serial.print(F("LDR: ")); Serial.println(lectura);
  Serial.print(F("Calibrado: ")); Serial.println(calibrado ? F("SI") : F("NO"));
  Serial.print(F("Ciclos validados: ")); Serial.println(modelo.paso.n);
  if (calibrado) {
    Serial.print(F("Referencias libre/tapado: "));
    Serial.print(modelo.libre); Serial.print('/'); Serial.println(modelo.tapado);
  }
  if (modelo.paso.n) {
    Serial.print(F("Media de paso (ms): ")); Serial.println(modelo.paso.media, 2);
    Serial.print(F("Desviacion (ms): ")); Serial.println(modelo.paso.desviacion(), 2);
    Serial.print(F("Limite superior operativo (ms): ")); Serial.println(limiteSuperiorPaso(), 2);
    Serial.print(F("Media de luz ADC: ")); Serial.println(modelo.luz.media, 2);
  }
}

void comandosSerie() {
  // Se procesa un caracter por iteracion para no monopolizar el control.
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c >= 'a' && c <= 'z') c -= ('a' - 'A');
  if (c == 'P') { imprimirEstado(); return; }
  if (c == 'S') {
    motorDetenido(); sonido(false);
    // S no borra una alarma pendiente: requiere R.
    if (estado != ALARMA) { estado = ESPERA; pendienteCalibracion = false; }
    Serial.println(F("Parada solicitada."));
    return;
  }
  if (estado == ALARMA) {
    if (c == 'R') {
      estado = ESPERA; evento = SIN_EVENTO; sonido(false);
      Serial.println(F("Alarma reconocida. Motor detenido; verificar antes de I/M."));
    }
    return;
  }
  if (estado == VALIDACION) {
    if (c == 'A') {
      if (modelo.paso.n < 100000) {
        modelo.paso.agregar(duracionPaso); modelo.luz.agregar(luzCiclo);
        guardarModelo(); imprimirEstado();
      }
      estado = ESPERA;
      Serial.println(F("Ciclo confirmado. M para otro ciclo o I para automatico."));
    } else if (c == 'N') {
      estado = ESPERA;
      Serial.println(F("Ciclo descartado. Modelo sin cambios."));
    }
    return;
  }
  if (estado != ESPERA) return;
  if (c == 'C') {
    motorDetenido();
    referenciaLibre = medirPromedio();
    pendienteCalibracion = true;
    Serial.print(F("Luz libre: ")); Serial.println(referenciaLibre);
    Serial.println(F("Tapar haz de luz y enviar B. No mover la correa."));
  } else if (c == 'B' && pendienteCalibracion) {
    int refTapado = medirPromedio();
    if (abs(referenciaLibre - refTapado) < 80) {
      Serial.println(F("Contraste insuficiente. Revisar luz/LDR y repetir C y B."));
      return;
    }
    modelo = Modelo{};
    modelo.firma = FIRMA; modelo.libre = referenciaLibre; modelo.tapado = refTapado;
    modelo.avance = TIEMPO_AVANCE; modelo.pwm = VELOCIDAD;
    calibrado = true; pendienteCalibracion = false;
    bloqueado = clasificarBloqueo(analogRead(LDR), false);
    candidatoBloqueo = bloqueado; desdeCandidato = millis();
    guardarModelo();
    Serial.println(F("Calibracion OK. Retirar obstaculo. M para aprender."));
  } else if (c == 'M') iniciarCiclo(true);
  else if (c == 'I') iniciarCiclo(false);
}

void setup() {
  // ENB bajo durante el arranque; se recomienda resistencia pull-down externa.
  digitalWrite(ENB, LOW); pinMode(ENB, OUTPUT);
  digitalWrite(IN3, LOW); pinMode(IN3, OUTPUT);
  digitalWrite(IN4, LOW); pinMode(IN4, OUTPUT);
  pinMode(LDR, INPUT);
  digitalWrite(BUZZER, LOW); pinMode(BUZZER, OUTPUT);
  motorDetenido();
  Serial.begin(115200);
  cargarModelo();
  lectura = analogRead(LDR);
  if (calibrado) bloqueado = candidatoBloqueo = clasificarBloqueo(lectura, false);
  desdeCandidato = millis();
  Serial.println(F("ESTACION 6: C=libre B=tapado M=aprender A=aceptar N=descartar"));
  Serial.println(F("I=automatico S=parar R=reconocer alarma P=estado"));
  imprimirEstado();
}

void loop() {
  bool nuevaMuestra = actualizarLDR();
  comandosSerie();
  if (estado == AVANCE) revisarAvance();
  else if (estado == ANALISIS) revisarAnalisis(nuevaMuestra);
  actualizarBuzzer();
}
