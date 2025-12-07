# Health Monitor System

A comprehensive wearable health monitoring device built on the Raspberry Pi Pico microcontroller. This project integrates multiple sensors to track heart rate, body temperature, and step count with real-time display and alert functionality.

## Overview

This embedded system provides a portable health monitoring solution that continuously tracks:
- **Heart Rate**: Using MAX30102 pulse oximeter sensor with PPG (Photoplethysmography) signal processing
- **Body Temperature**: Using MAX30205 high-precision digital temperature sensor
- **Step Count**: Using ADXL345 3-axis accelerometer with motion detection algorithms

All sensor data is displayed on a 240x320 TFT LCD screen with an intuitive user interface controlled by a button to cycle through different health metrics.

## Hardware Components

- **Microcontroller**: Raspberry Pi Pico (RP2040)
- **Heart Rate Sensor**: MAX30102 (I2C, Address: 0x57)
- **Temperature Sensor**: MAX30205 (I2C, Address: 0x48)
- **Accelerometer**: ADXL345 (I2C, Address: 0x53)
- **Display**: ILI9341 TFT LCD (240x320, SPI)
- **Character Display**: 16x2 LCD (SPI, optional)
- **User Interface**: Push button (GPIO 26) and RGB LED for alerts

## Features

### Real-Time Monitoring
- Continuous heart rate measurement using advanced pulse detection algorithms
- Body temperature monitoring with high accuracy (±0.1°C)
- Step counting with acceleration-based motion detection
- Automatic data refresh every 200ms for smooth display updates

### User Interface
- Three-screen navigation system:
  1. **Heart Rate Screen**: Displays current BPM in real-time
  2. **Temperature Screen**: Shows body temperature in Celsius
  3. **Steps Screen**: Displays accumulated step count
- Button press to cycle through screens
- Large, readable 2x scaled fonts on TFT display

### Health Alerts
- Visual RGB LED alerts for abnormal readings:
  - **Blue flashing**: High temperature (>38°C)
  - **Red flashing**: Elevated heart rate (120-200 BPM)
  - **Red/Yellow alternating**: Critical condition (both alerts active)
- Automatic detection when finger is removed from heart rate sensor

## Technical Implementation

### Sensor Integration

#### MAX30102 Heart Rate Sensor
- Implements Pulse Beat Algorithm (PBA) for heart rate detection
- FIR low-pass filter for signal conditioning
- DC component estimation and removal
- Zero-crossing detection for beat identification
- Timer-based interrupt sampling at ~66.7 Hz
- Running average calculation for stable BPM readings

#### MAX30205 Temperature Sensor
- Hardware timer interrupts for periodic sampling (4 Hz)
- Direct digital temperature conversion
- No calibration required

#### ADXL345 Accelerometer
- Magnitude-based step detection algorithm
- Acceleration threshold filtering (0.25g - 3.0g)
- Debounce mechanism to prevent false positives
- Continuous background monitoring

### Display System
- ILI9341 TFT controller via SPI
- Custom 5x7 font rendering with 2x scaling
- Color-coded screens for intuitive navigation
- Optimized SPI communication for smooth updates

### Software Architecture
- Modular design with separate source files for each sensor
- Interrupt-driven sampling for real-time performance
- Non-blocking main loop for responsive UI
- Hardware abstraction layer for GPIO, I2C, and SPI

## Pin Configuration

### I2C Bus 0
- **SDA**: GPIO 8, 16, 32 (shared bus for multiple sensors)
- **SCL**: GPIO 9, 17, 33 (shared bus for multiple sensors)

### SPI Bus 0
- **SCK**: GPIO 18 (TFT and character display)
- **MOSI**: GPIO 19 (TFT and character display)
- **CS**: GPIO 17 (TFT)

### Display Control
- **DC**: GPIO 20
- **Reset**: GPIO 21

### User Interface
- **Button**: GPIO 26 (active-low with pull-up)
- **RGB LED**: GPIO 37 (Red), GPIO 38 (Green), GPIO 39 (Blue)
- **Status LED**: GPIO 25

## Building the Project

