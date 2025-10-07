# DHT22 Temperature & Humidity Monitor

A real-time temperature and humidity monitoring system built with ESP32 and DHT22 sensor, featuring FreeRTOS task management and visual LED feedback based on temperature thresholds.

## 📋 Features

- **Real-time Monitoring**: Reads temperature and humidity every 2 seconds
- **Data Processing**: Calculates rolling averages over the last 5 readings
- **Visual Feedback**: LED patterns change based on temperature ranges
- **Multi-tasking Architecture**: Uses FreeRTOS tasks and queues for efficient operation
- **System Statistics**: Monitors heap memory and queue status
- **Error Handling**: Checksum verification and timeout protection

## 🔧 Hardware Requirements

### Components

- **ESP32 Development Board**
- **DHT22 Temperature & Humidity Sensor** (AM2302)
- **Breadboard**
- **Male-to-Female Jumper Wires** (3 minimum)
- **USB Cable** (for programming and power)

### Pin Configuration

| Component | ESP32 Pin | Description |
|-----------|-----------|-------------|
| DHT22 Data | GPIO 4 | Sensor data line |
| Built-in LED | GPIO 2 | Status indicator |

## 🔌 Wiring Instructions

### DHT22 Sensor Connections

The DHT22 has 3 pins (from left to right when facing the sensor):

1. **+ (VCC)** - Power supply
2. **out (DATA)** - Data signal
3. **- (GND)** - Ground

### Connection Steps

1. **Place DHT22 on breadboard**
   - Plug the DHT22 module into the breadboard
   - Ensure each pin is in a different row

2. **Connect Wire 1 - Power** (use RED wire)
   - Male end → Breadboard row where DHT22's **+ pin** is plugged
   - Female end → ESP32's **3.3V** pin

3. **Connect Wire 2 - Data** (use YELLOW/ORANGE wire)
   - Male end → Breadboard row where DHT22's **out pin** is plugged
   - Female end → ESP32's **GPIO 4** pin

4. **Connect Wire 3 - Ground** (use BLACK/BROWN wire)
   - Male end → Breadboard row where DHT22's **- pin** is plugged
   - Female end → ESP32's **GND** pin

### ⚠️ Important Wiring Notes

- ✅ Connect wires directly from DHT22 breadboard rows to ESP32 pins
- ❌ DO NOT use the breadboard power rails (red/blue lines)
- ✅ Make sure each male pin goes into the same row as the corresponding DHT22 pin
- ✅ Use 3.3V (NOT 5V) for the DHT22 power

## 💾 Software Requirements

- **ESP-IDF** (Espressif IoT Development Framework) v4.4 or later
- **FreeRTOS** (included with ESP-IDF)
- C compiler toolchain

## 📁 Project Structure

```
project/
├── main/
│   └── main.c                 # Main application with task management
├── components/
│   ├── dht22/
│   │   ├── dht22.c           # DHT22 driver implementation
│   │   └── dht22.h           # DHT22 header file
│   └── led_controller/
│       ├── led_controller.c  # LED control implementation
│       └── led_controller.h  # LED header file
└── CMakeLists.txt
```

## 🚀 Building and Flashing

### 1. Set up ESP-IDF environment

```bash
. $HOME/esp/esp-idf/export.sh
```

### 2. Configure the project (optional)

```bash
idf.py menuconfig
```

### 3. Build the project

```bash
idf.py build
```

### 4. Flash to ESP32

```bash
idf.py -p /dev/ttyUSB0 flash
```

### 5. Monitor output

```bash
idf.py -p /dev/ttyUSB0 monitor
```

Or combine flash and monitor:

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

## 📊 System Architecture

### FreeRTOS Tasks

The system uses 4 concurrent tasks:

1. **Sensor Task** (Priority 5)
   - Reads DHT22 sensor every 2 seconds
   - Validates data and sends to queue
   - Tracks success/error counts

2. **Processor Task** (Priority 4)
   - Receives sensor readings from queue
   - Maintains circular buffer of last 5 readings
   - Calculates rolling averages
   - Forwards processed data to display queue

3. **Display Task** (Priority 3)
   - Receives processed data
   - Determines LED pattern based on temperature
   - Updates LED controller

4. **Stats Task** (Priority 1)
   - Reports system statistics every 30 seconds
   - Monitors heap memory usage
   - Tracks queue depths

### Data Flow

```
DHT22 Sensor → Sensor Task → sensorQueue → Processor Task → displayQueue → Display Task → LED
```

## 🌡️ Temperature Thresholds & LED Patterns

| Temperature Range | LED Pattern | Description |
|-------------------|-------------|-------------|
| < 20°C | Slow Blink | Cold |
| 20-25°C | Solid ON | Comfortable |
| 25-30°C | Fast Blink | Warm |
| > 30°C | SOS Pattern | Hot |

