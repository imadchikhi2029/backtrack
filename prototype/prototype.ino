
#include <Arduino.h>

#include "DFRobotDFPlayerMini.h"

// -------------------- PINS --------------------

const int TRIG_PIN = 3;
const int ECHO_PIN = 2;

const int VIBRATOR_PIN = 4;
const int VIBRATOR_ON = HIGH;
const int VIBRATOR_OFF = LOW;

const int DFPLAYER_RX_PIN = 20;  // XIAO receives from DFPlayer TX
const int DFPLAYER_TX_PIN = 21;  // XIAO sends to DFPlayer RX through 1k resistor

// -------------------- DFPLAYER --------------------

HardwareSerial dfSerial(1);
DFRobotDFPlayerMini dfPlayer;

bool dfPlayerReady = false;

const int DFPLAYER_VOLUME = 30;  // 0 to 30

// -------------------- AUDIO ZONES --------------------
//
// Audio uses ONLY 3 distance zones:
//
// File 0001 = farthest distance - 60 bpm
// File 0002 = third farthest / middle distance - 120 bpm
// File 0003 = closest distance within 1m - no bpm
//
// Zone 0: out of range / no reading

const int AUDIO_ZONE_NONE = 0;
const int AUDIO_ZONE_FARTHEST_60_BPM = 1;  // plays 0001
const int AUDIO_ZONE_120_BPM = 2;          // plays 0002
const int AUDIO_ZONE_CLOSEST = 3;          // plays 0003

const float AUDIO_CLOSEST_MAX_CM = 100.0;   // within 1 meter
const float AUDIO_MIDDLE_MAX_CM = 200.0;    // adjust if needed
const float AUDIO_FARTHEST_MAX_CM = 300.0;  // adjust if needed

int currentAudioZone = AUDIO_ZONE_NONE;
int lastAudioZone = -1;

// -------------------- BUZZ ZONES --------------------
//
// Buzzing uses 6 separate, more accurate distance zones:
//
// Buzz Zone 1: 0-50 cm = constant vibration
// Buzz Zone 2: 50-100 cm = very fast pulse
// Buzz Zone 3: 100-150 cm = fast pulse
// Buzz Zone 4: 150-200 cm = medium pulse
// Buzz Zone 5: 200-250 cm = slow pulse
// Buzz Zone 6: 250-300 cm = very slow pulse
// Buzz Zone 0: out of range / no reading = off

const int BUZZ_ZONE_NONE = 0;
const int BUZZ_ZONE_0_TO_50 = 1;
const int BUZZ_ZONE_50_TO_100 = 2;
const int BUZZ_ZONE_100_TO_150 = 3;
const int BUZZ_ZONE_150_TO_200 = 4;
const int BUZZ_ZONE_200_TO_250 = 5;
const int BUZZ_ZONE_250_TO_300 = 6;

const float BUZZ_DISTANCE_1_CM = 50.0;
const float BUZZ_DISTANCE_2_CM = 100.0;
const float BUZZ_DISTANCE_3_CM = 150.0;
const float BUZZ_DISTANCE_4_CM = 200.0;
const float BUZZ_DISTANCE_5_CM = 250.0;
const float BUZZ_DISTANCE_6_CM = 300.0;

int currentBuzzZone = BUZZ_ZONE_NONE;
int lastBuzzZone = -1;

bool vibratorState = false;
unsigned long lastVibratorChange = 0;

// -------------------- ULTRASONIC --------------------

float readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  Serial.print("Raw echo duration: ");
  Serial.print(duration);
  Serial.println(" us");

  if (duration == 0) {
    Serial.println("WARNING: No ultrasonic echo received.");
    return -1;
  }

  float distanceCM = duration * 0.0343 / 2.0;

  Serial.print("Distance: ");
  Serial.print(distanceCM);
  Serial.println(" cm");

  return distanceCM;
}

// -------------------- DISTANCE TO AUDIO ZONE --------------------

int getAudioZoneFromDistance(float distanceCM) {
  if (distanceCM < 0) {
    return AUDIO_ZONE_NONE;
  }

  if (distanceCM <= AUDIO_CLOSEST_MAX_CM) {
    return AUDIO_ZONE_CLOSEST;  // plays 0003
  }

  if (distanceCM <= AUDIO_MIDDLE_MAX_CM) {
    return AUDIO_ZONE_120_BPM;  // plays 0002
  }

  if (distanceCM <= AUDIO_FARTHEST_MAX_CM) {
    return AUDIO_ZONE_FARTHEST_60_BPM;  // plays 0001
  }

  return AUDIO_ZONE_NONE;
}

