// Intelligent Proximity Monitoring System — Version 1.0
// Arduino UNO + HC-SR04 + red, yellow and green warning LEDs.

float reading[5];
int index = 0;
int count = 0;
unsigned long lastSample = 0;

const int redPin = 2;
const int yellowPin = 6;
const int greenPin = 7;
const int trig = 4;
const int echo = 5;

enum WarningState {
    CLEAR,
    CAUTION,
    DANGER,
    FAULT
};

WarningState currentState = FAULT;

// Trigger the sensor and convert the echo pulse width to centimeters.
// Return -1 when no complete echo pulse is detected within the timeout.
float readDistance() {
    digitalWrite(trig, LOW);
    delayMicroseconds(2);

    digitalWrite(trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(trig, LOW);

    unsigned long duration = pulseIn(echo, HIGH, 30000);

    if (duration == 0) {
        return -1;
    }

    return duration * 0.0343 / 2;
}

// Circular buffer of up to five valid measurements.
float calculateMovingAverage(float distance) {
    reading[index] = distance;
    index++;

    if (count < 5) {
        count++;
    }

    if (index >= 5) {
        index = 0;
    }

    float sum = 0;

    for (int i = 0; i < count; i++) {
        sum += reading[i];
    }

    return sum / count;
}

// A raw reading within 20 cm takes precedence over smoothing.
void updateWarningState(float distance, float averageDistance) {
    if (distance == -1) {
        currentState = FAULT;
    }
    else if (distance <= 20 || averageDistance <= 20) {
        currentState = DANGER;
    }
    else if (averageDistance > 20 && averageDistance <= 50) {
        currentState = CAUTION;
    }
    else if (averageDistance > 50) {
        currentState = CLEAR;
    }
}

// Display the current warning state; FAULT uses a blinking red LED.
void updateLEDs(unsigned long now) {
    if (currentState == DANGER) {
        digitalWrite(redPin, HIGH);
        digitalWrite(yellowPin, LOW);
        digitalWrite(greenPin, LOW);
    }
    else if (currentState == CAUTION) {
        digitalWrite(redPin, LOW);
        digitalWrite(yellowPin, HIGH);
        digitalWrite(greenPin, LOW);
    }
    else if (currentState == CLEAR) {
        digitalWrite(redPin, LOW);
        digitalWrite(yellowPin, LOW);
        digitalWrite(greenPin, HIGH);
    }
    else if (currentState == FAULT) {
        digitalWrite(redPin, (now / 250) % 2);
        digitalWrite(yellowPin, LOW);
        digitalWrite(greenPin, LOW);
    }
}

// Report measurements and state for monitoring and experiments.
void printMeasurements(float distance, float averageDistance) {
    if (currentState == FAULT) {
        Serial.println("No echo | State: FAULT");
        return;
    }

    Serial.print("Raw: ");
    Serial.print(distance);
    Serial.print(" cm | Average: ");
    Serial.print(averageDistance);
    Serial.print(" cm | State: ");

    if (currentState == DANGER) {
        Serial.println("DANGER");
    }
    else if (currentState == CAUTION) {
        Serial.println("CAUTION");
    }
    else if (currentState == CLEAR) {
        Serial.println("CLEAR");
    }
}

void setup() {
    pinMode(trig, OUTPUT);
    pinMode(echo, INPUT);
    digitalWrite(trig, LOW);

    pinMode(redPin, OUTPUT);
    pinMode(yellowPin, OUTPUT);
    pinMode(greenPin, OUTPUT);

    Serial.begin(9600);
}

void loop() {
    unsigned long now = millis();

    // Schedule a measurement approximately every 100 ms.
    if (now - lastSample >= 100) {
        lastSample = now;

        float distance = readDistance();
        float averageDistance = -1;

        // Missing echoes must not enter the moving average buffer.
        if (distance != -1) {
            averageDistance = calculateMovingAverage(distance);
        }

        updateWarningState(distance, averageDistance);
        updateLEDs(now);
        printMeasurements(distance, averageDistance);
    }
}