## 📈 Expected Output

```
I (2282) MAIN: Sensor [2]: 31.3°C, 67.7%
I (2282) MAIN: Processor: Avg Temp=31.3°C, Avg Humid=67.7% (samples: 2)
I (4282) DHT22: Read: 31.3°C, 67.6%
I (4282) MAIN: Sensor [3]: 31.3°C, 67.6%
I (4282) MAIN: Processor: Avg Temp=31.3°C, Avg Humid=67.7% (samples: 3)
```

### What the Output Means

- **Sensor readings**: Raw temperature and humidity from DHT22
- **Processor averages**: Rolling average over last 5 samples
- **Sample count**: Total number of successful readings
- **Pattern changes**: LED pattern updates when temperature crosses thresholds

## 🛠️ Customization

### Change GPIO Pins

In `main.c`:

```c
// DHT22 data pin
dht22_config_t dht_cfg = {
    .gpio_num = GPIO_NUM_4  // Change to your GPIO
};

// LED pin
led_config_t led_cfg = {
    .gpio_num = GPIO_NUM_2  // Change to your GPIO
};
```

### Adjust Temperature Thresholds

In `display_task()` function:

```c
if(data.avg_temperature < 20.0) {      // Cold threshold
    new_pattern = LED_PATTERN_BLINK_SLOW;
} else if(data.avg_temperature < 25.0) { // Comfortable threshold
    new_pattern = LED_PATTERN_ON;
} else if(data.avg_temperature < 30.0) { // Warm threshold
    new_pattern = LED_PATTERN_BLINK_FAST;
} else {                                 // Hot threshold
    new_pattern = LED_PATTERN_SOS;
}
```

### Change Sampling Rate

In `sensor_task()`:

```c
// Change from 2000ms to desired interval
vTaskDelay(pdMS_TO_TICKS(2000));  // Minimum 2 seconds for DHT22
```

### Adjust Averaging Window

In `processor_task()`:

```c
// Change buffer size (currently 5 samples)
float temp_buffer[5] = {0};
float humid_buffer[5] = {0};
```

## 🐛 Troubleshooting

### Sensor Not Reading

**Problem**: `Read failed` errors or timeouts

**Solutions**:

- ✅ Verify wiring connections (especially GPIO 4 for data)
- ✅ Check power supply (use 3.3V, not 5V)
- ✅ Ensure DHT22 has 2 seconds between reads
- ✅ Try a different GPIO pin and update code accordingly
- ✅ Check if DHT22 is genuine (fake sensors have timing issues)

### Checksum Errors

**Problem**: `Checksum failed` messages

**Solutions**:

- Check wire connections for loose contacts
- Use shorter jumper wires to reduce interference
- Add a 10kΩ pull-up resistor between data pin and 3.3V (usually not needed)
- Ensure breadboard connections are secure

### LED Not Changing

**Problem**: LED pattern doesn't change with temperature

**Solutions**:

- Verify LED is connected to GPIO 2
- Check if temperature readings are varying
- Adjust temperature thresholds in code
- Ensure display task is running (check logs)

### Queue Full Warnings

**Problem**: `Sensor queue full!` messages

**Solutions**:

- Increase queue size in `app_main()`:

```c
sensorQueue = xQueueCreate(20, sizeof(sensor_reading_t));  // Increase from 10
```

- Check if processor task is running properly
- Verify system is not overloaded

## 📊 Performance Metrics

- **Sensor Read Time**: ~5-10ms per reading
- **Task Stack Sizes**:
  - Sensor: 3072 bytes
  - Processor: 3072 bytes
  - Display: 3072 bytes
  - Stats: 2048 bytes
- **Minimum Heap Required**: ~50KB
- **Sampling Rate**: Every 2 seconds (DHT22 limitation)

## 🔍 DHT22 Specifications

- **Temperature Range**: -40°C to 80°C (±0.5°C accuracy)
- **Humidity Range**: 0-100% RH (±2-5% accuracy)
- **Sampling Period**: Minimum 2 seconds
- **Power Supply**: 3.3V - 5V DC
- **Current**: 1-1.5mA during measurement

## 📝 License

This project is open source and available for educational and commercial use.

## 👥 Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for bugs and feature requests.

## 🙏 Acknowledgments

- Espressif Systems for ESP-IDF framework
- DHT22/AM2302 sensor documentation and community examples
- FreeRTOS real-time operating system

## 📧 Support

If you encounter issues:

1. Check the troubleshooting section above
2. Review ESP-IDF documentation
3. Verify hardware connections match this guide
4. Check serial monitor output for specific error messages

---

**Made with ❤️ for IoT and embedded systems learning**
