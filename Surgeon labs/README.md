# ESP32 Pulsatile Flow Pump Controller

An embedded systems project developed as part of the SurgeonsLab candidate assessment.

This project uses an ESP32 to simulate a heartbeat-like pulsatile pump. A potentiometer is used as a simulated pressure sensor, and an LED represents the pump output.

The firmware reads pressure values, controls the pump using PWM and stops the pump if the pressure exceeds the configured safety limit.

The prototype was developed and tested using the Wokwi simulator.

## Features

- Pulsatile pump control using PWM.
- Adjustable heart rate from 40 to 180 BPM.
- Analog pressure measurement using ESP32 ADC.
- Pressure conversion from voltage to mmHg.
- Moving average filter to smooth pressure readings.
- Systolic and diastolic pressure tracking.
- Overpressure detection and fault handling.
- Watchdog timer configuration.
- UART command interface.
- Push-button start/stop with software debouncing.
- CSV data transmission at 10 Hz.
- Pressure visualization using Wokwi Serial Plotter.

## Components Used

- ESP32 development board
- Potentiometer (simulated pressure sensor)
- LED (simulated pump)
- LED (fault indicator)
- Push button
- 220Ω resistors
- Wokwi simulator

## Pin Configuration

- GPIO 25 – Pump LED
- GPIO 26 – Fault LED
- GPIO 34 – Potentiometer signal
- GPIO 18 – Push button
- 3V3 – Potentiometer VCC
- GND – Common ground

Both LEDs are connected through 220Ω resistors.

## Pressure Measurement

The potentiometer provides an analog voltage between 0V and 3.3V.

The firmware converts the analog reading into pressure using the assumed linear relationship:

**0–3.3V = 0–300 mmHg**

A moving average filter is used to reduce fluctuations in the pressure readings.

Pressure sampling is scheduled using a hardware timer at 100 Hz.

## Pump Control

The pump output is generated using PWM.

The heartbeat rate can be adjusted through the serial interface. The pump follows a pulsatile pattern based on the selected BPM.

The system has three operating states:

- IDLE – The pump is stopped.
- RUNNING – The pump operates according to the selected BPM.
- FAULT – The pump is stopped when an overpressure condition is detected.

The fault must be cleared before the pump can be restarted.

## Serial Commands

The following commands can be entered through the Wokwi Serial Monitor at 115200 baud.

- `START` – Start the pump.
- `STOP` – Stop the pump.
- `STATUS` – Display the current system status.
- `SET BPM 120` – Change the heart rate.
- `SET PMAX 250` – Set the pressure limit.
- `CLEAR FAULT` – Clear an active fault.
- `PLOT ON` – Enable pressure plotting output.
- `PLOT OFF` – Restore CSV output.

BPM values are accepted between 40 and 180.

## Data Output

The firmware transmits data at 10 Hz in CSV format.

Example:

```text
time_ms,pressure_mmHg,BPM,state
1000,45.2,60,RUNNING
1100,46.1,60,RUNNING
1200,47.5,60,RUNNING
```

The Wokwi Serial Plotter can also be used to visualize pressure changes.

## the Project 

1. Open the project in Wokwi.
2. Start the ESP32 simulation.
3. Open the Serial Monitor.
4. Enter `START` to run the pump.
5. Adjust the potentiometer to change the simulated pressure.
6. Use `SET BPM 120` to change the heart rate.
7. Increase the pressure above the configured limit to test fault detection.
8. Use `CLEAR FAULT` after the pressure returns below the limit.

## Testing

The following functions were tested in the Wokwi simulation:

- Pump start and stop.
- BPM adjustment.
- Pressure measurement and filtering.
- Serial data transmission.
- Overpressure fault detection.
- Fault clearing.
- Pressure visualization.

## Limitations

This project uses simulated components rather than a physical pump and pressure sensor. Watchdog recovery and timing performance should be independently verified before being considered validated.