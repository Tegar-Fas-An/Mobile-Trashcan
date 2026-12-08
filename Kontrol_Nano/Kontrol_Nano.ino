// #include <Wire.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_SSD1306.h>

// OLED SSD1306
// #define SCREEN_WIDTH 128
// #define SCREEN_HEIGHT 64
// Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Input Digital
const int pinStart = A2; // Start
const int pinStop  = 2;  // Stop / Mendekat

// Output PWM Motor
const int motorKiriMaju    = 3; // PWM 1
const int motorKiriMundur  = 5; // PWM 2
const int motorKananMaju   = 6; // PWM 3
const int motorKananMundur = 9; // PWM 4

// Sensor Ultrasonik
const int trig1 = 4,  echo1 = 7;  // Sensor 1
const int trig2 = 8,  echo2 = 12; // Sensor 2
const int trig3 = A0, echo3 = A1; // Sensor 3

// Parameter
const int kecepatanMaju    = 180;
const int kecepatanPutar   = 160;
const int batasJarak       = 20;
const int batasJarakTengah = 10;

// Status Sistem
enum StatusSistem {
  STANDBY,
  MENCARI,
  MENDEKAT,
  STOP
};

StatusSistem statusSistem = STANDBY;
int prevStop = LOW;

void setup() {
  Serial.begin(9600);

  // Inisialisasi OLED
  /*
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED gagal terdeteksi");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  */

  pinMode(pinStart, INPUT);
  pinMode(pinStop, INPUT);

  pinMode(motorKiriMaju, OUTPUT);
  pinMode(motorKiriMundur, OUTPUT);
  pinMode(motorKananMaju, OUTPUT);
  pinMode(motorKananMundur, OUTPUT);

  pinMode(trig1, OUTPUT); pinMode(echo1, INPUT);
  pinMode(trig2, OUTPUT); pinMode(echo2, INPUT);
  pinMode(trig3, OUTPUT); pinMode(echo3, INPUT);

  motorBerhenti();
}

void loop() {
  int statusStart = digitalRead(pinStart);
  int statusStop  = digitalRead(pinStop);

  // Pembacaan 3 Sensor
  long jarak1 = bacaJarak(trig1, echo1);
  delay(15);
  long jarak2 = bacaJarak(trig2, echo2);
  delay(15);
  long jarak3 = bacaJarak(trig3, echo3);

  bool s1      = (jarak1 > 0 && jarak1 < batasJarak);
  bool s2      = (jarak2 > 0 && jarak2 < batasJarak);
  bool s3      = (jarak3 > 0 && jarak3 < batasJarak);
  bool s2Dekat = (jarak2 > 0 && jarak2 < batasJarakTengah);

  // STATUS 1 & 4: STANDBY / STOP
  if (statusSistem == STANDBY || statusSistem == STOP) {
    motorBerhenti();
    const char* labelStatus = (statusSistem == STANDBY) ? "STANDBY" : "STOP";
    // tampilOLED(labelStatus, "DIAM", jarak1, jarak2, jarak3);

    if (statusStart == HIGH) {
      statusSistem = MENCARI;
    } else if (statusStop == HIGH && prevStop == LOW) {
      statusSistem = MENDEKAT;
    }

    Serial.print(labelStatus);
    Serial.print(" | U1: "); Serial.print(jarak1);
    Serial.print(" | U2: "); Serial.print(jarak2);
    Serial.print(" | U3: "); Serial.println(jarak3);

    prevStop = statusStop;
    delay(80);
    return;
  }

  // STATUS 3: MENDEKAT
  if (statusSistem == MENDEKAT) {
    if (s2) {
      motorBerhenti();
      statusSistem = STOP;
      // tampilOLED("STOP", "DIAM", jarak1, jarak2, jarak3);
      Serial.println("MENDEKAT SELESAI -> STOP");
      prevStop = statusStop;
      delay(80);
      return;
    }

    int pwmKiri  = kecepatanMaju;
    int pwmKanan = kecepatanMaju;

    if (s1) {
      pwmKiri  += 10;
      pwmKanan -= 20;
    }
    if (s3) {
      pwmKanan += 10;
      pwmKiri  -= 20;
    }

    pwmKiri  = constrain(pwmKiri, 0, 255);
    pwmKanan = constrain(pwmKanan, 0, 255);

    motorMaju(pwmKiri, pwmKanan);
    // tampilOLED("MENDEKAT", "MAJU", jarak1, jarak2, jarak3);

    Serial.print("MENDEKAT | U1: "); Serial.print(jarak1);
    Serial.print(" | U2: ");       Serial.print(jarak2);
    Serial.print(" | U3: ");       Serial.println(jarak3);

    prevStop = statusStop;
    delay(50);
    return;
  }

  // STATUS 2: MENCARI
  if (statusStop == HIGH) {
    statusSistem = MENDEKAT;
    prevStop = statusStop;
    return;
  }

  Serial.print("MENCARI | U1: "); Serial.print(jarak1);
  Serial.print(" | U2: ");      Serial.print(jarak2);
  Serial.print(" | U3: ");      Serial.print(jarak3);

  if (s1 && s2 && s3) {
    Serial.println(" | KANAN 7s");
    // tampilOLED("MENCARI", "KANAN", jarak1, jarak2, jarak3);
    putarKanan(kecepatanPutar);
    tungguDenganCekD2(1000);
  } 
  else if (s2Dekat) {
    Serial.println(" | KANAN 7s");
    // tampilOLED("MENCARI", "KANAN", jarak1, jarak2, jarak3);
    putarKanan(kecepatanPutar);
    tungguDenganCekD2(1000);
  } 
  else if (s1 && s2) {
    Serial.println(" | KANAN 4s");
    // tampilOLED("MENCARI", "KANAN", jarak1, jarak2, jarak3);
    putarKanan(kecepatanPutar);
    tungguDenganCekD2(500);
  } 
  else if (s2 && s3) {
    Serial.println(" | KIRI 4s");
    // tampilOLED("MENCARI", "KIRI", jarak1, jarak2, jarak3);
    putarKiri(kecepatanPutar);
    tungguDenganCekD2(500);
  } 
  else if (s1) {
    Serial.println(" | KANAN 2.5s");
    // tampilOLED("MENCARI", "KANAN", jarak1, jarak2, jarak3);
    putarKanan(kecepatanPutar);
    tungguDenganCekD2(200);
  } 
  else if (s3) {
    Serial.println(" | KIRI 2.5s");
    // tampilOLED("MENCARI", "KIRI", jarak1, jarak2, jarak3);
    putarKiri(kecepatanPutar);
    tungguDenganCekD2(200);
  } 
  else {
    Serial.println(" | MAJU");
    // tampilOLED("MENCARI", "MAJU", jarak1, jarak2, jarak3);
    motorMaju(kecepatanMaju, kecepatanMaju);
  }

  prevStop = statusStop;
  delay(50);
}

