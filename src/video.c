#include <stdio.h>
#include "hw.h"
#include "video.h"
#include "disp.h"

// Pointer to the Mac emulator's RAM where the screen lives
static uint8_t *video_framebuffer_ptr = NULL;

// Helper to track when to refresh
static int frame_skip_counter = 0;

void video_init(uint32_t *framebuffer)
{
    // The emulator passes a uint32_t pointer, but we treat it as bytes for SPI
    video_framebuffer_ptr = (uint8_t *)framebuffer;
    printf("Video: Sharp display shim initialized.\n");
}

void video_task(void)
{
    if (!video_framebuffer_ptr) return;

    // FRAME SKIP LOGIC:
    // The SPI refresh at 4MHz takes ~25-30ms.
    // The Mac generates a frame every ~16ms (60Hz).
    // If we refresh every frame, the emulator will run at half speed (slow motion).
    // Skipping 1 frame (refreshing at 30Hz) restores emulation speed.
    
    frame_skip_counter++;
    if (frame_skip_counter >= 2) { 
        disp_refresh(video_framebuffer_ptr, DISP_WIDTH * DISP_HEIGHT / 8);
        frame_skip_counter = 0;
    }
}