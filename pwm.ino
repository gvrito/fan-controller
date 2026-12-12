const int tempSensorPin = A0;
const int fanPwmOutPin = 6;   // Change if desired

float currTemperature;
int pwmDuty;

const float tempForFanStartup = 81.0;
const float tempForFanOnFull = 90.0;

void setup()
{
    Serial.begin(115200);

    analogReadResolution(12);  // ESP32 ADC 0-4095

    pinMode(fanPwmOutPin, OUTPUT);

    analogWrite(fanPwmOutPin, 0);
}

void loop()
{
    readAndTranslateTempSensor();
    calculateAndSendPWM();

    Serial.print("Temp: ");
    Serial.print(currTemperature);
    Serial.print(" C   PWM: ");
    Serial.println(pwmDuty);

    delay(200);
}

void readAndTranslateTempSensor()
{
    long sum = 0;

    for (int i = 0; i < 16; i++)
    {
        sum += analogRead(tempSensorPin);
    }

    float adc = sum / 16.0f;

    // Calibration:
    // 1080 ADC = 77°C
    // 800 ADC = 90°C

    currTemperature =
        77.0f +
        ((adc - 1080.0f) * (90.0f - 77.0f))
        / (800.0f - 1080.0f);
}

void calculateAndSendPWM()
{
    if (currTemperature < tempForFanStartup)
    {
        pwmDuty = 0;
    }
    else if (currTemperature >= tempForFanOnFull)
    {
        pwmDuty = 255;
    }
    else
    {
        float pct =
            (currTemperature - tempForFanStartup) /
            (tempForFanOnFull - tempForFanStartup);

        // 50% -> 100%
        pwmDuty = (int)(127.0f + pct * (255.0f - 127.0f));
    }

    analogWrite(fanPwmOutPin, pwmDuty);
}