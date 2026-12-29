# Arduino PID motor position control

Set a shaft angle from **0° to 360°** over USB serial. An Arduino Uno reads a quadrature encoder and adjusts a 12 V geared DC motor through an L298N H-bridge. Our four-person team measured **positioning error within ±5°** on the prototype.

<img src="docs/prototype.jpg" width="365" alt="Prototype showing the motor shaft pointer, circular protractor and control electronics">

## Control loop

The Uno counts rising and falling edges on both encoder channels. The order of transitions determines direction. The sketch converts the count relative to the last zero into degrees, then uses a PID controller configured for a **10 ms** sample interval. The sign of its output selects direction and the magnitude sets PWM duty.

| Setting | Sketch value |
| --- | --- |
| Proportional, integral and derivative gains | 60.2, 2.8, 0.65 |
| Output limits | −200 to +200 |
| Encoder scale | 488 pulses × 4 = 1,952 counts per revolution |

**Calibration.** The project report lists 485 pulses per revolution. The [firmware](MotorPositionControl/MotorPositionControl.ino) retains 488. Check the decoded count over one full output-shaft turn and set PPR to that count divided by four before comparing angles.

## Wiring

| Arduino Uno | Connection |
| --- | --- |
| D2, D3 | Encoder A and B, respectively |
| D5, D6 | L298N IN1 and IN2 |
| D9 | L298N ENA for PWM, with the enable jumper removed |
| GND | Common ground with encoder, driver and motor supply |

Connect the GA25-370 motor to OUT1 and OUT2. The prototype used a 12 V, 2 A supply for the driver. Use the encoder's rated logic supply. Keep 12 V off the Uno's I/O pins.

## Run the prototype

1. Install **PID by Brett Beauregard** in Arduino IDE. The sketch compiled for Arduino Uno with PID 1.2.0.
2. Open MotorPositionControl/MotorPositionControl.ino, select Arduino Uno and upload with motor power disconnected.
3. Secure the motor, allow the pointer to rotate freely and open Serial Monitor at **115200 baud** with newline enabled.
4. With the shaft at rest, send **R** to set the present angle and target to zero. Enable motor power and try a small target such as **10**. Disconnect motor power if the shaft moves away from the target and check feedback polarity.
5. Send **90**, **180** or **S270** one command at a time. Compare the settled pointer reading with each target on the protractor.

Targets are absolute offsets from the current zero. Moving from 360° to 0° commands a full return turn. Serial output confirms commands and does not stream angle samples.

## Tuning and results

We adjusted the gains manually after observing increased overshoot at a proportional gain of 80. The reported step response had a 34.3 ms rise time, 246 ms settling time and 21.25% overshoot. These figures describe the tuning plot. The ±5° result above describes the physical prototype. The original time series is unavailable for independent reproduction.

## Credits

CSE 371, Control Engineering, Ain Shams University. Team members were Omar Hassan Elsayed, Ahmed Mohamed Alia, Mariam Ramy and Mariam Gamgoum. The sketch credits the Arduino forum for the quadrature transition logic and uses the [Arduino PID Library](https://github.com/br3ttb/Arduino-PID-Library).
