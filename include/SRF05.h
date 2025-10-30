#ifndef SRF05_H
#define SRF05_H

#include <Arduino.h>

class SRF05
{
private:
    int trigPin;
    int echoPin;
    float correctionFactor;

public:
    SRF05(int trig, int echo)
    {
        trigPin = trig;
        echoPin = echo;
        correctionFactor = 1.0;

        pinMode(trigPin, OUTPUT);
        pinMode(echoPin, INPUT);
    }

    void setCorrectionFactor(float factor)
    {
        correctionFactor = factor;
    }

    int getCentimeter()
    {
        digitalWrite(trigPin, LOW);
        delayMicroseconds(2);
        digitalWrite(trigPin, HIGH);
        delayMicroseconds(10);
        digitalWrite(trigPin, LOW);

        long duration = pulseIn(echoPin, HIGH);
        return (int)((duration / 58.0) * correctionFactor);
    }
};

#endif