// Fungsi Tampilan OLED
/*
void tampilOLED(const char* kondisi, const char* arah, long u1, long u2, long u3) {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("Kondisi: ");
  display.println(kondisi);

  display.setCursor(0, 12);
  display.print("Arah   : ");
  display.println(arah);

  display.drawLine(0, 24, 127, 24, SSD1306_WHITE);

  display.setCursor(0, 30);
  display.print("Sensor 1: ");
  display.print(u1);
  display.println(" cm");

  display.setCursor(0, 42);
  display.print("Sensor 2: ");
  display.print(u2);
  display.println(" cm");

  display.setCursor(0, 54);
  display.print("Sensor 3: ");
  display.print(u3);
  display.println(" cm");

  display.display();
}
*/

// Fungsi Pendukung
void tungguDenganCekD2(unsigned long durasiMs) {
  unsigned long waktuMulai = millis();
  while (millis() - waktuMulai < durasiMs) {
    if (digitalRead(pinStop) == HIGH) {
      statusSistem = MENDEKAT;
      prevStop = HIGH;
      return;
    }
    delay(20);
  }
}

void motorMaju(int kecKiri, int kecKanan) {
  analogWrite(motorKiriMaju, kecKiri);
  analogWrite(motorKiriMundur, 0);
  analogWrite(motorKananMaju, kecKanan);
  analogWrite(motorKananMundur, 0);
}

void putarKanan(int kecepatan) {
  analogWrite(motorKiriMaju, kecepatan);
  analogWrite(motorKiriMundur, 0);
  analogWrite(motorKananMaju, 0);
  analogWrite(motorKananMundur, kecepatan);
}

void putarKiri(int kecepatan) {
  analogWrite(motorKiriMaju, 0);
  analogWrite(motorKiriMundur, kecepatan);
  analogWrite(motorKananMaju, kecepatan);
  analogWrite(motorKananMundur, 0);
}

void motorBerhenti() {
  analogWrite(motorKiriMaju, 0);
  analogWrite(motorKiriMundur, 0);
  analogWrite(motorKananMaju, 0);
  analogWrite(motorKananMundur, 0);
}

long bacaJarak(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long durasi = pulseIn(echoPin, HIGH, 30000);
  if (durasi == 0) return -1;
  return durasi * 0.034 / 2;
}