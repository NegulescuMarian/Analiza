#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

/* ================= OLED ================= */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

/* ================= PINI ================= */
#define ACS_PIN     PA0   // Curent ACS712
#define VOLT_PIN    PA1   // Divizor tensiune

/* ================= CONSTANTE ================= */
#define ADC_REF       3.3
#define ADC_RES       4095.0
#define ACS_SENS      0.100     // 100 mV/A pentru ACS712-20A
#define DIV_FACTOR    11.0      // (100k + 10k) / 10k

float offsetVoltage = 1.65;

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);

  Wire.setSCL(PB6);
  Wire.setSDA(PB7);
  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);

  calibrateACS712();

  display.setCursor(0, 0);
  display.println("Energy Monitor");
  display.println("Initializing...");
  display.display();
  delay(1500);
}

/* ================= LOOP ================= */
void loop() {
  float voltage = readVoltage();
  float current = readCurrent();
  float power   = voltage * current;

  showOLED(voltage, current, power);
  sendSerial(voltage, current, power);

  delay(1000);
}

/* ================= FUNCTII ================= */

void calibrateACS712() {
  long sum = 0;
  for (int i = 0; i < 500; i++) {
    sum += analogRead(ACS_PIN);
    delay(2);
  }
  float avg = sum / 500.0;
  offsetVoltage = (avg * ADC_REF) / ADC_RES;
}

float readCurrent() {
  const int samples = 200;
  float sum = 0;

  for (int i = 0; i < samples; i++) {
    int adc = analogRead(ACS_PIN);
    float v = (adc * ADC_REF) / ADC_RES;
    float iInst = (v - offsetVoltage) / ACS_SENS;
    sum += iInst * iInst;
  }

  float rms = sqrt(sum / samples);

  // Prag zgomot
  if (rms < 0.15) rms = 0;

  return rms;
}

float readVoltage() {
  const int samples = 50;
  long sum = 0;

  for (int i = 0; i < samples; i++) {
    sum += analogRead(VOLT_PIN);
    delay(2);
  }

  float adcAvg = sum / (float)samples;
  float vADC = (adcAvg * ADC_REF) / ADC_RES;
  float vReal = vADC * DIV_FACTOR;

  return vReal;
}

void showOLED(float v, float i, float p) {
  display.clearDisplay();

  display.setCursor(0, 0);
  display.println("Mini Energy Meter");

  display.setCursor(0, 16);
  display.print("U: ");
  display.print(v, 2);
  display.println(" V");

  display.setCursor(0, 28);
  display.print("I: ");
  display.print(i, 2);
  display.println(" A");

  display.setCursor(0, 40);
  display.print("P: ");
  display.print(p, 2);
  display.println(" W");

  display.setCursor(0, 54);
  display.println("Logging -> SD card");

  display.display();
}

void sendSerial(float v, float i, float p) {
  Serial.print("U=");
  Serial.print(v, 2);
  Serial.print(" V | I=");
  Serial.print(i, 3);
  Serial.print(" A | P=");
  Serial.print(p, 2);
  Serial.println(" W");
}
