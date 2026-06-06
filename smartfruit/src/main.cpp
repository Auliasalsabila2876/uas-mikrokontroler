// =====================================================
// SMART FRUIT RIPENESS & QUALITY DETECTOR (V4.0)
// ESP32 + TCS3200 + MQ135 + OLED SSD1306
// =====================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ================= OLED =================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ================= DHT11 =================
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ================= TCS3200 =================
#define S0 25
#define S1 26
#define S2 27
#define S3 14
#define sensorOut 12

// ================= MQ135 =================
#define MQ135_PIN 34

// ================= LED =================
#define LED_MATANG 18
#define LED_MENTAH 19
#define LED_BUSUK 15

// ================= BUTTON =================
#define BUTTON_PIN 5

// ================= VARIABLE =================
int redValue = 0;
int greenValue = 0;
int blueValue = 0;
int gasValue = 0;

int fruitMode = 0;

String fruitName[3] = {
  "PISANG",
  "TOMAT",
  "JERUK"
};

bool lastButtonState = HIGH;

// =====================================================
void setLED(bool mentah, bool matang, bool busuk);

// =====================================================
// Membaca TCS3200 rata-rata 5 kali agar lebih stabil
// =====================================================
long readFreq(int s2val, int s3val) {

  digitalWrite(S2, s2val);
  digitalWrite(S3, s3val);

  delay(10);

  long total = 0;

  for (int i = 0; i < 5; i++) {
    total += pulseIn(sensorOut, LOW);
  }

  return total / 5;
}

// =====================================================
void setup() {

  Serial.begin(115200);

  Wire.begin(21, 22);

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("OLED gagal!");

    while (true);
  }

  // DHT11
  dht.begin();

  // TCS3200
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(sensorOut, INPUT);

  digitalWrite(S0, HIGH);
  digitalWrite(S1, LOW);

  // LED
  pinMode(LED_MATANG, OUTPUT);
  pinMode(LED_MENTAH, OUTPUT);
  pinMode(LED_BUSUK, OUTPUT);

  // Tombol
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  setLED(false, false, false);

  // =================================================
  // WARMUP MQ135
  // =================================================

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  for (int i = 60; i >= 0; i--) {

    display.clearDisplay();

    display.setCursor(10, 10);
    display.println("Warmup MQ135");

    display.setCursor(10, 25);
    display.print("Tunggu : ");
    display.print(i);
    display.println(" dtk");

    display.setCursor(10, 42);
    display.println("Jangan Scan!");

    display.display();

    delay(1000);
  }

  display.clearDisplay();
  display.setCursor(15, 20);
  display.println("SMART DETECTOR");

  display.setCursor(15, 35);
  display.println("READY!");

  display.display();

  delay(1500);
}

// =====================================================
void loop() {

  // =================================================
  // Tombol Ganti Jenis Buah
  // =================================================

  bool buttonState = digitalRead(BUTTON_PIN);

  if (buttonState == LOW && lastButtonState == HIGH) {

    fruitMode++;

    if (fruitMode > 2) {
      fruitMode = 0;
    }

    delay(250);
  }

  lastButtonState = buttonState;

  // =================================================
  // Baca Sensor
  // =================================================

  float suhu = dht.readTemperature();
  float lembap = dht.readHumidity();

  if (isnan(suhu)) suhu = 0;
  if (isnan(lembap)) lembap = 0;

  gasValue = analogRead(MQ135_PIN);

  redValue = readFreq(LOW, LOW);
  greenValue = readFreq(HIGH, HIGH);
  blueValue = readFreq(LOW, HIGH);

  String statusBuah = "";

  // =================================================
  // PISANG
  // Data Asli:
  // Mentah : 395 - 420
  // Matang : 450 - 500
  // Busuk  : 900 - 1000
  // =================================================

  if (fruitMode == 0) {

    if (gasValue < 430) {

      statusBuah = "MENTAH";
      setLED(true, false, false);

    }
    else if (gasValue < 700) {

      statusBuah = "MATANG";
      setLED(false, true, false);

    }
    else {

      statusBuah = "BUSUK";
      setLED(false, false, true);
    }
  }

  // =================================================
  // TOMAT (Threshold Sementara)
  // =================================================

  else if (fruitMode == 1) {

    if (gasValue < 750) {

      statusBuah = "MENTAH";
      setLED(true, false, false);

    }
    else if (gasValue < 930) {

      statusBuah = "MATANG";
      setLED(false, true, false);

    }
    else {

      statusBuah = "BUSUK";
      setLED(false, false, true);
    }
  }

  // =================================================
  // JERUK (Threshold Sementara)
  // =================================================

  else if (fruitMode == 2) {

    if (gasValue < 800) {

      statusBuah = "MENTAH";
      setLED(true, false, false);

    }
    else if (gasValue < 950) {

      statusBuah = "MATANG";
      setLED(false, true, false);

    }
    else {

      statusBuah = "BUSUK";
      setLED(false, false, true);
    }
  }

  // =================================================
  // OLED DISPLAY
  // DHT11 TIDAK DITAMPILKAN
  // =================================================

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(WHITE);

  display.setCursor(0, 0);
  display.print("Buah: ");
  display.println(fruitName[fruitMode]);

  display.setCursor(0, 16);
  display.print("R:");
  display.print(redValue);

  display.print(" G:");
  display.print(greenValue);

  display.setCursor(0, 30);
  display.print("B:");
  display.print(blueValue);

  display.setCursor(64, 30);
  display.print("Gas:");
  display.print(gasValue);

  display.setCursor(0, 50);
  display.print("Status:");
  display.println(statusBuah);

  display.display();

  // =================================================
  // SERIAL MONITOR
  // =================================================

  Serial.printf(
    "[%s] R:%d G:%d B:%d Gas:%d -> %s\n",
    fruitName[fruitMode].c_str(),
    redValue,
    greenValue,
    blueValue,
    gasValue,
    statusBuah.c_str()
  );

  delay(800);
}

// =====================================================
void setLED(bool mentah, bool matang, bool busuk) {

  digitalWrite(LED_MENTAH, mentah ? HIGH : LOW);
  digitalWrite(LED_MATANG, matang ? HIGH : LOW);
  digitalWrite(LED_BUSUK, busuk ? HIGH : LOW);
}