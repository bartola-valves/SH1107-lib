#ifndef SH1107_H
#define SH1107_H

#include "pico/stdlib.h"
#include "hardware/i2c.h"

// Common I2C addresses for SH1107 displays (7-bit addresses)
#define SH1107_I2C_ADDR_PRIMARY 0x3C   // Most common
#define SH1107_I2C_ADDR_SECONDARY 0x3D // Alternative

class SH1107
{
public:
    // Constructor
    SH1107(i2c_inst_t *i2c_port = i2c0, uint8_t sda_pin = 8, uint8_t scl_pin = 9, uint32_t freq = 400000);

    // Destructor
    ~SH1107();

    // Initialization methods
    bool begin(uint8_t address = SH1107_I2C_ADDR_PRIMARY);
    void end();

    // Display control methods
    bool displayOn();
    bool displayOff();
    bool setContrast(uint8_t contrast);
    bool normalDisplay();
    bool invertDisplay();
    bool clear();

    // Drawing methods
    bool drawPixel(int x, int y, bool on = true);
    bool drawChar(int x, int y, char c);
    bool drawString(int x, int y, const char *str);
    bool drawLine(int x0, int y0, int x1, int y1, bool on = true);
    bool drawRect(int x, int y, int width, int height, bool filled = false, bool on = true);
    bool drawCircle(int x, int y, int radius, bool filled = false, bool on = true);

    // Buffer methods (for efficient drawing)
    void clearBuffer();
    bool setPixelInBuffer(int x, int y, bool on = true);
    bool displayBuffer();

    // Utility methods
    void i2cScan();
    bool isConnected();
    uint8_t getAddress() const { return _address; }

    // Constants
    static const int DISPLAY_WIDTH = 128;
    static const int DISPLAY_HEIGHT = 128;
    static const int DISPLAY_PAGES = 16;

private:
    // Hardware configuration
    i2c_inst_t *_i2c_port;
    uint8_t _sda_pin;
    uint8_t _scl_pin;
    uint32_t _frequency;
    uint8_t _address;
    bool _initialized;

    // Display buffer for efficient drawing
    uint8_t _buffer[DISPLAY_PAGES * DISPLAY_WIDTH];
    bool _buffer_dirty;

    // Private methods
    bool sendCommand(uint8_t cmd);
    bool sendData(const uint8_t *data, size_t length);
    bool initializeDisplay();
    bool setPageAddress(uint8_t page);
    bool setColumnAddress(uint8_t col);
    int charToIndex(char c);

    // Internal drawing helpers
    void setPixelInBufferInternal(int x, int y, bool on);
    bool isValidCoordinate(int x, int y);
};

#endif // SH1107_H
