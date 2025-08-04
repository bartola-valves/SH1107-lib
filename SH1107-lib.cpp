#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

// I2C defines
#define I2C_PORT i2c0
#define I2C_SDA 8
#define I2C_SCL 9

// Common I2C addresses for SH1107 displays (7-bit addresses)
#define SH1107_I2C_ADDR_PRIMARY   0x3C  // Most common
#define SH1107_I2C_ADDR_SECONDARY 0x3D  // Alternative

// Basic SH1107 commands
#define SH1107_DISPLAYOFF 0xAE
#define SH1107_DISPLAYON 0xAF
#define SH1107_SETCONTRAST 0x81
#define SH1107_NORMALDISPLAY 0xA6
#define SH1107_INVERTDISPLAY 0xA7

// Additional SH1107 commands for proper initialization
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
const uint8_t font5x8[][5] = {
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


// Function declarations
void i2c_scan();
bool send_command(uint8_t addr, uint8_t cmd);
bool test_display(uint8_t addr);
bool init_display(uint8_t addr);
bool clear_display(uint8_t addr);
bool draw_char(uint8_t addr, int x, int y, char c);
bool draw_string(uint8_t addr, int x, int y, const char* str);

// Initialize display properly
bool init_display(uint8_t addr) {
    printf("Initializing display at 0x%02X...\n", addr);
    
    // Display off
    if (!send_command(addr, SH1107_DISPLAYOFF)) return false;
    sleep_ms(10);
    
    // Set memory addressing mode to page addressing
    if (!send_command(addr, SH1107_MEMORYMODE)) return false;
    if (!send_command(addr, 0x02)) return false; // Page addressing mode
    
    // Set start line
    if (!send_command(addr, SH1107_SETSTARTLINE | 0x00)) return false;
    
    // Set segment remap
    if (!send_command(addr, SH1107_SEGREMAP)) return false;
    
    // Set COM scan direction
    if (!send_command(addr, SH1107_COMSCANDEC)) return false;
    
    // Set contrast
    if (!send_command(addr, SH1107_SETCONTRAST)) return false;
    if (!send_command(addr, 0x80)) return false; // Medium contrast
    
    // Normal display (not inverted)
    if (!send_command(addr, SH1107_NORMALDISPLAY)) return false;
    
    // Clear display memory
    clear_display(addr);
    
    // Display on
    if (!send_command(addr, SH1107_DISPLAYON)) return false;
    sleep_ms(100);
    
    printf("✓ Display initialized successfully\n");
    return true;
}
// Function to scan for I2C devices
void i2c_scan() {
    printf("\nI2C Bus Scan\n");
    printf("   0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F\n");

    for (int addr = 0; addr < (1 << 7); ++addr) {
        if (addr % 16 == 0) {
            printf("%02x ", addr);
        }

        int ret;
        uint8_t rxdata;
        if ((addr & 0x78) == 0 || (addr & 0x78) == 0x78)
            ret = PICO_ERROR_GENERIC;
        else
            ret = i2c_read_blocking(I2C_PORT, addr, &rxdata, 1, false);

        printf(ret < 0 ? "." : "@");
        printf(addr % 16 == 15 ? "\n" : "  ");
    }
    printf("Done.\n");
}

// Send command to display
bool send_command(uint8_t addr, uint8_t cmd) {
    uint8_t data[] = {0x00, cmd}; // 0x00 indicates command mode
    int result = i2c_write_blocking(I2C_PORT, addr, data, 2, false);
    return result == 2;
}

// Test basic display functionality
bool test_display(uint8_t addr) {
    printf("Testing display at address 0x%02X...\n", addr);
    
    // Try to turn display off
    if (!send_command(addr, SH1107_DISPLAYOFF)) {
        printf("Failed to send display off command\n");
        return false;
    }
    sleep_ms(100);
    
    // Try to set contrast
    if (!send_command(addr, SH1107_SETCONTRAST)) {
        printf("Failed to send contrast command\n");
        return false;
    }
    if (!send_command(addr, 0x80)) { // Medium contrast
        printf("Failed to send contrast value\n");
        return false;
    }
    sleep_ms(100);
    
    // Try to turn display on
    if (!send_command(addr, SH1107_DISPLAYON)) {
        printf("Failed to send display on command\n");
        return false;
    }
    sleep_ms(100);
    
    printf("✓ Display at 0x%02X responded to basic commands\n", addr);
    return true;
}

// Clear the display by writing zeros to all pages
bool clear_display(uint8_t addr) {
    printf("Clearing display...\n");
    
    for (int page = 0; page < 16; page++) { // SH1107 has 16 pages for 128x128
        // Set page address
        if (!send_command(addr, SH1107_SETPAGEADDR | page)) return false;
        
        // Set column address to start
        if (!send_command(addr, SH1107_SETLOWCOLUMN | 0x00)) return false;
        if (!send_command(addr, SH1107_SETHIGHCOLUMN | 0x00)) return false;
        
        // Send 128 bytes of zeros (clear the page)
        uint8_t clear_data[129]; // 128 data bytes + 1 control byte
        clear_data[0] = 0x40; // Data mode (not command mode)
        for (int i = 1; i <= 128; i++) {
            clear_data[i] = 0x00; // Clear pixel data
        }
        
        int result = i2c_write_blocking(I2C_PORT, addr, clear_data, 129, false);
        if (result != 129) {
            printf("Failed to clear page %d\n", page);
            return false;
        }
    }
    
    printf("✓ Display cleared\n");
    return true;
}

// Character mapping function
int char_to_index(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
    if (c >= 'a' && c <= 'z') return c - 'a' + 10; // Map lowercase to uppercase
    if (c == ' ') return 36;
    return 36; // Default to space for unknown characters
}

// Draw a single character at specified position
bool draw_char(uint8_t addr, int x, int y, char c) {
    int char_index = char_to_index(c);
    const uint8_t *char_data = font5x8[char_index];
    
    // Calculate which page the character starts on
    int start_page = y / 8;
    int pixel_offset = y % 8;
    
    for (int col = 0; col < 5; col++) {
        if (x + col >= 128) break; // Don't draw beyond screen width
        
        // Set page address
        if (!send_command(addr, SH1107_SETPAGEADDR | start_page)) return false;
        
        // Set column address
        if (!send_command(addr, SH1107_SETLOWCOLUMN | ((x + col) & 0x0F))) return false;
        if (!send_command(addr, SH1107_SETHIGHCOLUMN | (((x + col) >> 4) & 0x0F))) return false;
        
        // Send character data
        uint8_t data[2];
        data[0] = 0x40; // Data mode
        data[1] = char_data[col] << pixel_offset;
        
        int result = i2c_write_blocking(I2C_PORT, addr, data, 2, false);
        if (result != 2) return false;
        
        // If character spans two pages, draw the upper part
        if (pixel_offset > 0 && start_page < 15) {
            if (!send_command(addr, SH1107_SETPAGEADDR | (start_page + 1))) return false;
            if (!send_command(addr, SH1107_SETLOWCOLUMN | ((x + col) & 0x0F))) return false;
            if (!send_command(addr, SH1107_SETHIGHCOLUMN | (((x + col) >> 4) & 0x0F))) return false;
            
            data[1] = char_data[col] >> (8 - pixel_offset);
            result = i2c_write_blocking(I2C_PORT, addr, data, 2, false);
            if (result != 2) return false;
        }
    }
    
    return true;
}

// Draw a string starting at specified position
bool draw_string(uint8_t addr, int x, int y, const char* str) {
    int current_x = x;
    
    while (*str && current_x < 128) {
        if (!draw_char(addr, current_x, y, *str)) return false;
        current_x += 6; // 5 pixels for character + 1 pixel spacing
        str++;
    }
    
    return true;
}

int main()
{
    stdio_init_all();
    
    printf("Simple SH1107 Display Test\n");
    printf("===========================\n");

    // I2C Initialisation
    i2c_init(I2C_PORT, 400*1000);
    
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
    
    printf("I2C initialized on GPIO%d (SDA) and GPIO%d (SCL) at 400kHz\n", I2C_SDA, I2C_SCL);
    
    sleep_ms(100);
    
    // Scan for I2C devices
    i2c_scan();
    
    // Test and initialize display
    bool display_found = false;
    uint8_t display_addr = 0;
    
    // Try primary address first
    if (test_display(SH1107_I2C_ADDR_PRIMARY)) {
        display_addr = SH1107_I2C_ADDR_PRIMARY;
        display_found = true;
        printf("Display found at primary address 0x%02X\n", display_addr);
    }
    // Try secondary address if primary failed
    else if (test_display(SH1107_I2C_ADDR_SECONDARY)) {
        display_addr = SH1107_I2C_ADDR_SECONDARY;
        display_found = true;
        printf("Display found at secondary address 0x%02X\n", display_addr);
    }
    
    if (display_found) {
        // Properly initialize the display
        if (init_display(display_addr)) {
            printf("Display should now be clear!\n");
            
            // Draw "Hello World"
            printf("Drawing Hello World...\n");
            if (draw_string(display_addr, 10, 20, "HELLO WORLD")) {
                printf("✓ Hello World displayed!\n");
            } else {
                printf("✗ Failed to draw text\n");
            }
            
            // Draw some additional text
            sleep_ms(1000);
            if (draw_string(display_addr, 15, 40, "PICO TEST")) {
                printf("✓ Additional text displayed!\n");
            }
            
            if (draw_string(display_addr, 25, 60, "SH1107")) {
                printf("✓ Display type shown!\n");
            }
        }
    } else {
        printf("No display found. Check wiring.\n");
    }
    
    while (true) {
        printf("Test complete. Looping...\n");
        sleep_ms(5000);
    }
}
