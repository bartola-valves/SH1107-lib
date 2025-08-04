# SH1107 Display Library for Raspberry Pi Pico

A comprehensive C++ library for controlling SH1107 OLED displays with the Raspberry Pi Pico using I2C communication.

An example of the Aliexpress module here: 

https://www.aliexpress.com/item/4000049991220.html?spm=a2g0o.order_list.order_list_main.22.79db1802WQlp6D


## Features

- **Easy to use C++ class interface**
- **Multiple drawing functions**: pixels, lines, rectangles, circles, text
- **Efficient buffered drawing** for smooth animations
- **Font rendering** with built-in 5x8 character set
- **Display control**: contrast, inversion, on/off
- **Flexible I2C configuration**
- **Automatic device detection**

## Hardware Requirements

- Raspberry Pi Pico or compatible board
- SH1107 OLED display (128x128 pixels)
- I2C connections:
  - SDA (default: GPIO 8)
  - SCL (default: GPIO 9)
  - VCC (3.3V)
  - GND

## Quick Start

### 1. Include the library in your project

```cpp
#include "SH1107.h"
```

### 2. Create a display object

```cpp
// Use default pins (SDA=8, SCL=9, 400kHz)
SH1107 display;

// Or specify custom pins and frequency
SH1107 display(i2c0, 4, 5, 100000); // SDA=4, SCL=5, 100kHz
```

### 3. Initialize the display

```cpp
// Try primary address (0x3C)
if (!display.begin()) {
    // Try secondary address (0x3D)
    if (!display.begin(SH1107_I2C_ADDR_SECONDARY)) {
        printf("Display initialization failed!\n");
        return 1;
    }
}
```

### 4. Draw something

```cpp
display.clear();
display.drawString(10, 20, "Hello World!");
display.drawRect(5, 5, 50, 30, false); // Outline rectangle
display.drawCircle(64, 64, 20, true);   // Filled circle
```

## API Reference

### Initialization

- `SH1107(i2c_inst_t* i2c_port, uint8_t sda_pin, uint8_t scl_pin, uint32_t freq)`
- `bool begin(uint8_t address = SH1107_I2C_ADDR_PRIMARY)`
- `void end()`

### Display Control

- `bool displayOn()` / `bool displayOff()`
- `bool setContrast(uint8_t contrast)` (0-255)
- `bool normalDisplay()` / `bool invertDisplay()`
- `bool clear()`

### Drawing Functions

#### Basic Drawing
- `bool drawPixel(int x, int y, bool on = true)`
- `bool drawLine(int x0, int y0, int x1, int y1, bool on = true)`
- `bool drawRect(int x, int y, int width, int height, bool filled = false, bool on = true)`
- `bool drawCircle(int x, int y, int radius, bool filled = false, bool on = true)`

#### Text Rendering
- `bool drawChar(int x, int y, char c)`
- `bool drawString(int x, int y, const char* str)`

#### Buffered Drawing (for animations)
- `void clearBuffer()`
- `bool setPixelInBuffer(int x, int y, bool on = true)`
- `bool displayBuffer()`

### Utility Functions

- `void i2cScan()` - Scan for I2C devices
- `bool isConnected()` - Check if display is connected
- `uint8_t getAddress()` - Get current I2C address

### Constants

- `DISPLAY_WIDTH = 128`
- `DISPLAY_HEIGHT = 128`
- `DISPLAY_PAGES = 16`
- `SH1107_I2C_ADDR_PRIMARY = 0x3C`
- `SH1107_I2C_ADDR_SECONDARY = 0x3D`

## Examples

### Basic Text Display

```cpp
#include "SH1107.h"

int main() {
    stdio_init_all();
    
    SH1107 display;
    if (!display.begin()) {
        printf("Display not found!\n");
        return 1;
    }
    
    display.clear();
    display.drawString(20, 40, "HELLO");
    display.drawString(25, 60, "PICO!");
    
    while (true) {
        sleep_ms(1000);
    }
}
```

### Animation with Buffer

```cpp
SH1107 display;
display.begin();

for (int frame = 0; frame < 100; frame++) {
    display.clearBuffer();
    
    // Draw moving circle
    int x = 20 + frame;
    int y = 64 + 20 * sin(frame * 0.1);
    display.setPixelInBuffer(x, y, true);
    
    display.displayBuffer();
    sleep_ms(50);
}
```

### Graphics Demo

```cpp
display.clear();

// Draw shapes
display.drawRect(10, 10, 30, 20, false);   // Rectangle outline
display.drawRect(50, 10, 30, 20, true);    // Filled rectangle
display.drawCircle(25, 70, 15, false);     // Circle outline
display.drawCircle(70, 70, 15, true);      // Filled circle
display.drawLine(0, 0, 127, 127);          // Diagonal line
```

## Building

The library is designed to work with the Raspberry Pi Pico SDK and CMake:

```cmake
# In your CMakeLists.txt
add_library(SH1107_lib SH1107.cpp)
target_link_libraries(SH1107_lib pico_stdlib hardware_i2c)
target_include_directories(SH1107_lib PUBLIC .)

# Link your executable with the library
target_link_libraries(your_project SH1107_lib)
```

## Files

- `SH1107.h` - Library header file
- `SH1107.cpp` - Library implementation
- `example.cpp` - Comprehensive usage example
- `SH1107-lib.cpp` - Original test code (now uses the library)

## Display Specifications

- **Resolution**: 128x128 pixels
- **Colors**: Monochrome (1-bit per pixel)
- **Interface**: I2C (400kHz max recommended)
- **Memory**: 16 pages × 128 columns
- **Addressing**: Page addressing mode

## Troubleshooting

### Display not found
1. Check wiring connections
2. Use `display.i2cScan()` to find the device address
3. Try both primary (0x3C) and secondary (0x3D) addresses
4. Verify power supply (3.3V)

### Display shows garbled content
1. Check I2C frequency (try lower speed like 100kHz)
2. Verify pull-up resistors on SDA/SCL lines
3. Check for proper grounding

### Poor performance
1. Use buffered drawing (`setPixelInBuffer()` + `displayBuffer()`) for animations
2. Reduce I2C frequency if experiencing communication errors
3. Minimize individual pixel operations

## License

This library is provided as-is for educational and commercial use. Feel free to modify and distribute according to your needs.
