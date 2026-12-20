#pragma once

/* Luckfox Pico Plus / Buildroot. GPIO numbers below use Linux sysfs numbering. */
#define SPI_DEVICE      "/dev/spidev0.0"  /* SPI0_M0, hardware CS0 on pin 12 */
#define SPI_HZ          8000000u
#define PIN_DC          59                /* header 11, GPIO1_A2 */
#define PIN_RST         34                /* header 16, GPIO1_C3. Disable MISO. */
#define LCD_MADCTL      0x48              /* try 0x40 if red and blue are swapped */
#define LCD_INVERT      1
#define CAMERA_WIDTH    320
#define CAMERA_HEIGHT   240
#define VIEW_SECONDS    60
#define FRAME_GAP_MS    1000u
