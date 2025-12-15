#pragma once

#include <inttypes.h>
#include "driver/rmt_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Remove this for 3-color leds
#define ws2811_HAVE_WHITE

// color_t is the wire protocol for a single LED.
// we'll make some functions to convert it to and from user-friendly formats.
// This can be abstracted later.
typedef union {
    struct {
        // Change this order to change bit-order in the wire
        uint8_t green;
        uint8_t red;
        uint8_t blue;
#ifdef ws2811_HAVE_WHITE
        uint8_t white;
#endif
    };
    // uint32_t raw;   Only useful for debugging, but breaks the protocol if the size is wrong.
} color_t;


typedef struct {
// set these before starting:
    uint8_t led_count;
    uint8_t pin;
    color_t* buffer;

// privates
    rmt_channel_handle_t rmt_channel;
    rmt_encoder_handle_t rmt_encoder;
    // used in the encoder
    size_t offset;
} ws2811_t;

// creates and initiates the rmt channel.
// .buffer, .led_count, .pin should already be set!
void ws2811_init(ws2811_t*);

color_t ws2811_make_color(
    uint8_t red, uint8_t green, uint8_t blue
#ifdef ws2811_HAVE_WHITE
    , uint8_t white
#endif
);

void ws2811_set_led(ws2811_t*, uint8_t pixel, color_t color);

void ws2811_render(ws2811_t*);

// I'm not sure when calling this is actually needed.
void ws2811_wait_for_render(ws2811_t* this, int timeout_ms);

#ifdef __cplusplus
}
#endif
