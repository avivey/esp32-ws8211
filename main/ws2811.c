#include "ws2811.h"

#include "freertos/FreeRTOS.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"


// Customize here for different leds:

color_t ws2811_make_color(
    uint8_t red, uint8_t green, uint8_t blue
#ifdef ws2811_HAVE_WHITE
    , uint8_t white
#endif
) {

    return (color_t){
        .red = red,
        .green = green,
        .blue = blue,
#ifdef ws2811_HAVE_WHITE
        .white = white
#endif
    };
}
///////////////////////


//////////////////////

// from https://github.com/espressif/esp-idf/blob/master/examples/peripherals/rmt/led_strip_simple_encoder/main/led_strip_example_main.c:

#define RMT_LED_STRIP_RESOLUTION_HZ  10000000 // 10MHz resolution, 1 tick = 0.1us (led strip needs a high resolution)

static const rmt_symbol_word_t ws2812_zero = {
    .level0 = 1,
    .duration0 = 0.3 * RMT_LED_STRIP_RESOLUTION_HZ / 1000000, // T0H=0.3us
    .level1 = 0,
    .duration1 = 0.9 * RMT_LED_STRIP_RESOLUTION_HZ / 1000000, // T0L=0.9us
};

static const rmt_symbol_word_t ws2812_one = {
    .level0 = 1,
    .duration0 = 0.9 * RMT_LED_STRIP_RESOLUTION_HZ / 1000000, // T1H=0.9us
    .level1 = 0,
    .duration1 = 0.3 * RMT_LED_STRIP_RESOLUTION_HZ / 1000000, // T1L=0.3us
};

//reset defaults to 50uS
static const rmt_symbol_word_t ws2812_reset = {
    .level0 = 0,
    .duration0 = RMT_LED_STRIP_RESOLUTION_HZ / 1000000 * 50 / 2,
    .level1 = 0,
    .duration1 = RMT_LED_STRIP_RESOLUTION_HZ / 1000000 * 50 / 2,
};

////////////////////////////////

static size_t ws2811_rmt_encoder(
    const void *data_p,
    size_t data_size, size_t symbols_written, size_t symbols_free,
    rmt_symbol_word_t *symbols,
    bool *done, void *arg) {

    ws2811_t* target = (ws2811_t*)arg;

    if (symbols_written == 0) {
        target->offset = 0;
        // We can also remove .offset and calculate it as symbols_written / sizeof(color_t)
    }

    if (target->offset > data_size) {
        *done = true;
        return 0;
    }

    // I want to write 1 light at a time.
    if (symbols_free < sizeof(color_t)) {
        // ask for more space
        *done = false;
        return 0;
    }

    color_t* data = (color_t*)data_p;

    if (target->led_count <= target->offset) {
        // End of buffer - send the reset signal
        // Probably not really required, it's just 50ms of quiet.
        symbols[0] = ws2812_reset;
        *done = true;
        return 1;
    }

    size_t bytes = sizeof(color_t);
    // We're only sending one led for each call to the encoder. It's easier to code this way.
    uint8_t* ptr = (uint8_t*)&(data[target->offset]);
    size_t symbol_count = 0;

    while (bytes > 0) {
        uint8_t byte = *ptr;
        for (uint8_t bitmask = 0b10000000; bitmask != 0; bitmask >>= 1) {
            symbols[symbol_count] = (byte & bitmask) ? ws2812_one : ws2812_zero;
            symbol_count ++;
        }
        bytes --;
        ptr ++;
    }

    target->offset ++;

    return symbol_count;
}


void ws2811_set_led(ws2811_t* this, uint8_t pixel, color_t color) {
    assert (pixel < this->led_count);

    this->buffer[pixel] = color;
    // ok, maybe this method is redundant.
}

void ws2811_init(ws2811_t* target) {
    assert(target->buffer != NULL);
    assert(target->led_count > 0);

    rmt_tx_channel_config_t tx_chan_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT, // select source clock
        .gpio_num = target->pin,
        .mem_block_symbols = 64, // increase the block size can make the LED less flickering
        .resolution_hz = RMT_LED_STRIP_RESOLUTION_HZ,
        .trans_queue_depth = 4, // number of transactions that can be pending in the background
    };

    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_config, &(target->rmt_channel)));

    const rmt_simple_encoder_config_t simple_encoder_cfg = {
        .callback = ws2811_rmt_encoder,
        .arg = target,
        .min_chunk_size = sizeof(color_t),
    };

    ESP_ERROR_CHECK(rmt_new_simple_encoder(&simple_encoder_cfg, &(target->rmt_encoder)));

    ESP_ERROR_CHECK(rmt_enable(target->rmt_channel));
}

void ws2811_render(ws2811_t* this) {
    rmt_transmit_config_t tx_config = {
        .loop_count = 0,
    };
    ESP_ERROR_CHECK(
        rmt_transmit(
            this->rmt_channel, this->rmt_encoder,
            this->buffer, sizeof(color_t) * this->led_count,
            &tx_config));
        }

void ws2811_wait_for_render(ws2811_t* this, int timeout_ms) {
    ESP_ERROR_CHECK(rmt_tx_wait_all_done(this->rmt_channel, timeout_ms));
}
