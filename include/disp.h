#ifndef DISP_H
#define DISP_H
#define DISP_SPI_PAUSE   100   /* Display SPI microseconds between each pin state change */

#include "hw.h"

#define DISP_LINE_BYTES     (DISP_WIDTH / 8) // 50 bytes per line

#define SHARP_CMD_WRITE     0x80 // Bit-reversed 0x01
#define SHARP_CMD_VCOM      0x40 // Bit-reversed 0x02
#define SHARP_CMD_CLEAR     0x20 // Bit-reversed 0x04
void disp_init();

#endif