#include <ESP32Servo.h>

const int TRIG_PIN  = 5;
const int ECHO_PIN  = 18;
const int LED_PIN   = 2;
const int BUZ_PIN   = 4;
const int BTN_PIN   = 15;
const int SERVO_PIN = 13;

const float AUTO_TAVOLSAG_CM = 25.0; 
const int ZARVA_SZOG  = 0;           
const int NYITVA_SZOG = 90;          
const unsigned long ZARASI_KESLELTETES_MS = 2000; 

Servo sorompo;
bool sorompoNyitva = false;
bool szervizMod    = false;
unsigned long utolsoEszlelesIdeje = 0;

float tavolsagCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long idotartam = pulseIn(ECHO_PIN, HIGH, 30000);
  if (idotartam == 0) return -1.0;
  return (idotartam * 0.0343f) / 2.0f;
}

void nyitSorompo(const char* ok) {
  if (!sorompoNyitva) {
    sorompoNyitva = true;
    sorompo.write(NYITVA_SZOG);
    digitalWrite(LED_PIN, HIGH);
    tone(BUZ_PIN, 1200, 150);
    Serial.print("Sorompo NYITVA (");
    Serial.print(ok);
    Serial.println(")");
  }
}

void zarSorompo() {
  if (sorompoNyitva) {
    sorompoNyitva = false;
    sorompo.write(ZARVA_SZOG);
    digitalWrite(LED_PIN, LOW);
    tone(BUZ_PIN, 800, 150);
    Serial.println("Jarmu elhaladt -> Sorompo ZARVA.");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZ_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  sorompo.attach(SERVO_PIN);
  sorompo.write(ZARVA_SZOG);
  digitalWrite(LED_PIN, LOW);

  Serial.println("Automata okos sorompo elindult. Uzemmod: AUTOMATA");
}

void loop() {
  if (digitalRead(BTN_PIN) == LOW) {
    szervizMod = !szervizMod;
    if (szervizMod) {
      Serial.println("SZERVIZ MOD AKTIV: Sorompo tartosan nyitva.");
      nyitSorompo("Szerviz mod");
    } else {
      Serial.println("AUTOMATA MOD VISSZAALLITVA.");
      utolsoEszlelesIdeje = millis();
    }
    delay(350);
  }

  if (szervizMod) {
    delay(100);
    return;
  }

  float tav = tavolsagCm();
  bool autoElotte = (tav > 0 && tav < AUTO_TAVOLSAG_CM);

  if (autoElotte) {
    utolsoEszlelesIdeje = millis();
    if (!sorompoNyitva) {
      Serial.print("Jarmu erzekelve (");
      Serial.print(tav, 1);
      Serial.println(" cm)!");
      nyitSorompo("Automata erzekeles");
    }
  } else {
    // Ha már nincs autó előtte, és letelt a 2 másodperces biztonsági várakozás
    if (sorompoNyitva && (millis() - utolsoEszlelesIdeje >= ZARASI_KESLELTETES_MS)) {
      zarSorompo();
    }
  }

  delay(100);
}