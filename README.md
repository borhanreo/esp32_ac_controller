# ESP32 AC Controller

A smart air conditioning controller built with ESP32, enabling remote control and monitoring of AC units through WiFi connectivity.

## Features

- 📱 **Remote Control**: Control your AC unit from anywhere with WiFi connectivity
- 🌡️ **Temperature Monitoring**: Real-time temperature and humidity sensing
- 🔧 **Configurable Settings**: Customizable temperature thresholds and operation modes
- 📊 **Status Monitoring**: Monitor AC status, power consumption, and environmental data
- 🔗 **IoT Integration**: Compatible with home automation systems
- 📱 **Web Interface**: Browser-based control panel (if applicable)

## Hardware Requirements

- **ESP32 Development Board** (ESP32-DevKitC or similar)
- **IR Transmitter/Receiver** (for AC control)
- **DHT22/DHT11** Temperature and Humidity Sensor
- **Relay Module** (for power control if needed)
- **Power Supply** (5V/3.3V depending on components)

## Wiring Diagram

```
ESP32 Pin    Component
---------    ---------
GPIO4        IR Transmitter
GPIO5        IR Receiver
GPIO18       DHT22 Data Pin
GPIO19       Relay Control
3.3V         VCC (sensors)
GND          Ground
```

## Installation

### Prerequisites

- [PlatformIO](https://platformio.org/) installed in VS Code
- ESP32 board package
- Required libraries (automatically installed via PlatformIO)

### Setup

1. **Clone the repository**
   ```bash
   git clone <repository-url>
   cd esp32_ac_controller
   ```

2. **Configure WiFi and settings**
   - Copy `lib/config/config.h.example` to `lib/config/config.h`
   - Edit the configuration file with your settings:
   ```cpp
   
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";
   const char* mqtt_server = "YOUR_MQTT_BROKER";
   const int mqtt_port = 8883; // TLS port
   const char* mqtt_user = "username";
   const char* mqtt_pass = "password";
   ```

3. **Build and Upload**
   ```bash
   # Using PlatformIO CLI
   pio run --target upload
   
   # Or use VS Code PlatformIO extension
   # Ctrl+Shift+P → PlatformIO: Upload
   ```

4. **Monitor Serial Output**
   ```bash
   pio device monitor
   ```

## Configuration

Edit `lib/config/config.h` to customize:

- **WiFi Credentials**: Network SSID and password
- **AC Settings**: Brand, model, and IR codes
- **Temperature Thresholds**: Auto control limits
- **Pin Assignments**: GPIO pin mappings
- **Server Settings**: API endpoints and ports

## Usage

### Basic Operation

1. **Power On**: The device automatically connects to WiFi
2. **Web Interface**: Access via ESP32's IP address in browser
3. **Remote Control**: Send commands via HTTP API or web interface
4. **Monitoring**: View real-time temperature and AC status

### API Endpoints

```http
GET  /status           # Get current AC and sensor status
POST /ac/power         # Toggle AC power
POST /ac/temperature   # Set target temperature
POST /ac/mode          # Change AC mode (cool/heat/auto)
GET  /sensors          # Get temperature/humidity readings
```

### Example Commands

```bash
# Turn on AC
curl -X POST http://192.168.1.100/ac/power -d "state=on"

# Set temperature to 24°C
curl -X POST http://192.168.1.100/ac/temperature -d "temp=24"

# Get sensor readings
curl http://192.168.1.100/sensors
```

## Project Structure

```
esp32_ac_controller/
├── src/
│   └── main.cpp              # Main application code
├── lib/
│   ├── config/
│   │   └── config.h          # Configuration settings
│   └── [other libraries]     # Custom libraries
├── include/
│   └── README               # Include directory
├── test/
│   └── README               # Test files
├── platformio.ini           # PlatformIO configuration
├── .gitignore              # Git ignore rules
└── README.md               # This file
```

## Development

### Building

```bash
# Clean build
pio run --target clean

# Build only
pio run

# Build and upload
pio run --target upload

# Build with verbose output
pio run -v
```

### Debugging

- Use Serial Monitor for real-time debugging
- Enable debug mode in `config.h`
- Check network connectivity and IR signal strength

### Adding Features

1. Create new source files in `src/` or `lib/`
2. Update `platformio.ini` if new dependencies are needed
3. Document new features in this README

## Troubleshooting

### Common Issues

**WiFi Connection Failed**
- Check SSID and password in `config.h`
- Ensure 2.4GHz network (ESP32 doesn't support 5GHz)
- Verify signal strength

**AC Not Responding**
- Check IR transmitter wiring and positioning
- Verify AC brand/model codes in configuration
- Test with known working IR codes

**Sensor Readings Incorrect**
- Check DHT22 wiring and power supply
- Verify pin assignments in code
- Allow sensor warm-up time after power on

### Serial Debug Output

Enable verbose logging by setting `DEBUG_LEVEL` in `config.h`:
```cpp
#define DEBUG_LEVEL 2  // 0=None, 1=Basic, 2=Verbose
```

## Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add some amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- ESP32 Arduino Core community
- PlatformIO team
- Contributors and testers

## Support

- 📧 **Issues**: Report bugs via GitHub Issues
- 📖 **Documentation**: Check the wiki for detailed guides
- 💬 **Community**: Join our Discord/Forum for discussions

---

**⚠️ Safety Notice**: Always ensure proper electrical safety when working with AC units and mains power. This project is for educational purposes - use at your own risk.