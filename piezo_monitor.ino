const int PIEZO_PIN = 0;           // GPIO0 (ADC1)
const int LED_PIN   = 8;           // Viele C3-SuperMinis: Onboard-LED an GPIO8 (aktiv LOW)

const int SCHWELLWERT = 350;       // 0..4095 – bei Bedarf anpassen
const unsigned long COOLDOWN_MS = 80;

// true = fortlaufende Werte (gut für Serial Plotter / Rauschcheck)
// false = nur ausgeben, wenn ein Schlag erkannt wird
const bool LIVE_STREAM = false;
const unsigned long STREAM_INTERVALL_MS = 30;

unsigned long letzterTreffer = 0;
unsigned long letzteStreamAusgabe = 0;
int ruheWert = 0;

void setup() {
  Serial.begin(115200);
  // Kurz warten, damit USB-CDC beim C3 nicht die Startzeilen verschluckt
  unsigned long start = millis();
  while (!Serial && (millis() - start < 2000)) {
    delay(10);
  }

  analogReadResolution(12);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);     // LED aus (aktiv LOW)

  long summe = 0;
  for (int i = 0; i < 64; i++) {
    summe += analogRead(PIEZO_PIN);
    delay(2);
  }
  ruheWert = summe / 64;

  Serial.println("=== Piezo Monitor bereit ===");
  Serial.print("Start-Ruhewert: ");
  Serial.print(ruheWert);
  Serial.print(" | Schwellwert: ");
  Serial.println(SCHWELLWERT);
}

void loop() {
  int wert = analogRead(PIEZO_PIN);
  int delta = abs(wert - ruheWert);
  unsigned long jetzt = millis();

  if (delta > SCHWELLWERT && (jetzt - letzterTreffer) > COOLDOWN_MS) {
    letzterTreffer = jetzt;

    // Grobe Schlagstärke (0..100) relativ zum Schwellwert
    int staerke = map(constrain(delta, SCHWELLWERT, 2500), SCHWELLWERT, 2500, 1, 100);

    digitalWrite(LED_PIN, LOW);    // LED an
    Serial.print("[");
    Serial.print(jetzt);
    Serial.print(" ms] HIT | ADC=");
    Serial.print(wert);
    Serial.print(" | Ruhe=");
    Serial.print(ruheWert);
    Serial.print(" | Delta=");
    Serial.print(delta);
    Serial.print(" | Staerke=");
    Serial.println(staerke);
    delay(25);
    digitalWrite(LED_PIN, HIGH);   // LED aus
  }

  if (LIVE_STREAM && (jetzt - letzteStreamAusgabe) >= STREAM_INTERVALL_MS) {
    letzteStreamAusgabe = jetzt;
    Serial.print("Ruhe:");
    Serial.print(ruheWert);
    Serial.print(",ADC:");
    Serial.print(wert);
    Serial.print(",Delta:");
    Serial.println(delta);
  }

  if (delta < 100) {
    ruheWert = (ruheWert * 98 + wert * 2) / 100;
  }

  delayMicroseconds(500);
}