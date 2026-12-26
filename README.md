# Intelligent Proximity Monitoring System

An Arduino-based embedded system that measures the distance to an obstacle using an HC-SR04 ultrasonic sensor, filters measurements in real time, and provides three levels of visual proximity indication. The system also detects missing echo signals and reports measurements and operating states over serial communication.

**Version:** 1.0 · **Platform:** Arduino UNO R3 · **Author:** Lea Staitieh, Mechatronics Engineering student, Lebanese American University (LAU)

![Physical proximity monitoring prototype](images/Proximity_System_Front.png)

## Features

- Ultrasonic distance measurement using pulse-width timing.
- Five-sample moving average implemented with a circular buffer.
- Distance-dependent LED indications with an immediate raw-distance danger override.
- Missing-echo fault indication using a blinking red LED.
- Nominal 100 ms sampling interval and serial monitoring at 9600 baud.
- Physical prototype, Tinkercad simulation, KiCad schematic, and experimental measurement analysis.

## Hardware

| Component | Quantity |
| --- | ---: |
| Arduino UNO R3 (compatible board) | 1 |
| HC-SR04 ultrasonic sensor | 1 |
| Red, yellow and green LEDs | 1 each |
| 220 Ω resistors | 3 |
| Breadboard | 1 |
| Jumper wires | As needed |
| USB cable | 1 |

### Pin assignments

| Arduino connection | Component |
| --- | --- |
| 5V | HC-SR04 VCC |
| GND | HC-SR04 GND and LED cathodes |
| D4 | HC-SR04 TRIG |
| D5 | HC-SR04 ECHO |
| D2 | Red LED, through 220 Ω resistor |
| D6 | Yellow LED, through 220 Ω resistor |
| D7 | Green LED, through 220 Ω resistor |

Each LED has its own current-limiting resistor. All components share a common ground. The Arduino and sensor are powered through the Arduino's USB connection.

![Tinkercad breadboard wiring](hardware/breadboard_wiring.png)

**Design files:** [KiCad schematic PDF](hardware/ProximityMonitor.pdf) · [Editable schematic](hardware/ProximityMonitor.kicad_sch) · [Top view of prototype](images/Proximity_System_Top.png)

The KiCad schematic passed the enabled electrical rule checks with zero errors and zero warnings (four tests configured as ignored). The project includes its custom HC-SR04 symbol library with a project-relative path.

## Firmware architecture

The Arduino sends a 10 µs trigger pulse and measures the duration of the returning echo using `pulseIn()`. Distance is calculated as:

```text
Distance (cm) = Echo duration (µs) × 0.0343 / 2
```

Valid readings are stored in a five-sample circular buffer. The moving average smooths measurement fluctuations, while the raw reading can independently trigger the DANGER state to prevent the filter from delaying that alert.

```mermaid
flowchart TD
    A[Sample ultrasonic sensor] --> B{Echo received?}
    B -- No --> C[FAULT]
    B -- Yes --> D[Calculate distance and moving average]
    D --> E{Raw or average distance ≤ 20 cm?}
    E -- Yes --> F[DANGER]
    E -- No --> G{Average distance ≤ 50 cm?}
    G -- Yes --> H[CAUTION]
    G -- No --> I[CLEAR]
    C --> J[Update LEDs and report over serial]
    F --> J
    H --> J
    I --> J
    J --> A
```

### Operating states

| State | Condition (in priority order) | LED |
| --- | --- | --- |
| FAULT | No complete echo within the configured timeout | Blinking red |
| DANGER | Valid raw distance or moving average ≤ 20 cm | Red |
| CAUTION | No danger condition and average distance > 20 cm and ≤ 50 cm | Yellow |
| CLEAR | No danger condition and average distance > 50 cm | Green |

## Experimental validation

The physical prototype was evaluated at five nominal reference distances (15, 30, 50, 75 and 100 cm), with 30 recorded measurements per distance in the final analysis dataset.

| Reference distance (cm) | Filtered mean absolute error (cm) | Reduction in standard deviation |
| ---: | ---: | ---: |
| 15 | 0.041 | 62.3% |
| 30 | 0.065 | 66.7% |
| 50 | 0.189 | 24.6% |
| 75 | 0.186 | 54.2% |
| 100 | 0.539 | 51.6% |

The moving average reduced measurement variability at all five tested distances relative to the raw readings in this dataset. Near the 50 cm boundary, both CLEAR and CAUTION occurred, illustrating the effect of measurement fluctuations near a threshold.

These results characterize a small bench experiment with nominal reference distances and a manually positioned target, not a calibrated metrology study. Consecutive moving-average outputs may share input samples, and uninterrupted sampling across the logged batches was not established.

[Full measurement data, calculations and charts](experiments/Proximity_Monitoring_Accuracy_Analysis.xlsx)

## Demonstration and reproduction


https://github.com/user-attachments/assets/bdcf3049-c589-48fd-ad7b-61278f93d2d7


[Watch the physical prototype and simultaneous Serial Monitor demonstration](demo/Proximity_System_Demonstration.MP4).

1. Assemble the circuit using the pin assignments and wiring diagram above.
2. Open [ProximityMonitor.ino](firmware/ProximityMonitor/ProximityMonitor.ino) in the Arduino IDE.
3. Select the Arduino UNO board and the appropriate serial port, then upload the sketch.
4. Open the Serial Monitor at **9600 baud**.
5. Move a target toward and away from the sensor and observe the LED states and raw and filtered distances.

## Limitations and future improvements

- `pulseIn()` can block execution for up to the configured 30 ms timeout; a future version could use non-blocking echo timing.
- Without hysteresis, states may alternate close to a distance threshold.
- After a missing echo, the moving average retains previous valid measurements.
- A fixed speed of sound is assumed; ambient temperature and target properties can affect measurement accuracy.
- Future work includes more controlled measurement trials and improved fault recovery and threshold stability.

This is an educational engineering prototype, not a certified safety system.

## Repository structure

```text
firmware/     Arduino source code
hardware/     KiCad project, custom symbol library and wiring diagram
experiments/  Measurement dataset and spreadsheet analysis
images/       Physical prototype photographs
demo/         Demonstration video
```
