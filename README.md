Minimalist WS2811 driver for ESP32
==================================

Yes, another one.

- Minimalist
- For Espressif 6.0 (FreeRTOS)
- Using RMT
- Pure C

Usage
-----

`rbglink.c` is an example.

1. Copy `ws2811.h` and `.c` to your project.
2. Customize `define ws2811_HAVE_WHITE`, `typedef color_t` and `ws2811_make_color()` to your specific LED strip (Probably by trial and error). `color_t` is the wire-protocol.
3. Init a `ws2811_t` struct with a .buffer, .led_count and .pin number, and invoke `ws2811_init()` on it.
4. Set a led color by `ws2811_set_led(ws2811_t*, led_index, color_t)`.
5. Call `ws2811_render()` to send the message, and maybe `_wait_for_render()`.

There's a bunch of timing information that you probably don't need to adjust.

License - CC0.
