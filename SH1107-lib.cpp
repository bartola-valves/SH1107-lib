#include <stdio.h>
#include "pico/stdlib.h"
#include "SH1107.h"

// my Aliexpress SH1107 OLED display test
// Example url: https://www.aliexpress.com/item/4000049991220.html?spm=a2g0o.order_list.order_list_main.22.79db1802WQlp6D
// Address is 0x3C
// Connected UART on pins 0 and 1
// SDA on pin 8, SCL on pin 9
// VCC from Raspberry Pi Pico 3.3V pin
// GND from Raspberry Pi Pico GND pin

int main()
{
    stdio_init_all();

    printf("Simple SH1107 Display Test (Using Library)\n");
    printf("==========================================\n");

    // Create display object using default settings
    SH1107 display;

    // Test and initialize display
    bool display_found = false;

    // Try primary address first
    if (display.begin(SH1107_I2C_ADDR_PRIMARY))
    {
        display_found = true;
        printf("Display found at primary address 0x%02X\n", SH1107_I2C_ADDR_PRIMARY);
    }
    // Try secondary address if primary failed
    else if (display.begin(SH1107_I2C_ADDR_SECONDARY))
    {
        display_found = true;
        printf("Display found at secondary address 0x%02X\n", SH1107_I2C_ADDR_SECONDARY);
    }

    if (display_found)
    {
        printf("Display initialized successfully at address 0x%02X\n", display.getAddress());

        // Clear and show initial message
        display.clear();
        printf("Display should now be clear!\n");
        sleep_ms(1000);

        // Draw "Hello World"
        printf("Drawing Hello World...\n");
        if (display.drawString(10, 20, "HELLO WORLD"))
        {
            printf("✓ Hello World displayed!\n");
        }
        else
        {
            printf("✗ Failed to draw text\n");
        }

        // Draw some additional text
        sleep_ms(2000);
        if (display.drawString(15, 40, "PICO TEST"))
        {
            printf("✓ Additional text displayed!\n");
        }

        if (display.drawString(25, 60, "SH1107"))
        {
            printf("✓ Display type shown!\n");
        }

        // Wait before graphics test
        sleep_ms(3000);
        printf("Testing graphics...\n");

        // Clear the display explicitly before drawing graphics
        display.clear();
        sleep_ms(500);

        // Use buffer-based drawing for better results
        printf("Using buffer for graphics...\n");
        display.clearBuffer();

        // Draw rectangle in buffer
        printf("Drawing rectangle...\n");
        for (int i = 10; i < 50; i++)
        {
            for (int j = 10; j < 40; j++)
            {
                if (i == 10 || i == 49 || j == 10 || j == 39)
                {
                    display.setPixelInBuffer(i, j, true);
                }
            }
        }

        // Draw filled circle in buffer
        printf("Drawing circle...\n");
        int cx = 80, cy = 60, r = 20;
        for (int i = cx - r; i <= cx + r; i++)
        {
            for (int j = cy - r; j <= cy + r; j++)
            {
                int dx = i - cx;
                int dy = j - cy;
                if (dx * dx + dy * dy <= r * r)
                {
                    display.setPixelInBuffer(i, j, true);
                }
            }
        }

        // Draw line in buffer
        printf("Drawing line...\n");
        for (int i = 0; i < 128; i++)
        {
            display.setPixelInBuffer(i, 100, true);
        }

        // Display the buffer
        printf("Updating display...\n");
        display.displayBuffer();
        sleep_ms(1000);

        // Add text on top
        printf("Adding text...\n");
        display.drawString(20, 80, "GRAPHICS");
        sleep_ms(1000);

        printf("✓ Graphics test complete!\n");
    }
    else
    {
        printf("No display found. Check wiring.\n");
        printf("Scanning I2C bus:\n");
        display.i2cScan();
    }

    while (true)
    {
        printf("Test complete. Looping...\n");
        sleep_ms(5000);
    }
}
