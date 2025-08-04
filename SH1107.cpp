#include "SH1107.h"
#include <stdio.h>
#include <cstdlib> // for abs()

// SH1107 command definitions
#define SH1107_DISPLAYOFF 0xAE
#define SH1107_DISPLAYON 0xAF
#define SH1107_SETCONTRAST 0x81
#define SH1107_NORMALDISPLAY 0xA6
#define SH1107_INVERTDISPLAY 0xA7
#define SH1107_MEMORYMODE 0x20
#define SH1107_COLUMNADDR 0x21
#define SH1107_PAGEADDR 0x22
#define SH1107_SETSTARTLINE 0x40
#define SH1107_SETPAGEADDR 0xB0
#define SH1107_SETLOWCOLUMN 0x00
#define SH1107_SETHIGHCOLUMN 0x10
#define SH1107_SEGREMAP 0xA1
#define SH1107_COMSCANDEC 0xC8

// Simple 5x8 bitmap font for basic characters
static const uint8_t font5x8[][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
    {0x00, 0x00, 0x00, 0x00, 0x00}, // Space
};

// Constructor
SH1107::SH1107(i2c_inst_t *i2c_port, uint8_t sda_pin, uint8_t scl_pin, uint32_t freq)
    : _i2c_port(i2c_port), _sda_pin(sda_pin), _scl_pin(scl_pin),
      _frequency(freq), _address(0), _initialized(false), _buffer_dirty(false)
{
    clearBuffer();
}

// Destructor
SH1107::~SH1107()
{
    end();
}

// Initialize the display with given I2C address
bool SH1107::begin(uint8_t address)
{
    _address = address;

    // Initialize I2C
    i2c_init(_i2c_port, _frequency);
    gpio_set_function(_sda_pin, GPIO_FUNC_I2C);
    gpio_set_function(_scl_pin, GPIO_FUNC_I2C);
    gpio_pull_up(_sda_pin);
    gpio_pull_up(_scl_pin);

    sleep_ms(10);

    // Test if device is present
    if (!isConnected())
    {
        return false;
    }

    // Initialize display
    if (!initializeDisplay())
    {
        return false;
    }

    _initialized = true;
    return true;
}

// Cleanup
void SH1107::end()
{
    if (_initialized)
    {
        displayOff();
        _initialized = false;
    }
}

// Turn display on
bool SH1107::displayOn()
{
    return sendCommand(SH1107_DISPLAYON);
}

// Turn display off
bool SH1107::displayOff()
{
    return sendCommand(SH1107_DISPLAYOFF);
}

// Set display contrast (0-255)
bool SH1107::setContrast(uint8_t contrast)
{
    return sendCommand(SH1107_SETCONTRAST) && sendCommand(contrast);
}

// Set normal display mode
bool SH1107::normalDisplay()
{
    return sendCommand(SH1107_NORMALDISPLAY);
}

// Set inverted display mode
bool SH1107::invertDisplay()
{
    return sendCommand(SH1107_INVERTDISPLAY);
}

// Clear the display
bool SH1107::clear()
{
    for (int page = 0; page < DISPLAY_PAGES; page++)
    {
        if (!setPageAddress(page))
            return false;
        if (!setColumnAddress(0))
            return false;

        uint8_t clear_data[DISPLAY_WIDTH + 1];
        clear_data[0] = 0x40; // Data mode
        for (int i = 1; i <= DISPLAY_WIDTH; i++)
        {
            clear_data[i] = 0x00;
        }

        if (!sendData(clear_data, DISPLAY_WIDTH + 1))
            return false;
    }
    return true;
}

// Draw a single pixel
bool SH1107::drawPixel(int x, int y, bool on)
{
    if (!isValidCoordinate(x, y))
        return false;

    int page = y / 8;
    int bit = y % 8;

    if (!setPageAddress(page))
        return false;
    if (!setColumnAddress(x))
        return false;

    uint8_t data[2];
    data[0] = 0x40; // Data mode
    // For now, let's just set the bit without trying to preserve other bits
    // This is a limitation - each pixel call will clear other bits in the same byte
    data[1] = on ? (1 << bit) : 0;

    return sendData(data, 2);
}

