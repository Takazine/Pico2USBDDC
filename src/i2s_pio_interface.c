/*
* Copyright (c) 2025 ArqAlice
* Modified by Takazine 2026
* Assisted by GitHub Copilot
*
* Released under the MIT license
* https://opensource.org/licenses/mit-license.php
*/

#include "i2s_pio_interface.h"
#include "common.h"

// PIO
static uint mclk_program_offset;

static void apply_i2s_clkdiv(pio_sm_config *sm_config, uint32_t freq)
{
	uint32_t target_pio_hz = (freq * get_ratio_upsampling_core0(freq) * get_ratio_upsampling_core1()) << 7u;
	if (target_pio_hz == 0u)
		return;

	uint32_t clk_sys_hz = clock_get_hz(clk_sys);
	// 専用PLLクロック(135.428571MHz / 147.428571MHz 等)では誤差1000ppm以内の整数分周(frac=0)を強制し、
	// 分数分周による決定論的ジッタをゼロにする。
	uint32_t div_int = (clk_sys_hz + (target_pio_hz >> 1u)) / target_pio_hz;
	int64_t diff = (int64_t)clk_sys_hz - (int64_t)div_int * (int64_t)target_pio_hz;
	if (diff < 0)
		diff = -diff;
	if (div_int >= 1u && div_int <= 65535u && (diff * 1000LL) <= (int64_t)target_pio_hz * (int64_t)div_int)
	{
		sm_config_set_clkdiv_int_frac(sm_config, (uint16_t)div_int, 0u);
		return;
	}

	float div = (float)clk_sys_hz / (float)target_pio_hz;
	sm_config_set_clkdiv(sm_config, div);
}

// I2S_16bit_program → 16bitI2S（主にTDA1543等のNOS用）
// I2S_32bit_program → 32bitI2S（通常の32bitI2Sフォーマット）
// I2S_32bit_inv_program → 32bitI2S（32bitI2SのBCLKとLRCKのGPIOを反転したもの）
void I2S_16bit_program_init(PIO pio, uint sm, uint data_pin, uint sideset_base, uint freq, pio_sm_config *sm_config_out, uint *offset_out)
{
	uint offset = pio_add_program(pio, &I2S_16bit_program);
	pio_sm_config sm_config = I2S_16bit_program_get_default_config(offset);

	pio_gpio_init(pio, data_pin);
	pio_gpio_init(pio, sideset_base);
	pio_gpio_init(pio, sideset_base + 1);

	pio_sm_set_consecutive_pindirs(pio, sm, data_pin, 1, true);
	pio_sm_set_consecutive_pindirs(pio, sm, sideset_base, 2, true);
	sm_config_set_fifo_join(&sm_config, PIO_FIFO_JOIN_TX); // RX FIFOを無効にして2倍のTX FIFOを使用する

	sm_config_set_out_pins(&sm_config, data_pin, 1);
	sm_config_set_sideset_pins(&sm_config, sideset_base);
	sm_config_set_out_shift(&sm_config, false, true, 32);
	apply_i2s_clkdiv(&sm_config, freq);

	pio_sm_init(pio, sm, offset, &sm_config);
	pio_sm_set_enabled(pio, sm, true);

	*sm_config_out = sm_config;
	*offset_out = offset;
}

void I2S_32bit_program_init(PIO pio, uint sm, uint data_pin, uint sideset_base, uint freq, pio_sm_config *sm_config_out, uint *offset_out)
{
	uint offset = pio_add_program(pio, &I2S_32bit_program);
	pio_sm_config sm_config = I2S_32bit_program_get_default_config(offset);

	pio_gpio_init(pio, data_pin);
	pio_gpio_init(pio, sideset_base);
	pio_gpio_init(pio, sideset_base + 1);

	pio_sm_set_consecutive_pindirs(pio, sm, data_pin, 1, true);
	pio_sm_set_consecutive_pindirs(pio, sm, sideset_base, 2, true);
	sm_config_set_fifo_join(&sm_config, PIO_FIFO_JOIN_TX); // RX FIFOを無効にして2倍のTX FIFOを使用する

	sm_config_set_out_pins(&sm_config, data_pin, 1);
	sm_config_set_sideset_pins(&sm_config, sideset_base);
	sm_config_set_out_shift(&sm_config, false, true, 32);
	apply_i2s_clkdiv(&sm_config, freq);

	pio_sm_init(pio, sm, offset, &sm_config);
	pio_sm_set_enabled(pio, sm, true);

	*sm_config_out = sm_config;
	*offset_out = offset;
}