### Prerequisites
- Raspberry Pi Pico SDK installed
- CMake (version 3.13 or higher)
- Arm GCC toolchain
- USB cable for programming

### Build Instructions

1. **Set up the Pico SDK environment**:
   ```bash
   export PICO_SDK_PATH=/path/to/pico-sdk
   ```

2. **Create build directory**:
   ```bash
   mkdir build
   cd build
   ```

3. **Configure and build**:
   ```bash
   cmake ..
   make
   ```

4. **Program the Pico**:
   - Hold the BOOTSEL button on the Pico
   - Connect USB cable
   - Release BOOTSEL button
   - Copy `health_monitor.uf2` to the mounted drive

## Usage

1. **Power on**: Connect the device via USB or battery
2. **Initialize**: Wait for system initialization (1-2 seconds)
3. **Heart Rate Measurement**: Place finger on MAX30102 sensor and wait for stable reading
4. **Navigate**: Press button to cycle through heart rate, temperature, and steps screens
5. **Monitor**: Observe RGB LED for health alerts

## Algorithm Details

### Step Detection
The step counting algorithm uses the magnitude of acceleration vectors:
- Calculates 2D magnitude: `sqrt(x² + y²)`
- Detects changes in acceleration between 0.25g and 3.0g
- Implements 200ms debounce to filter noise
- Accumulates valid step events

### Heart Rate Detection
The pulse detection algorithm processes PPG signals:
- Removes DC component using exponential moving average
- Applies 12-tap FIR low-pass filter
- Detects positive and negative zero crossings
- Validates pulse amplitude (20-1000 threshold)
- Calculates BPM from inter-beat intervals
- Maintains running average for stability

## File Structure

```
.
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
├── include/                # Header files
│   ├── ADXL345.h
│   ├── MAX30102.h
│   ├── MAX30205.h
│   ├── chardisp.h
│   ├── font5x7.h
│   └── tft_display.h
├── src/                    # Source files
│   ├── main.c
│   ├── ADXL345.c
│   ├── max30102.c
│   ├── MAX30205.c
│   ├── chardisp.c
│   └── tft_display.c
└── pico_sdk_import.cmake   # SDK import script
```

## Performance Characteristics

- **Heart Rate Sampling**: ~66.7 Hz (15ms intervals)
- **Temperature Sampling**: 4 Hz (250ms intervals)
- **Display Refresh**: 5 Hz (200ms intervals)
- **Step Detection**: Continuous (limited by I2C communication speed)
- **Alert Response**: Immediate (< 1ms interrupt latency)

## Limitations and Future Improvements

### Current Limitations
- Heart rate sensor requires finger placement (no continuous monitoring)
- Step detection is 2D only (Z-axis ignored)
- No data logging or historical tracking
- Temperature sensor assumes body contact

### Potential Enhancements
- Data logging to SD card
- Bluetooth connectivity for smartphone app
- Extended step detection using all three axes
- Battery level monitoring
- Low-power sleep modes
- Historical data graphs on display
- Configurable alert thresholds

## Troubleshooting

### No Heart Rate Reading
- Ensure finger is properly placed on sensor
- Check I2C connections (GPIO 32/33)
- Verify sensor power (3.3V)
- Wait 5-10 seconds for initial measurement

### Incorrect Temperature
- Ensure sensor is in contact with skin
- Allow 30 seconds for sensor stabilization
- Check I2C connections (GPIO 16/17)

### Step Count Not Incrementing
- Verify accelerometer is properly mounted
- Check I2C connections (GPIO 8/9)
- Ensure device is moving with walking motion
- Increase movement amplitude

### Display Not Working
- Verify SPI connections (GPIO 17-21)
- Check power supply (3.3V and 5V)
- Ensure reset sequence completed
- Verify SPI clock speed (8 MHz)

## License

This project is provided as-is for educational and portfolio purposes.

## Author

Developed as part of embedded systems coursework demonstrating proficiency in:
- Real-time embedded programming
- Sensor integration and signal processing
- Interrupt-driven systems
- Hardware abstraction layers
- Embedded user interfaces