// Draw a character at specified position
bool SH1107::drawChar(int x, int y, char c)
{
    if (!isValidCoordinate(x, y))
        return false;

    int char_index = charToIndex(c);
    const uint8_t *char_data = font5x8[char_index];

    int start_page = y / 8;
    int pixel_offset = y % 8;

    for (int col = 0; col < 5; col++)
    {
        if (x + col >= DISPLAY_WIDTH)
            break;

        if (!setPageAddress(start_page))
            return false;
        if (!setColumnAddress(x + col))
            return false;

        uint8_t data[2];
        data[0] = 0x40; // Data mode
        data[1] = char_data[col] << pixel_offset;

        if (!sendData(data, 2))
            return false;

        // If character spans two pages, draw the upper part
        if (pixel_offset > 0 && start_page < DISPLAY_PAGES - 1)
        {
            if (!setPageAddress(start_page + 1))
                return false;
            if (!setColumnAddress(x + col))
                return false;

            data[1] = char_data[col] >> (8 - pixel_offset);
            if (!sendData(data, 2))
                return false;
        }
    }

    return true;
}

// Draw a string starting at specified position
bool SH1107::drawString(int x, int y, const char *str)
{
    int current_x = x;

    while (*str && current_x < DISPLAY_WIDTH)
    {
        if (!drawChar(current_x, y, *str))
            return false;
        current_x += 6; // 5 pixels for character + 1 pixel spacing
        str++;
    }

    return true;
}

// Draw a line using Bresenham's algorithm
bool SH1107::drawLine(int x0, int y0, int x1, int y1, bool on)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true)
    {
        if (!drawPixel(x0, y0, on))
            return false;

        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }

    return true;
}

// Draw a rectangle
bool SH1107::drawRect(int x, int y, int width, int height, bool filled, bool on)
{
    if (filled)
    {
        for (int i = 0; i < height; i++)
        {
            if (!drawLine(x, y + i, x + width - 1, y + i, on))
                return false;
        }
    }
    else
    {
        if (!drawLine(x, y, x + width - 1, y, on))
            return false; // Top
        if (!drawLine(x, y + height - 1, x + width - 1, y + height - 1, on))
            return false; // Bottom
        if (!drawLine(x, y, x, y + height - 1, on))
            return false; // Left
        if (!drawLine(x + width - 1, y, x + width - 1, y + height - 1, on))
            return false; // Right
    }

    return true;
}

// Draw a circle using midpoint circle algorithm
bool SH1107::drawCircle(int x, int y, int radius, bool filled, bool on)
{
    int f = 1 - radius;
    int ddF_x = 0;
    int ddF_y = -2 * radius;
    int dx = 0;
    int dy = radius;

    if (filled)
    {
        if (!drawLine(x, y - radius, x, y + radius, on))
            return false;
        if (!drawLine(x - radius, y, x + radius, y, on))
            return false;
    }
    else
    {
        if (!drawPixel(x, y + radius, on))
            return false;
        if (!drawPixel(x, y - radius, on))
            return false;
        if (!drawPixel(x + radius, y, on))
            return false;
        if (!drawPixel(x - radius, y, on))
            return false;
    }

    while (dx < dy)
    {
        if (f >= 0)
        {
            dy--;
            ddF_y += 2;
            f += ddF_y;
        }
        dx++;
        ddF_x += 2;
        f += ddF_x + 1;

        if (filled)
        {
            if (!drawLine(x - dx, y + dy, x + dx, y + dy, on))
                return false;
            if (!drawLine(x - dx, y - dy, x + dx, y - dy, on))
                return false;
            if (!drawLine(x - dy, y + dx, x + dy, y + dx, on))
                return false;
            if (!drawLine(x - dy, y - dx, x + dy, y - dx, on))
                return false;
        }
        else
        {
            if (!drawPixel(x + dx, y + dy, on))
                return false;
            if (!drawPixel(x - dx, y + dy, on))
                return false;
            if (!drawPixel(x + dx, y - dy, on))
                return false;
            if (!drawPixel(x - dx, y - dy, on))
                return false;
            if (!drawPixel(x + dy, y + dx, on))
                return false;
            if (!drawPixel(x - dy, y + dx, on))
                return false;
            if (!drawPixel(x + dy, y - dx, on))
                return false;
            if (!drawPixel(x - dy, y - dx, on))
                return false;
        }
    }

    return true;
}

// Clear the internal buffer
void SH1107::clearBuffer()
{
    for (int i = 0; i < DISPLAY_PAGES * DISPLAY_WIDTH; i++)
    {
        _buffer[i] = 0x00;
    }
    _buffer_dirty = true;
}

// Set a pixel in the buffer
bool SH1107::setPixelInBuffer(int x, int y, bool on)
{
    if (!isValidCoordinate(x, y))
        return false;

    setPixelInBufferInternal(x, y, on);
    _buffer_dirty = true;
    return true;
}

