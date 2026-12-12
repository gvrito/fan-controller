# Arduino PWM Radiator Fan Controller

> A compact coolant-temperature-controlled PWM output for OEM-style radiator fan controllers.

This project reads an analog temperature sensor with an Arduino Nano ESP32 and drives a radiator fan controller using an 8-bit PWM signal. It is designed for Mazda, Mitsubishi, and Infiniti fan controller module **P/N 21493B210B**, and can be adapted to control other compatible PWM fan modules or 12 V fans through an appropriate interface.

This work was heavily influenced by the **LS1Tech** forum thread [Variable Speed PWM Fan Control, Under $25, Less DIY](https://ls1tech.com/forums/forced-induction/1906766-variable-speed-pwm-fan-control-under-25-less-diy.html).

**Firmware file:** [`pwm.ino`](pwm.ino)

> [!IMPORTANT]
> **Fail-safe behavior:** The OEM fan controller ramps the fan to 100% when it stops receiving a PWM signal. This means loss of Arduino PWM output, Arduino failure, or certain circuit faults will cause full-speed fan operation instead of engine overheating.

---

## Features

- **Automatic temperature control** with a configurable fan start point and full-speed point
- **Linear PWM ramp** from 50% to 100%
- **16-sample ADC averaging** to reduce electrical noise
- **12-bit ADC resolution** for detailed temperature measurements
- **Serial telemetry** for live temperature and PWM monitoring
- Simple, single-file firmware with no external libraries

---

## How It Works

The firmware repeatedly performs three steps:

1. Reads the analog temperature sensor 16 times and averages the samples.
2. Converts the ADC value to degrees Celsius using a two-point calibration.
3. Converts the temperature to an 8-bit PWM duty cycle and writes it to the output pin.

| Temperature | PWM value | Duty cycle | Fan state |
|---|---:|---:|---|
| Below 81°C | `0` | 0% | Off |
| 81°C | `127` | ~50% | Minimum ramp output |
| 81°C to 90°C | `127` to `255` | 50% to 100% | Linear ramp |
| 90°C or higher | `255` | 100% | Full speed |

The serial output is updated every 200 ms at `115200` baud.

```text
Temp: 84.50 C   PWM: 174
```

---

## Hardware

### Printable Enclosure

A waterproof, rugged printable case is available for mounting the Arduino Nano ESP32 anywhere in the engine bay:

- [Rugged Waterproof Case for Arduino Nano ESP32](https://www.printables.com/model/1954463-rugged-waterproof-case-for-arduino-nano-esp32)

The enclosure supports secure mounting and protection from water and road debris.

### Pin Assignment

| Component | Nano ESP32 pin | Configuration |
|---|---:|---|
| Temperature sensor signal | `A0` | 12-bit analog input, 16-sample averaging |
| Sensor circuit reference | `3.3 V`/`REF` | Reference voltage for the resistor network |
| PWM output | `D6` | 8-bit PWM, `0–255` |

### Recommended Wiring

```text
3.3 V REF ──> Fixed resistor (calculated for the application) ──> A0/signal node
                                                                     │
                                                                     └──> NTC temperature sensor ──> GND

Arduino GND  ──> NTC sensor GND
Arduino GND  ──> Fan-controller GND
Arduino D6   ──> Fan-controller PWM input
```

> [!IMPORTANT]
> **Common ground:** The PWM fan controller, temperature sensor, and Arduino must share a common ground.
>
> **Never connect +12 V directly to the Arduino.** The car's electrical system voltage must first pass through a suitable buck converter to produce a regulated, board-compatible voltage at the Arduino supply input. Do not connect raw +12 V automotive supply or switched 12 V to the Nano ESP32 GPIO pins or ADC input.
>
> **Temperature sensor circuit:** The circuit uses the Arduino's `3.3 V`/`REF` output with a fixed resistor toward `A0`, followed by a two-terminal NTC coolant sensor. The NTC sensor connects to ground, and `A0` measures the voltage at the resistor/sensor node. The example setup uses an NTC sensor rated at `10 kΩ` at 25°C, but that resistance is a characteristic of the sensor—not a value the end-user can assume for every sensor.
>
> The fixed resistor value must be calculated for the specific sensor, its resistance-temperature curve, the supply voltage, and the application's temperature range. It cannot be specified universally. Verify the `A0` voltage and all supply voltages with a multimeter before installation.

---

## Calibration

The firmware maps the sensor ADC reading linearly between two calibrated reference points:

| Degrees Celsius | ADC value |
|---:|---:|
| 77°C | `1080` |
| 90°C | `800` |

The conversion is:

```cpp
currTemperature =
    77.0f +
    ((adc - 1080.0f) * (90.0f - 77.0f))
    / (800.0f - 1080.0f);
```

To calibrate for a different sensor:

1. Record the ADC value at two known temperatures.
2. Replace `1080` and `800` with the measured low/high ADC values.
3. Replace `77.0` and `90.0` with the corresponding temperatures.
4. Make sure the linear formula accounts for whether ADC values increase or decrease as temperature rises.

---

## Configuration

Adjust these constants near the top of [`pwm.ino`](pwm.ino):

```cpp
const int tempSensorPin = A0;
const int fanPwmOutPin = 6;

const float tempForFanStartup = 81.0;
const float tempForFanOnFull = 90.0;
```

- `tempSensorPin` — Analog input connected to the temperature sensor
- `fanPwmOutPin` — PWM output connected to the fan controller
- `tempForFanStartup` — Temperature at which the fan begins at 50% duty cycle
- `tempForFanOnFull` — Temperature at which the fan reaches 100% duty cycle

---

## Firmware Behavior

At startup, the firmware configures:

- Serial communication at `115200` baud
- A 12-bit ADC range of `0–4095`
- Pin `D6` as a PWM output
- An initial PWM duty cycle of `0`

Every 200 ms, the firmware:

1. Samples `A0` 16 times
2. Calculates the average ADC reading
3. Converts it to Celsius
4. Computes a duty cycle from 0 to 255
5. Writes the PWM value to `D6`
6. Prints temperature and PWM telemetry over Serial

---

## Uploading the Firmware

### Arduino IDE

1. Install the **Arduino Nano ESP32** board package.
2. Connect the board and select **Tools → Board → Arduino Nano ESP32**.
3. Select the correct serial port.
4. Open [`pwm.ino`](pwm.ino).
5. Compile and upload the sketch.
6. Open **Serial Monitor** and set the baud rate to `115200`.

### Arduino CLI

```powershell
arduino-cli compile --fqbn arduino:esp32:nano_nora pwm.ino
arduino-cli upload -p COM_PORT --fqbn arduino:esp32:nano_nora pwm.ino
```

Replace `COM_PORT` with the board's serial port, such as `COM3`.

---

## Monitoring and Tuning

Open the Serial Monitor to observe the input temperature and output PWM value:

```text
Temp: 78.20 C   PWM: 0
Temp: 84.50 C   PWM: 174
Temp: 91.10 C   PWM: 255
```

If the temperature is incorrect, first verify the sensor wiring and calibration formula. If the fan starts too early or too late, adjust `tempForFanStartup` and `tempForFanOnFull`.

