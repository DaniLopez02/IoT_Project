#include <SPI.h>
#include <LoRa.h>

#define LORA_SS 10
#define LORA_RST 9
#define LORA_DIO0 2


#define TRIG_HC 4
#define ECHO_HC 5
#define OBS_PIN 6

// Time window 
unsigned long previousTime = 0;
const unsigned long interval = 3000;

int obsSum = 0;
long distSum = 0;
int readings = 0;


int measureDistance() {
  digitalWrite(TRIG_HC, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_HC, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_HC, LOW);

  long duration = pulseIn(ECHO_HC, HIGH, 30000);
  if (duration == 0) return -1;

  int distance = duration * 0.034 / 2;
  return distance;
}


int round01(float value) {
  return value >= 0.5 ? 1 : 0;
}

void setup() {
  Serial.begin(115200);

  pinMode(OBS_PIN, INPUT);
  pinMode(TRIG_HC, OUTPUT);
  pinMode(ECHO_HC, INPUT);

  Serial.println("Sending data via LoRa");

 
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) { 
    Serial.println("Error in lora");
    while (1);
  }
  Serial.println("lora is working");
}

void loop() {
  
  int obsRaw = digitalRead(OBS_PIN);
  int obs = (obsRaw == 0) ? 1 : 0;

  int dist = measureDistance();
  if (dist < 0) dist = 0;

  
  obsSum += obs;
  distSum += dist;
  readings++;

  
  if (millis() - previousTime >= interval) {
    previousTime = millis();

    float obsAvg = (float)obsSum / readings;
    long distAvg = distSum / readings;

    int obsRounded = round01(obsAvg);

    //  JSON 
    String json = "{";
    json += "\"Obstacle2\":" + String(obsRounded) + ",";
    json += "\"Distance2\":" + String(distAvg);
    json += "}";

   
   // Serial.print("::");
    Serial.println(json);

   
    LoRa.beginPacket();
    LoRa.print(json);
    LoRa.endPacket();

    // --- Reset accumulators ---
    obsSum = 0;
    distSum = 0;
    readings = 0;
  }
}