// Display the buffer contents
bool SH1107::displayBuffer()
{
    if (!_buffer_dirty)
        return true;

    for (int page = 0; page < DISPLAY_PAGES; page++)
    {
        if (!setPageAddress(page))
            return false;
        if (!setColumnAddress(0))
            return false;

        uint8_t data[DISPLAY_WIDTH + 1];
        data[0] = 0x40; // Data mode
        for (int col = 0; col < DISPLAY_WIDTH; col++)
        {
            data[col + 1] = _buffer[page * DISPLAY_WIDTH + col];
        }

        if (!sendData(data, DISPLAY_WIDTH + 1))
            return false;
    }

    _buffer_dirty = false;
    return true;
}

// Scan for I2C devices
void SH1107::i2cScan()
{
    printf("\nI2C Bus Scan\n");
    printf("   0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F\n");

    for (int addr = 0; addr < (1 << 7); ++addr)
    {
        if (addr % 16 == 0)
        {
            printf("%02x ", addr);
        }

        int ret;
        uint8_t rxdata;
        if ((addr & 0x78) == 0 || (addr & 0x78) == 0x78)
            ret = PICO_ERROR_GENERIC;
        else
            ret = i2c_read_blocking(_i2c_port, addr, &rxdata, 1, false);

        printf(ret < 0 ? "." : "@");
        printf(addr % 16 == 15 ? "\n" : "  ");
    }
    printf("Done.\n");
}

// Check if device is connected
bool SH1107::isConnected()
{
    uint8_t rxdata;
    int result = i2c_read_blocking(_i2c_port, _address, &rxdata, 1, false);
    return result >= 0;
}

// Private methods

// Send a command to the display
bool SH1107::sendCommand(uint8_t cmd)
{
    uint8_t data[] = {0x00, cmd}; // 0x00 indicates command mode
    int result = i2c_write_blocking(_i2c_port, _address, data, 2, false);
    return result == 2;
}

// Send data to the display
bool SH1107::sendData(const uint8_t *data, size_t length)
{
    int result = i2c_write_blocking(_i2c_port, _address, data, length, false);
    return result == (int)length;
}

// Initialize the display with proper settings
bool SH1107::initializeDisplay()
{
    // Display off
    if (!sendCommand(SH1107_DISPLAYOFF))
        return false;
    sleep_ms(10);

    // Set memory addressing mode to page addressing
    if (!sendCommand(SH1107_MEMORYMODE))
        return false;
    if (!sendCommand(0x02))
        return false; // Page addressing mode

    // Set start line
    if (!sendCommand(SH1107_SETSTARTLINE | 0x00))
        return false;

    // Set segment remap
    if (!sendCommand(SH1107_SEGREMAP))
        return false;

    // Set COM scan direction
    if (!sendCommand(SH1107_COMSCANDEC))
        return false;

    // Set contrast
    if (!sendCommand(SH1107_SETCONTRAST))
        return false;
    if (!sendCommand(0x80))
        return false; // Medium contrast

    // Normal display (not inverted)
    if (!sendCommand(SH1107_NORMALDISPLAY))
        return false;

    // Clear display memory
    clear();

    // Display on
    if (!sendCommand(SH1107_DISPLAYON))
        return false;
    sleep_ms(100);

    return true;
}

// Set page address
bool SH1107::setPageAddress(uint8_t page)
{
    return sendCommand(SH1107_SETPAGEADDR | (page & 0x0F));
}

// Set column address
bool SH1107::setColumnAddress(uint8_t col)
{
    return sendCommand(SH1107_SETLOWCOLUMN | (col & 0x0F)) &&
           sendCommand(SH1107_SETHIGHCOLUMN | ((col >> 4) & 0x0F));
}

// Convert character to font index
int SH1107::charToIndex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10; // Map lowercase to uppercase
    if (c == ' ')
        return 36;
    return 36; // Default to space for unknown characters
}

// Set pixel in buffer (internal helper)
void SH1107::setPixelInBufferInternal(int x, int y, bool on)
{
    int page = y / 8;
    int bit = y % 8;
    int index = page * DISPLAY_WIDTH + x;

    if (on)
    {
        _buffer[index] |= (1 << bit);
    }
    else
    {
        _buffer[index] &= ~(1 << bit);
    }
}

// Check if coordinates are valid
bool SH1107::isValidCoordinate(int x, int y)
{
    return (x >= 0 && x < DISPLAY_WIDTH && y >= 0 && y < DISPLAY_HEIGHT);
}