void I2S_32bit_inv_program_init(PIO pio, uint sm, uint data_pin, uint sideset_base, uint freq, pio_sm_config *sm_config_out, uint *offset_out)
{
	uint offset = pio_add_program(pio, &I2S_32bit_inv_program);
	pio_sm_config sm_config = I2S_32bit_program_get_default_config(offset);

	pio_gpio_init(pio, data_pin);
	pio_gpio_init(pio, sideset_base);
	pio_gpio_init(pio, sideset_base + 1);

	pio_sm_set_consecutive_pindirs(pio, sm, data_pin, 1, true);
	pio_sm_set_consecutive_pindirs(pio, sm, sideset_base, 2, true);
	sm_config_set_fifo_join(&sm_config, PIO_FIFO_JOIN_TX); // RX FIFOを無効にして2倍のTX FIFOを使用する

	sm_config_set_out_pins(&sm_config, data_pin, 1);
	sm_config_set_sideset_pins(&sm_config, sideset_base);
	sm_config_set_out_shift(&sm_config, false, true, 32);
	apply_i2s_clkdiv(&sm_config, freq);

	pio_sm_init(pio, sm, offset, &sm_config);
	pio_sm_set_enabled(pio, sm, true);

	*sm_config_out = sm_config;
	*offset_out = offset;
}

// サンプルレート変更時に、PIOの分周率を再設定する
void I2S_freq_init(PIO pio, uint sm, pio_sm_config *sm_config, uint offset)
{
	pio_sm_set_enabled(pio, sm, false);

	apply_i2s_clkdiv(sm_config, audio_state.freq);
	pio_sm_init(pio, sm, offset, sm_config);
}

static void I2S_MCLK_apply_clkdiv(pio_sm_config *sm_config, const pio_sm_config *i2s_sm_config, uint32_t mclk_multiple)
{
	uint32_t clkdiv = i2s_sm_config->clkdiv;
	uint32_t integer = (clkdiv & PIO_SM0_CLKDIV_INT_BITS) >> PIO_SM0_CLKDIV_INT_LSB;
	uint32_t fraction = (clkdiv & PIO_SM0_CLKDIV_FRAC_BITS) >> PIO_SM0_CLKDIV_FRAC_LSB;
	if (fraction == 0u && mclk_multiple == 64u)
	{
		sm_config_set_clkdiv_int_frac(sm_config, (uint16_t)integer, 0u);
		return;
	}

	float i2s_div = (float)integer + ((float)fraction / 256.0f);
	sm_config_set_clkdiv(sm_config, i2s_div * 64.0f / (float)mclk_multiple);
}

void I2S_MCLK_program_init(PIO pio, uint sm, uint pin, const pio_sm_config *i2s_sm_config, uint32_t mclk_multiple, pio_sm_config *sm_config_out)
{
	uint offset = pio_add_program(pio, &audio_i2s_mclk_program);
	mclk_program_offset = offset;
	pio_sm_config sm_config = audio_i2s_mclk_program_get_default_config(offset);

	pio_gpio_init(pio, pin);
	pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);
	sm_config_set_set_pins(&sm_config, pin, 1);
	I2S_MCLK_apply_clkdiv(&sm_config, i2s_sm_config, mclk_multiple);
	pio_sm_init(pio, sm, offset, &sm_config);

	*sm_config_out = sm_config;
}

void I2S_MCLK_freq_init(PIO pio, uint sm, pio_sm_config *sm_config, const pio_sm_config *i2s_sm_config, uint32_t mclk_multiple)
{
	pio_sm_set_enabled(pio, sm, false);
	I2S_MCLK_apply_clkdiv(sm_config, i2s_sm_config, mclk_multiple);
	pio_sm_init(pio, sm, mclk_program_offset, sm_config);
}