// -------------------- DISTANCE TO BUZZ ZONE --------------------

int getBuzzZoneFromDistance(float distanceCM) {
  if (distanceCM < 0) {
    return BUZZ_ZONE_NONE;
  }

  if (distanceCM <= BUZZ_DISTANCE_1_CM) {
    return BUZZ_ZONE_0_TO_50;
  }

  if (distanceCM <= BUZZ_DISTANCE_2_CM) {
    return BUZZ_ZONE_50_TO_100;
  }

  if (distanceCM <= BUZZ_DISTANCE_3_CM) {
    return BUZZ_ZONE_100_TO_150;
  }

  if (distanceCM <= BUZZ_DISTANCE_4_CM) {
    return BUZZ_ZONE_150_TO_200;
  }

  if (distanceCM <= BUZZ_DISTANCE_5_CM) {
    return BUZZ_ZONE_200_TO_250;
  }

  if (distanceCM <= BUZZ_DISTANCE_6_CM) {
    return BUZZ_ZONE_250_TO_300;
  }

  return BUZZ_ZONE_NONE;
}

// -------------------- AUDIO --------------------

void updateAudio(int audioZone) {
  if (audioZone == lastAudioZone) {
    return;
  }

  lastAudioZone = audioZone;

  if (!dfPlayerReady) {
    Serial.println("DFPlayer not ready, skipping audio.");
    return;
  }

  if (audioZone == AUDIO_ZONE_NONE) {
    Serial.println("Audio stopped: out of range.");
    dfPlayer.stop();
    return;
  }

  int fileNumber = audioZone;

  Serial.print("Playing audio file: /mp3/");
  Serial.print(fileNumber);
  Serial.println(" as numbered DFPlayer file");

  dfPlayer.playMp3Folder(fileNumber);
}

// -------------------- VIBRATOR BPM --------------------

void setVibrator(bool on) {
  digitalWrite(VIBRATOR_PIN, on ? VIBRATOR_ON : VIBRATOR_OFF);
  vibratorState = on;
}

void updateVibrator(int buzzZone) {
  unsigned long now = millis();

  if (buzzZone != lastBuzzZone) {
    lastBuzzZone = buzzZone;
    lastVibratorChange = now;

    Serial.print("Buzz zone changed to: ");
    Serial.println(buzzZone);

    if (buzzZone != BUZZ_ZONE_0_TO_50) {
      setVibrator(false);
    }
  }

  if (buzzZone == BUZZ_ZONE_NONE) {
    if (vibratorState) {
      Serial.println("Vibrator OFF: out of range.");
    }

    setVibrator(false);
    return;
  }

  if (buzzZone == BUZZ_ZONE_0_TO_50) {
    if (!vibratorState) {
      Serial.println("Vibrator CONSTANT ON: 0-50 cm.");
    }

    setVibrator(true);
    return;
  }

  unsigned long beatInterval;
  unsigned long buzzLength = 150;

  if (buzzZone == BUZZ_ZONE_50_TO_100) {
    beatInterval = 250;  // very fast pulse
  } else if (buzzZone == BUZZ_ZONE_100_TO_150) {
    beatInterval = 333;  // fast pulse
  } else if (buzzZone == BUZZ_ZONE_150_TO_200) {
    beatInterval = 500;  // medium pulse, 120 BPM feel
  } else if (buzzZone == BUZZ_ZONE_200_TO_250) {
    beatInterval = 667;  // slower pulse
  } else if (buzzZone == BUZZ_ZONE_250_TO_300) {
    beatInterval = 1000;  // slowest pulse, 60 BPM feel
  } else {
    setVibrator(false);
    return;
  }

  if (vibratorState) {
    if (now - lastVibratorChange >= buzzLength) {
      setVibrator(false);
      lastVibratorChange = now;

      Serial.println("Vibrator pulse OFF.");
    }
  } else {
    if (now - lastVibratorChange >= beatInterval - buzzLength) {
      setVibrator(true);
      lastVibratorChange = now;

      Serial.print("Vibrator pulse ON in buzz zone ");
      Serial.println(buzzZone);
    }
  }
}

