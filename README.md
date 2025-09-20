# Smart AC Remote - ESP32C3 IR Learning Remote

A smart IR remote control built with ESP32C3 that can learn and replay IR signals from air conditioning units and other IR-controlled devices.

## Features

- **IR Signal Learning**: Capture IR signals from any IR remote control
- **Binary Display**: Show captured IR signal in binary format on LCD
- **Signal Replay**: Transmit stored IR signals to control devices
- **Visual Feedback**: LCD display shows current status and transmission confirmation

## Hardware Requirements

### Required Components

- **ESP32C3 Development Board** (e.g., ESP32C3-DevKitM-1)
- **I2C LCD Display** (16x2 or 20x4, 5V compatible)
- **IR Receiver Module** (TSOP38338 or similar, 38kHz)
- **IR Transmitter LED** (IR LED with appropriate wavelength)
- **2x Push Buttons** (tactile switches)
- **Resistors** (for current limiting)
- **Breadboard** and jumper wires
- **Power Supply** (5V for LCD, 3.3V for ESP32)

### Recommended Additional Components

- **Level Shifter** (if LCD requires 5V I2C)
- **Transistor** (for driving IR LED with higher current)
- **Power Supply Module** (3.3V and 5V outputs)
- **Enclosure** (3D printed or project box)
- **Battery Pack** (for portable operation)

## Wiring Instructions

### ESP32C3 Pinout Reference
```
ESP32C3 Pin Layout:
- GPIO0: Boot button (avoid using)
- GPIO2: LED (avoid using)
- GPIO4: IR Receiver
- GPIO5: IR Transmitter
- GPIO6: Receive Button
- GPIO7: Transmit Button
- GPIO8: I2C SDA
- GPIO9: I2C SCL
- 3.3V: Power output
- GND: Ground
```

### Complete Wiring Diagram

#### 1. ESP32C3 to IR Receiver
```
ESP32C3 GPIO4 ───────┐
                      │
                 [TSOP38338]
IR Signal Input ───────┤
                      │
                      │
                 VCC ──┴── 3.3V (ESP32)
                 GND ───── GND (ESP32)
```

#### 2. ESP32C3 to IR Transmitter
```
ESP32C3 GPIO5 ───────┐
                      │
                      │
                 [IR LED] ───┐
                      │      │
                 100Ω  │      │
                 Resistor     │
                      │      │
                 GND ──┴──────┴── GND (ESP32)
```

#### 3. ESP32C3 to Push Buttons
```
ESP32C3 GPIO6 ───────┬───────── Button 1 (Receive)
                      │
                 10kΩ │
                Pull-up
                 Resistor
                      │
                 GND ──┴───────── Common Ground

ESP32C3 GPIO7 ───────┬───────── Button 2 (Transmit)
                      │
                 10kΩ │
                Pull-up
                 Resistor
                      │
                 GND ──┴───────── Common Ground
```

#### 4. ESP32C3 to I2C LCD Display
```
ESP32C3 GPIO8 (SDA) ───────┬─── SDA (LCD)
                             │
                        [I2C LCD]
ESP32C3 GPIO9 (SCL) ───────┼─── SCL (LCD)
                             │
ESP32C3 3.3V ───────────────┼─── VCC (LCD)
                             │
ESP32C3 GND ────────────────┴─── GND (LCD)
```

### Important Notes

1. **Power Supply**: Ensure stable power supply. Use separate 5V supply for LCD if needed.
2. **I2C Pull-ups**: Most ESP32C3 boards have internal pull-up resistors, but external 4.7kΩ pull-ups on SDA/SCL may be needed.
3. **IR LED Current**: For better range, consider using a transistor to drive the IR LED with higher current.
4. **Level Shifting**: If your LCD requires 5V I2C, use a level shifter between ESP32 (3.3V) and LCD (5V).

## Software Setup

### Prerequisites

1. **ESP-IDF**: Install ESP-IDF v5.0 or later
   ```bash
   # Download and install ESP-IDF from https://github.com/espressif/esp-idf
   ```

2. **Toolchain**: Install Xtensa toolchain for ESP32C3

### Building and Flashing

1. **Setup Environment**:
   ```bash
   cd C:\Users\maxym\esp\v5.4.2\esp-idf
   export.ps1  # On Windows PowerShell
   ```

2. **Configure Project**:
   ```bash
   cd C:\Users\maxym\smart-ac-remote\smart_ac_remote
   idf.py menuconfig  # Optional: configure project settings
   ```

3. **Build Project**:
   ```bash
   idf.py build
   ```

4. **Flash to ESP32C3**:
   ```bash
   idf.py flash
   ```

5. **Monitor Output**:
   ```bash
   idf.py monitor
   ```

## Usage

1. **Learning Mode**: Press the "Receive" button to start capturing IR signals
2. **Signal Display**: The LCD will show the binary representation of the captured signal
3. **Transmit Mode**: Press the "Transmit" button to send the stored IR signal
4. **Success Confirmation**: LCD displays "Transmission Successful!" after successful transmission

## Troubleshooting

### Common Issues

1. **LCD Not Displaying**:
   - Check I2C connections and pull-up resistors
   - Verify LCD address (0x27 is common, but may vary)
   - Ensure proper power supply (5V for most LCDs)

2. **IR Signal Not Captured**:
   - Verify IR receiver is connected to correct GPIO
   - Check IR receiver orientation and distance from remote
   - Ensure IR receiver is 38kHz compatible

3. **IR Transmission Not Working**:
   - Verify IR LED connections
   - Check if IR LED needs higher current (consider transistor driver)
   - Ensure proper carrier frequency (38kHz)

4. **Button Debouncing Issues**:
   - The code includes software debouncing
   - Consider adding hardware debouncing capacitors if needed

### Debug Information

- Enable ESP_LOGI in menuconfig for detailed logging
- Use `idf.py monitor` to view debug output
- Check GPIO pin assignments in `main.c`

## Advanced Features (Future Enhancements)

1. **Multiple Signal Storage**: Store multiple IR signals with different button combinations
2. **Signal Analysis**: Decode common IR protocols (NEC, Sony, RC5, etc.)
3. **Web Interface**: Add WiFi connectivity for remote control via web interface
4. **Battery Monitoring**: Add battery level monitoring for portable operation
5. **IR Range Extension**: Add multiple IR LEDs for better coverage

## Hardware Suggestions

### Enhanced IR Transmitter
- **Transistor Driver**: Use 2N2222 or similar transistor for higher IR LED current
- **Multiple IR LEDs**: Add 2-4 IR LEDs in parallel for better coverage
- **IR LED Specifications**: Use high-power IR LEDs (940nm wavelength, 100mA+ current)

### Power Management
- **Battery Operation**: Add LiPo battery with charging circuit
- **Power Monitoring**: Add voltage monitoring for battery status
- **Low Power Mode**: Implement deep sleep when not in use

### User Interface Improvements
- **Additional Buttons**: Add buttons for multiple stored signals
- **Status LEDs**: Add RGB LED for visual status indication
- **Buzzer**: Add audio feedback for button presses and transmission

### Connectivity Options
- **WiFi Module**: Add ESP32 with WiFi for remote control
- **Bluetooth**: Add Bluetooth module for smartphone integration
- **USB Interface**: Add USB connectivity for PC control

## License

This project is open source. Feel free to modify and distribute.

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for improvements.
