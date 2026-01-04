#include <SPI.h>
#include <LoRa.h>

// lora
#define LORA_SS 10
#define LORA_RST 9
#define LORA_DIO0 2


#define PIR_PIN 8
#define VIB_PIN 3
#define TRIG_HC 4
#define ECHO_HC 5
#define OBS_PIN 6
#define LIGHT_INTENSITY 7


unsigned long previousTime = 0;
const unsigned long interval = 3000;

int pirSum = 0, vibSum = 0, obsSum = 0, lightSum = 0;
long distSum = 0;
int readings = 0;

// lora variables
int Obstacle2 = 0;
int Distance2 = 0;
bool loraReceived = false;


int measureDistance() {
  digitalWrite(TRIG_HC, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_HC, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_HC, LOW);

  long duration = pulseIn(ECHO_HC, HIGH, 30000);
  if (duration == 0) return -1;

  return duration * 0.034 / 2;
}


int round01(float v) { 
  return v >= 0.5 ? 1 : 0; 
}

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(VIB_PIN, INPUT);
  pinMode(OBS_PIN, INPUT);
  pinMode(LIGHT_INTENSITY, INPUT);
  pinMode(TRIG_HC, OUTPUT);
  pinMode(ECHO_HC, INPUT);

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("Error in LoRa");
    while (1);
  }

  Serial.println("Waiting for data...");
}

void loop() {

// read Lora from arduino 2
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String msg = "";

    while (LoRa.available()) {
      msg += (char)LoRa.read();
    }

   
    int idx_o = msg.indexOf("\"Obstacle2\":");
    if (idx_o != -1) {
      Obstacle2 = msg.substring(idx_o + 12).toInt();
    }

    int idx_d = msg.indexOf("\"Distance2\":");
    if (idx_d != -1) {
      Distance2 = msg.substring(idx_d + 12).toInt();
    }

    loraReceived = true;
  }


  int pir = digitalRead(PIR_PIN);
  int vib = digitalRead(VIB_PIN);
  int obs = digitalRead(OBS_PIN) == 0 ? 1 : 0;
  int light = digitalRead(LIGHT_INTENSITY) == 0 ? 1 : 0;

  int dist = measureDistance();
  if (dist < 0) dist = 0;

  pirSum += pir;
  vibSum += vib;
  obsSum += obs;
  lightSum += light;
  distSum += dist;
  readings++;


  if (millis() - previousTime >= interval) {
    previousTime = millis();

    float pirAvg = (float) pirSum / readings;
    float vibAvg = (float) vibSum / readings;
    float obsAvg = (float) obsSum / readings;
    float lightAvg = (float) lightSum / readings;
    long distAvg = distSum / readings;

    int pirRounded = round01(pirAvg);
    int vibRounded = round01(vibAvg);
    int obsRounded = round01(obsAvg);
    int lightRounded = round01(lightAvg);

    // Json with 2 arduino
    Serial.print("{");
    Serial.print("\"PIR\":"); Serial.print(pirRounded); Serial.print(",");
    Serial.print("\"Vibration\":"); Serial.print(vibRounded); Serial.print(",");
    Serial.print("\"Distance\":"); Serial.print(distAvg); Serial.print(",");
    Serial.print("\"Obstacle\":"); Serial.print(obsRounded); Serial.print(",");
    Serial.print("\"LightIntensity\":"); Serial.print(lightRounded); Serial.print(",");

    // data from arduino 2
    Serial.print("\"Obstacle2\":"); Serial.print(Obstacle2); Serial.print(",");
    Serial.print("\"Distance2\":"); Serial.print(Distance2);

    Serial.println("}");

  
    pirSum = vibSum = obsSum = lightSum = 0;
    distSum = 0;
    readings = 0;
  }
}
