#include <stdio.h>
#include <inttypes.h>
#include <string.h>
#include "pico/time.h"
#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hw.h"
#include "disp.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"

#define SPI_INSTANCE spi1

static uint8_t vcom_state = 0;

// Helper to reverse bits in a byte for the Line Address
static uint8_t reverse_8(uint8_t b) {
    b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
    b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
    b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
    return b;
}

void disp_init() {
    // Sharp displays can typically handle up to 8MHz. 
    // 2MHz is very safe, 4MHz or 8MHz will make the refresh snappier.
    spi_init(SPI_INSTANCE, 2000000); 
    spi_set_format(SPI_INSTANCE, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    
    gpio_set_function(DISP_SPI_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(DISP_SPI_CLK, GPIO_FUNC_SPI);

    gpio_init(DISP_SPI_CS);
    gpio_set_dir(DISP_SPI_CS, GPIO_OUT);
    gpio_put(DISP_SPI_CS, 0); 
    
    sleep_ms(100);
    disp_clear();
    sleep_ms(1);
    gpio_put(DISP_SPI_CS, 0);
}

void disp_refresh(const uint8_t *fb_data, size_t len) {
    // Toggle VCOM bit every refresh to prevent DC offset
    vcom_state ^= SHARP_CMD_VCOM;
    uint8_t cmd = SHARP_CMD_WRITE | vcom_state;
    uint8_t trailer = 0x00;

    gpio_put(DISP_SPI_CS, 1);
    sleep_us(2); 

    // 1. Send Update Command
    spi_write_blocking(SPI_INSTANCE, &cmd, 1);
    uint8_t line_buf[DISP_LINE_BYTES];

    for (int y = 0; y < DISP_HEIGHT; y++) {
        // 2. Send Line Address (1-indexed and bit-reversed)
        uint8_t line_addr = reverse_8((uint8_t)(y + 1));
        spi_write_blocking(SPI_INSTANCE, &line_addr, 1);

        // 3. Send Data (50 bytes for 400 pixels)
        const uint8_t *row_ptr = &fb_data[y * DISP_LINE_BYTES];
        for (int i = 0; i < DISP_LINE_BYTES; i++) {
            line_buf[i] = (uint8_t)(row_ptr[i] ^ 0xFF);
        }
        spi_write_blocking(SPI_INSTANCE, line_buf, DISP_LINE_BYTES);

        // 4. Send 8-bit trailer per line
        spi_write_blocking(SPI_INSTANCE, &trailer, 1);
    }

    // 5. Final 8-bit trailer to end the transfer
    spi_write_blocking(SPI_INSTANCE, &trailer, 1);
    
    sleep_us(2); 
    gpio_put(DISP_SPI_CS, 0);
}

void disp_clear() {
    vcom_state ^= SHARP_CMD_VCOM;
    uint8_t cmd = SHARP_CMD_CLEAR | vcom_state;
    uint8_t trailer = 0x00;

    gpio_put(DISP_SPI_CS, 1);
    sleep_ms(2);
    spi_write_blocking(SPI_INSTANCE, &cmd, 1);
    spi_write_blocking(SPI_INSTANCE, &trailer, 1);
    sleep_ms(2);
    gpio_put(DISP_SPI_CS, 0);
}