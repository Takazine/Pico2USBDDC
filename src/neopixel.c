#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"

#include "common.h"
#include "neopixel.h"
#include "neopixel.pio.h"

static const PIO neopixel_pio = pio1;
static uint neopixel_sm;
static uint32_t last_sample_rate = UINT32_MAX;
static uint32_t neopixel_clk_sys_hz;

bool neopix_rgb(uint8_t red, uint8_t green, uint8_t blue)
{
    if (pio_sm_is_tx_fifo_full(neopixel_pio, neopixel_sm))
        return false;

    uint32_t grb = ((uint32_t)green << 16) | ((uint32_t)red << 8) | blue;
    pio_sm_put(neopixel_pio, neopixel_sm, grb << 8);
    return true;
}

void neopixel_init(void)
{
    gpio_init(NEOPIX_POWER_PIN);
    gpio_set_dir(NEOPIX_POWER_PIN, GPIO_OUT);
    gpio_put(NEOPIX_POWER_PIN, true);
    sleep_ms(1);

    neopixel_sm = pio_claim_unused_sm(neopixel_pio, true);
    uint offset = pio_add_program(neopixel_pio, &neopixel_program);
    pio_sm_config config = neopixel_program_get_default_config(offset);

    pio_gpio_init(neopixel_pio, NEOPIX_DATA_PIN);
    pio_sm_set_consecutive_pindirs(neopixel_pio, neopixel_sm, NEOPIX_DATA_PIN, 1, true);
    sm_config_set_sideset_pins(&config, NEOPIX_DATA_PIN);
    sm_config_set_out_shift(&config, false, true, 24);
    neopixel_clk_sys_hz = clock_get_hz(clk_sys);
    sm_config_set_clkdiv(&config, (float)neopixel_clk_sys_hz / 8000000.0f);

    pio_sm_init(neopixel_pio, neopixel_sm, offset, &config);
    pio_sm_set_pins_with_mask(neopixel_pio, neopixel_sm, 0, 1u << NEOPIX_DATA_PIN);
    pio_sm_set_enabled(neopixel_pio, neopixel_sm, true);
}

void neopixel_update_clock(void)
{
    uint32_t clk_sys_hz = clock_get_hz(clk_sys);
    if (clk_sys_hz == neopixel_clk_sys_hz)
        return;

    pio_sm_set_clkdiv(neopixel_pio, neopixel_sm, (float)clk_sys_hz / 8000000.0f);
    pio_sm_clkdiv_restart(neopixel_pio, neopixel_sm);
    neopixel_clk_sys_hz = clk_sys_hz;
}

void neopixel_update_audio_rate(uint32_t sample_rate)
{
    if (sample_rate == last_sample_rate)
        return;

    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;

    switch (sample_rate)
    {
    case 44100:
        red = 64;
        break;
    case 48000:
        green = 64;
        break;
    case 88200:
        red = 32;
        blue = 32;
        break;
    case 96000:
        green = 32;
        blue = 32;
        break;
    default:
        break;
    }

    if (neopix_rgb(red, green, blue))
        last_sample_rate = sample_rate;
}
