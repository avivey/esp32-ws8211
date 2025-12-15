#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"

#include "ws2811.h"

void app_main(void)
{

    color_t
        red   = ws2811_make_color(255, 0, 0,  0),
        green = ws2811_make_color(0, 255, 0, 0),
        blue  = ws2811_make_color(0, 0, 255, 0),
        white = ws2811_make_color(0, 0, 0, 255),
        super_white = ws2811_make_color(255, 255, 255, 255);

    color_t anim[] = {
        white,
        super_white,
        red,
        green,
        blue,
    };

    const int n = 3;

    color_t buffer[n];

    ws2811_t my_leds = {
      .led_count = n,
      .pin = 0,
      .buffer = buffer,
    };

    ws2811_init(&my_leds);

    int i = 0;

    while(true) {
        for (int j = 0; j< my_leds.led_count; j ++) {
            ws2811_set_led(&my_leds, j, anim[i]);
        }
        i = (i + 1) % 5;
        ws2811_render(&my_leds);

        vTaskDelay(1 * 1000 / portTICK_PERIOD_MS);
    }

}