// -------------------- SETUP --------------------

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("=================================");
  Serial.println("3-Audio-Zone / 6-Buzz-Zone System");
  Serial.println("=================================");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  pinMode(VIBRATOR_PIN, OUTPUT);
  digitalWrite(VIBRATOR_PIN, VIBRATOR_OFF);

  Serial.println("Pins:");
  Serial.print("TRIG: ");
  Serial.println(TRIG_PIN);
  Serial.print("ECHO: ");
  Serial.println(ECHO_PIN);
  Serial.print("VIBRATOR: ");
  Serial.println(VIBRATOR_PIN);
  Serial.print("DFPlayer RX pin: ");
  Serial.println(DFPLAYER_RX_PIN);
  Serial.print("DFPlayer TX pin: ");
  Serial.println(DFPLAYER_TX_PIN);

  Serial.println();
  Serial.println("Starting DFPlayer serial...");
  dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_RX_PIN, DFPLAYER_TX_PIN);
  delay(1000);

  Serial.println("Connecting to DFPlayer...");

  if (!dfPlayer.begin(dfSerial, false)) {
    Serial.println("ERROR: DFPlayer not found.");
    Serial.println("Ultrasonic and vibrator will still run.");
    dfPlayerReady = false;
  } else {
    Serial.println("DFPlayer connected!");
    dfPlayerReady = true;
    dfPlayer.volume(DFPLAYER_VOLUME);

    Serial.print("DFPlayer volume set to ");
    Serial.println(DFPLAYER_VOLUME);
  }

  Serial.println();
  Serial.println("Testing ultrasonic sensor...");

  for (int i = 0; i < 5; i++) {
    float d = readDistanceCM();

    Serial.print("Test ");
    Serial.print(i + 1);
    Serial.print(": ");

    if (d < 0) {
      Serial.println("NO READING");
    } else {
      Serial.print(d);
      Serial.println(" cm");
    }

    delay(500);
  }

  Serial.println();
  Serial.println("Setup complete.");
}

// -------------------- LOOP --------------------

void loop() {
  static unsigned long lastSensorRead = 0;
  const unsigned long SENSOR_READ_INTERVAL = 200;

  unsigned long now = millis();

  if (now - lastSensorRead >= SENSOR_READ_INTERVAL) {
    lastSensorRead = now;

    float distance = readDistanceCM();

    currentAudioZone = getAudioZoneFromDistance(distance);
    currentBuzzZone = getBuzzZoneFromDistance(distance);

    Serial.print("Current audio zone: ");

    if (currentAudioZone == AUDIO_ZONE_NONE) {
      Serial.println("NONE / out of range");
    } else if (currentAudioZone == AUDIO_ZONE_CLOSEST) {
      Serial.println("CLOSEST - file 0003");
    } else if (currentAudioZone == AUDIO_ZONE_120_BPM) {
      Serial.println("MIDDLE - file 0002");
    } else if (currentAudioZone == AUDIO_ZONE_FARTHEST_60_BPM) {
      Serial.println("FARTHEST - file 0001");
    }

    Serial.print("Current buzz zone: ");

    if (currentBuzzZone == BUZZ_ZONE_NONE) {
      Serial.println("NONE / out of range");
    } else if (currentBuzzZone == BUZZ_ZONE_0_TO_50) {
      Serial.println("0-50 cm - constant vibration");
    } else if (currentBuzzZone == BUZZ_ZONE_50_TO_100) {
      Serial.println("50-100 cm - very fast pulse");
    } else if (currentBuzzZone == BUZZ_ZONE_100_TO_150) {
      Serial.println("100-150 cm - fast pulse");
    } else if (currentBuzzZone == BUZZ_ZONE_150_TO_200) {
      Serial.println("150-200 cm - medium pulse");
    } else if (currentBuzzZone == BUZZ_ZONE_200_TO_250) {
      Serial.println("200-250 cm - slow pulse");
    } else if (currentBuzzZone == BUZZ_ZONE_250_TO_300) {
      Serial.println("250-300 cm - very slow pulse");
    }

    updateAudio(currentAudioZone);

    Serial.println("---------------------------------");
  }

  updateVibrator(currentBuzzZone);
}
