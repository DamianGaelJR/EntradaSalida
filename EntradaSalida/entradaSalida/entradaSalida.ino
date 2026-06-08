/*
  Práctica: Sistema Control de Aforo Automatizado con LED RGB (Versión Final)
*/

// --- CONFIGURACIÓN DE PARÁMETROS ---
const int AFORO_MAXIMO = 5;          
const int DISTANCIA_UMBRAL = 50;     // Distancia límite en cm para detectar una entrada
const unsigned long TIEMPO_BLOQUEO = 1500; // Tiempo de antirrebote (ms) para evitar doble conteo

// CONFIGURACIÓN TIPO DE LED RGB:
const bool ENCENDER = HIGH;
const bool APAGAR = LOW;

// --- ASIGNACIÓN DE PINES ---
const int pinTrig = 2;
const int pinEcho = 3;
const int pinIR = 4;

const int pinRojoRGB = 8;
const int pinVerdeRGB = 9;
const int pinAzulRGB = 10;

const int pinBuzzer = 11;

// --- VARIABLES DE ESTADO ---
int personasEnCuarto = 0;             

unsigned long tiempoUltimaEntrada = 0;
unsigned long tiempoUltimaSalida = 0;
bool lecturaIRAnterior = HIGH;

void setup() {
  Serial.begin(9600);
  
  pinMode(pinTrig, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinIR, INPUT_PULLUP); 

  pinMode(pinRojoRGB, OUTPUT);
  pinMode(pinVerdeRGB, OUTPUT);
  pinMode(pinAzulRGB, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);

  Serial.println(F("========================================"));
  Serial.println(F("SISTEMA DE CONTROL DE AFORO INICIALIZADO"));
  Serial.println(F("========================================"));
  actualizarIndicadores();
}

void loop() {
  unsigned long tiempoActual = millis();

  // -----------------------------------------------------------------
  // LÓGICA DE ENTRADA (Sensor Ultrasónico HC-SR04)
  // -----------------------------------------------------------------
  long distancia = obtenerDistancia();

  // Validamos que la distancia sea real (mayor a 2 cm) y menor al umbral configurado
  if (distancia > 2 && distancia < DISTANCIA_UMBRAL) {
    if (tiempoActual - tiempoUltimaEntrada > TIEMPO_BLOQUEO) {
      if (personasEnCuarto < AFORO_MAXIMO) {
        personasEnCuarto++;
        Serial.print(F(" 👉 [ENTRADA REGISTRADA] -> Distancia: "));
        Serial.print(distancia);
        Serial.println(F(" cm"));
        tiempoUltimaEntrada = tiempoActual;
        actualizarIndicadores();
      } else {
        Serial.println(F(" ❌ ¡RECHAZADO! El cuarto está lleno."));
        alertaBuzzerRechazo();
        tiempoUltimaEntrada = tiempoActual; // Bloqueo temporal de seguridad
      }
    }
  }

  // -----------------------------------------------------------------
  // LÓGICA DE SALIDA (Sensor Infrarrojo FC-51)
  // -----------------------------------------------------------------
  bool lecturaIR = digitalRead(pinIR);

  if (lecturaIR == LOW && lecturaIRAnterior == HIGH && (tiempoActual - tiempoUltimaSalida > TIEMPO_BLOQUEO)) {
    if (personasEnCuarto > 0) {
      personasEnCuarto--;
      Serial.println(F(" 👈 [SALIDA REGISTRADA] -> Sensor IR activado."));
      tiempoUltimaSalida = tiempoActual;
      actualizarIndicadores();
    } else {
      Serial.println(F(" ⚠️ Alerta: Se detectó salida pero el contador ya está en 0."));
    }
  }
  lecturaIRAnterior = lecturaIR;

  delay(50); // Pausa de estabilidad para las lecturas
}

// --- FUNCIÓN DE LECTURA DE DISTANCIA ---
long obtenerDistancia() {
  digitalWrite(pinTrig, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrig, LOW);
  
  long duration = pulseIn(pinEcho, HIGH); 
  
  if (duration == 0) {
    return 999; 
  }
  
  long distanciaCm = duration * 0.0343 / 2;
  return distanciaCm;
}

// --- FUNCIÓN PARA FIJAR EL COLOR EN EL LED RGB ---
void fijarColorRGB(bool rojo, bool verde, bool azul) {
  digitalWrite(pinRojoRGB, rojo);
  digitalWrite(pinVerdeRGB, verde);
  digitalWrite(pinAzulRGB, azul);
}

// --- FUNCIÓN PARA ACTUALIZAR INDICADORES Y PANTALLA ---
void actualizarIndicadores() {
  if (personasEnCuarto == 0) {
    fijarColorRGB(APAGAR, ENCENDER, APAGAR); // Verde
    Serial.print(F(" [ESTADO] Vacío. "));
  } 
  else if (personasEnCuarto >= AFORO_MAXIMO) {
    fijarColorRGB(ENCENDER, APAGAR, APAGAR); // Rojo
    Serial.print(F("  [ESTADO] ¡LLENO! "));
    tone(pinBuzzer, 1000, 200); 
  } 
  else {
    fijarColorRGB(ENCENDER, ENCENDER, APAGAR); // Amarillo (Rojo + Verde)
    Serial.print(F(" ⚠ [ESTADO] Ocupado. "));
  }

  Serial.print(F("Personas: "));
  Serial.print(personasEnCuarto);
  Serial.print(F(" / "));
  Serial.print(AFORO_MAXIMO); 
  
  // Imprimir barra de progreso
  Serial.print(F("  Gráfico: ["));
  for (int i = 0; i < AFORO_MAXIMO; i++) {
    if (i < personasEnCuarto) {
      Serial.print(F("■")); 
    } else {
      Serial.print(F(".")); 
    }
  }
  Serial.println(F("]"));
}

void alertaBuzzerRechazo() {
  tone(pinBuzzer, 350, 150);
  delay(200);
  tone(pinBuzzer, 350, 150);
}