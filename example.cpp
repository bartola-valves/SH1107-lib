#include <stdio.h>
#include <cmath>
#include "pico/stdlib.h"
#include "SH1107.h"

int main()
{
    stdio_init_all();

    printf("SH1107 Library Example\n");
    printf("======================\n");

    // Create display object with default pins (SDA=8, SCL=9)
    SH1107 display;

    // Initialize display - try primary address first, then secondary
    if (!display.begin(SH1107_I2C_ADDR_PRIMARY))
    {
        printf("Failed to initialize display at primary address, trying secondary...\n");
        if (!display.begin(SH1107_I2C_ADDR_SECONDARY))
        {
            printf("Failed to initialize display at both addresses\n");
            printf("Scanning I2C bus for devices:\n");
            display.i2cScan();
            return 1;
        }
    }

    printf("Display initialized successfully at address 0x%02X\n", display.getAddress());

    // Example 1: Basic text display
    printf("Drawing text...\n");
    display.clear();
    display.drawString(10, 20, "HELLO WORLD");
    display.drawString(15, 40, "SH1107 LIB");
    display.drawString(25, 60, "EXAMPLE");
    sleep_ms(2000);

    // Example 2: Drawing shapes
    printf("Drawing shapes...\n");
    display.clear();

    // Draw rectangles
    display.drawRect(10, 10, 30, 20, false); // Outline rectangle
    display.drawRect(50, 10, 30, 20, true);  // Filled rectangle

    // Draw circles
    display.drawCircle(25, 70, 15, false); // Outline circle
    display.drawCircle(70, 70, 15, true);  // Filled circle

    // Draw lines
    display.drawLine(0, 0, 127, 127); // Diagonal line
    display.drawLine(127, 0, 0, 127); // Other diagonal

    sleep_ms(3000);

    // Example 3: Using the buffer for efficient drawing
    printf("Using buffer for efficient drawing...\n");
    display.clearBuffer();

    // Draw a pattern in the buffer
    for (int x = 0; x < 128; x += 4)
    {
        for (int y = 0; y < 128; y += 4)
        {
            display.setPixelInBuffer(x, y, true);
        }
    }

    // Display the buffer
    display.displayBuffer();
    sleep_ms(2000);

    // Example 4: Animation
    printf("Running animation...\n");
    for (int frame = 0; frame < 64; frame++)
    {
        display.clear();

        // Moving circle
        int x = 20 + frame;
        int y = 64 + 20 * sin(frame * 0.1);
        display.drawCircle(x, y, 8, true);

        // Frame counter
        char frame_text[20];
        sprintf(frame_text, "FRAME %d", frame);
        display.drawString(10, 10, frame_text);

        sleep_ms(50);
    }

    // Example 5: Contrast and inversion demo
    printf("Testing contrast and inversion...\n");
    display.clear();
    display.drawString(20, 30, "CONTRAST");
    display.drawString(30, 50, "TEST");

    // Test different contrast levels
    for (int contrast = 0; contrast <= 255; contrast += 32)
    {
        display.setContrast(contrast);
        printf("Contrast: %d\n", contrast);
        sleep_ms(500);
    }

    // Reset to normal contrast
    display.setContrast(128);

    // Test inversion
    printf("Testing inversion...\n");
    display.invertDisplay();
    sleep_ms(1000);
    display.normalDisplay();
    sleep_ms(1000);

    // Final message
    display.clear();
    display.drawString(15, 40, "DEMO DONE");
    display.drawString(25, 60, "SUCCESS!");

    printf("Demo completed successfully!\n");

    // Keep the final message on screen
    while (true)
    {
        sleep_ms(1000);
    }

    return 0;
}
