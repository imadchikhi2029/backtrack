// Ultrasonic pins
#define TRIG_PIN 2
#define ECHO_PIN 3

// Button simulation pins
#define BTN_ZONE1 4
#define BTN_ZONE2 6
#define BTN_ZONE3 7

#define ZONE3_MAX 200
#define ZONE2_MAX 400
#define ZONE1_MAX 600

int currentZone = 0;
int lastZone = 0;

long readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  long distance = duration * 0.034 / 2;

  return distance;
}

void pressButton(int pin) {
  digitalWrite(pin, HIGH);
  delay(200);
  digitalWrite(pin, LOW);
}

int getZone(long d) {
  if (d <= ZONE3_MAX) return 3;
  if (d <= ZONE2_MAX) return 2;
  if (d <= ZONE1_MAX) return 1;
  return 0;
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(BTN_ZONE1, OUTPUT);
  pinMode(BTN_ZONE2, OUTPUT);
  pinMode(BTN_ZONE3, OUTPUT);

  digitalWrite(BTN_ZONE1, LOW);
  digitalWrite(BTN_ZONE2, LOW);
  digitalWrite(BTN_ZONE3, LOW);
}

void loop() {
  long distance = readDistanceCM();
  currentZone = getZone(distance);

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm | Zone: ");
  Serial.println(currentZone);

  if (currentZone != lastZone) {
    if (currentZone == 1)
      pressButton(BTN_ZONE1);
    else if (currentZone == 2)
      pressButton(BTN_ZONE2);
    else if (currentZone == 3)
      pressButton(BTN_ZONE3);

    lastZone = currentZone;
    delay(800);
  }

  delay(100);
}
