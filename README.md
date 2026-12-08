# The Knot

The Knot is a wearable design prototype that explores bodily awareness and tactile reassurance. An Arduino reads a heart-rate sensor and a pressure sensor, then provides two distinct haptic cues. A slow rhythm at the sternum invites attention to breathing, while a double pulse at the pocket gives a tactile cue that the phone is there.

This repository contains the Arduino firmware for the group prototype. Jiexin Sun developed the Arduino sensing and feedback system.

## How it works

| Output | Trigger | Pattern |
| --- | --- | --- |
| Sternum motor | A processed heart rate of at least 90 BPM for 5 seconds, based on a fixed 75 BPM baseline plus 15 BPM | **C6 Smooth Box Breathing.** A 4-second rise, 4-second steady hold, 4-second fade, and 4-second silent hold. The 16-second cycle repeats for up to 5 minutes at a maximum PWM value of 110. |
| Pocket motor | A pressure reading of 1022 or below, stable for at least 100 ms with the prototype's sensor circuit | **P2 Double Pulse.** 200 ms on, 200 ms off, 200 ms on, then 1,400 ms off. The 2-second cycle repeats at PWM 200 while the phone is detected and the system is running. |

The sternum and pocket cues run independently in automatic mode. The sternum cue triggers once per elevated heart-rate episode. When a session ends, the automatic trigger has a 60-second cooldown. The sketch accepts heart-rate readings from 45 to 180 BPM and clears the displayed value to zero when more than 5 seconds have elapsed since the last accepted reading.

## Hardware and pin assignments

Use an Arduino with a 10-bit analog input and PWM output on D5 and D3. The build below uses an Arduino Uno. The heart-rate input uses the DFRobot SEN0203 in digital mode. The pocket input uses an analog pressure-sensor circuit that reads lower when the phone is present.

| Component | Arduino pin | Connection |
| --- | --- | --- |
| DFRobot heart-rate sensor | D6 | Digital signal input |
| Pocket pressure sensor | A0 | Analog signal input |
| Sternum vibration motor | D5 | PWM to the motor driver input |
| Pocket vibration motor | D3 | PWM to the motor driver input |

Power the sensors according to their specifications. Use a driver rated for the motors and wire flyback protection where the driver requires it. Connect the sensor and driver signal grounds to the Arduino ground. The pins in the table are signal connections.

## Build and upload

1. Install the [Arduino IDE](https://www.arduino.cc/en/software/) and the board package for your board. The Uno uses **Arduino AVR Boards**.
2. Install [DFRobot_Heartrate](https://github.com/DFRobot/DFRobot_Heartrate). To install from its source ZIP, use **Sketch → Include Library → Add .ZIP Library** in the Arduino IDE.
3. Clone or download this repository. Open [The_Knot/The_Knot.ino](The_Knot/The_Knot.ino) directly from the included `The_Knot` folder.
4. Select your board and port, verify the sketch, then upload it. Open the Serial Monitor at **9600 baud**.

The release sketch builds for `arduino:avr:uno` with Arduino AVR Boards 1.8.8 and DFRobot_Heartrate 1.0.0. With those dependencies installed, the equivalent CLI build from the repository root is:

```sh
arduino-cli compile --fqbn arduino:avr:uno The_Knot
```

## Serial commands

| Key | Action |
| --- | --- |
| `c` | Test the sternum motor for two complete C6 cycles (32 seconds). |
| `p` | Test the pocket motor for five complete P2 cycles (10 seconds). |
| `t` | Start a sternum feedback session manually. |
| `s` | Print the current sensor and system status immediately. |
| `0` | Stop both motors and pause automatic feedback. |
| `r` | Exit a motor test or resume automatic feedback. |

The sketch also prints status once per second. Use the motor tests to check each output. Insert and remove the phone while watching the raw pressure and phone status. The threshold of 1022 and the lower-when-present polarity reflect the prototype's circuit and mounting, so check both states when reproducing the hardware. The fixed heart-rate values are prototype settings. This is an experimental design prototype for exploring haptic interaction, with no intended medical use.

## License and AI use

The firmware is released under the [MIT License](LICENSE). The [AI use statement](AI_USE.md) describes the role of generative AI in development and publication.
