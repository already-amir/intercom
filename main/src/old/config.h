#pragma once

#define SPI_DEVICE "/dev/spidev0.0"
#define SPI_SPEED 24000000u

#define PIN_DC 59
#define PIN_RST 34
#define PIN_CS 48
#define PIN_SDA 50
#define PIN_SCL 49

/*
 * MADCTL Register (0x36)
 *
 * D7 D6 D5 D4 D3  D2 D1 D0
 * MY MX MV ML BGR MH  0  0
 *  0  1  0  0  1   0  0  0
 */
#define LCD_MADCTL 0x48
#define LCD_INVERT 1

#define CAMERA_WIDTH 320
#define CAMERA_HEIGHT 240

#define VIEW_SECONDS 60
#define FRAME_GAP_MS 1000u
