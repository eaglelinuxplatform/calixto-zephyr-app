/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */


#include <string.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>


#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/audio/codec.h>
#include <zephyr/drivers/i2s.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/printk.h>
// #include <audio/tlv320aic3106.h>

/* Provided by the codec driver (tlv320aic3106.c) */
int tlv320aic3106_start_input(const struct device *dev);
int tlv320aic3106_set_input_gain(const struct device *dev, int gain_half_db);

/* ---- Debug switches ------------------------------------------------ */
/* 1: ignore the ADC and play a 1 kHz tone. Tests clocks + DAC + J17 only. */
#define TEST_TONE           0
/* 1: print RX peak level of each channel once per second. */
#define PRINT_LEVELS        1
/* 1: copy the left channel to both outputs (mono mic on MIC3L only). */
#define LEFT_TO_BOTH        1


#define SAMPLE_FREQUENCY    16000
#define CODEC_MCLK_HZ       (768 * SAMPLE_FREQUENCY)


#define CODEC_NODE          DT_NODELABEL(tlv320aic3106)
#define I2S_NODE            DT_NODELABEL(sai1)


#define SAMPLE_BIT_WIDTH    16
#define NUMBER_OF_CHANNELS  2
#define BYTES_PER_SAMPLE    sizeof(int16_t)


#define SAMPLES_PER_BLOCK   ((SAMPLE_FREQUENCY / 10) * NUMBER_OF_CHANNELS)
#define BLOCK_SIZE          (BYTES_PER_SAMPLE * SAMPLES_PER_BLOCK)
#define BLOCKS_PER_SECOND   10
#define BLOCK_COUNT         16
#define TX_PREFILL_BLOCKS   4
#define SETTLE_BLOCKS       5
#define TIMEOUT             1000


#define OUTPUT_VOLUME_DB    0
#define INPUT_GAIN_HALF_DB  0   /* 20 dB; units are 0.5 dB, max 119 */


static char __nocache __aligned(32)
	slab_buffer[BLOCK_COUNT * BLOCK_SIZE];


static struct k_mem_slab mem_slab;
static atomic_t codec_state;


/* Provided by the codec driver */
int tlv320aic3106_start_input(const struct device *dev);


static bool init_codec(const struct i2s_config *i2s)
{
	const struct device *codec = DEVICE_DT_GET(CODEC_NODE);


	struct audio_codec_cfg cfg = {
		.mclk_freq = CODEC_MCLK_HZ,
		.dai_type = AUDIO_DAI_TYPE_I2S,
		.dai_cfg.i2s = *i2s,
	};


	if (!device_is_ready(codec)) {
		printk("Codec is not ready\n");
		return false;
	}


	if (audio_codec_configure(codec, &cfg) < 0) {
		printk("Codec configuration failed\n");
		return false;
	}


	return true;
}


static bool start_codec(void)
{
	const struct device *codec = DEVICE_DT_GET(CODEC_NODE);
	int ret;


	ret = audio_codec_set_property(
		codec, AUDIO_PROPERTY_OUTPUT_VOLUME, AUDIO_CHANNEL_ALL,
		(audio_property_value_t){ .vol = OUTPUT_VOLUME_DB });
	if (ret < 0) {
		printk("Codec volume configuration failed: %d\n", ret);
		return false;
	}


	ret = audio_codec_set_property(
		codec, AUDIO_PROPERTY_OUTPUT_MUTE, AUDIO_CHANNEL_ALL,
		(audio_property_value_t){ .mute = true });
	if (ret < 0) {
		printk("Codec mute failed: %d\n", ret);
		return false;
	}


	audio_codec_start_output(codec);


	ret = tlv320aic3106_start_input(codec);
	if (ret < 0) {
		printk("Codec input start failed: %d\n", ret);
		return false;
	}


	ret = tlv320aic3106_set_input_gain(codec, INPUT_GAIN_HALF_DB);
	if (ret < 0) {
		printk("Codec input gain failed: %d\n", ret);
		return false;
	}


	return true;
}


static void codec_start_work_fn(struct k_work *work)
{
	ARG_UNUSED(work);
	atomic_set(&codec_state, start_codec() ? 1 : -1);
}


static K_WORK_DEFINE(codec_start_work, codec_start_work_fn);


static void unmute_codec(void)
{
	const struct device *codec = DEVICE_DT_GET(CODEC_NODE);


	int ret = audio_codec_set_property(
		codec, AUDIO_PROPERTY_OUTPUT_MUTE, AUDIO_CHANNEL_ALL,
		(audio_property_value_t){ .mute = false });


	if (ret < 0) {
		printk("Codec unmute failed: %d\n", ret);
	}
}


static bool configure_i2s(const struct device *i2s_dev,
			  const struct i2s_config *config)
{
	int ret;


	ret = i2s_configure(i2s_dev, I2S_DIR_RX, config);
	if (ret < 0) {
		printk("I2S RX configuration failed: %d\n", ret);
		return false;
	}


	ret = i2s_configure(i2s_dev, I2S_DIR_TX, config);
	if (ret < 0) {
		printk("I2S TX configuration failed: %d\n", ret);
		return false;
	}


	return true;
}


static bool prepare_tx(const struct device *i2s_dev)
{
	for (int i = 0; i < TX_PREFILL_BLOCKS; i++) {
		void *block;


		if (k_mem_slab_alloc(&mem_slab, &block, K_NO_WAIT) < 0) {
			printk("TX buffer allocation failed\n");
			return false;
		}


		memset(block, 0, BLOCK_SIZE);


		if (i2s_write(i2s_dev, block, BLOCK_SIZE) < 0) {
			k_mem_slab_free(&mem_slab, block);
			printk("Initial I2S TX write failed\n");
			return false;
		}
	}


	return true;
}


static bool start_i2s(const struct device *i2s_dev)
{
	int ret = i2s_trigger(i2s_dev, I2S_DIR_BOTH, I2S_TRIGGER_START);


	if (ret == -ENOSYS) {
		ret = i2s_trigger(i2s_dev, I2S_DIR_RX, I2S_TRIGGER_START);
		if (ret < 0) {
			printk("I2S RX start failed: %d\n", ret);
			return false;
		}


		ret = i2s_trigger(i2s_dev, I2S_DIR_TX, I2S_TRIGGER_START);
	}


	if (ret < 0) {
		printk("I2S start failed: %d\n", ret);
		return false;
	}


	return true;
}


#if PRINT_LEVELS
static void measure_peaks(const int16_t *s, uint32_t bytes,
			  int *peak_l, int *peak_r)
{
	uint32_t frames = bytes / (NUMBER_OF_CHANNELS * BYTES_PER_SAMPLE);


	for (uint32_t i = 0; i < frames; i++) {
		int l = abs(s[2 * i]);
		int r = abs(s[2 * i + 1]);


		if (l > *peak_l) {
			*peak_l = l;
		}
		if (r > *peak_r) {
			*peak_r = r;
		}
	}
}
#endif


#if TEST_TONE
/* 1 kHz at 16 kHz sample rate = 16 samples per period */
static void fill_tone(int16_t *s, uint32_t bytes)
{
	static const int16_t tone[16] = {
		0, 3062, 5657, 7391, 8000, 7391, 5657, 3062,
		0, -3062, -5657, -7391, -8000, -7391, -5657, -3062
	};
	static uint32_t phase;
	uint32_t frames = bytes / (NUMBER_OF_CHANNELS * BYTES_PER_SAMPLE);


	for (uint32_t i = 0; i < frames; i++) {
		s[2 * i] = tone[phase];
		s[2 * i + 1] = tone[phase];
		phase = (phase + 1) & 15;
	}
}
#endif


#if LEFT_TO_BOTH
static void left_to_both(int16_t *s, uint32_t bytes)
{
	uint32_t frames = bytes / (NUMBER_OF_CHANNELS * BYTES_PER_SAMPLE);


	for (uint32_t i = 0; i < frames; i++) {
		s[2 * i + 1] = s[2 * i];
	}
}
#endif


int main(void)
{
	const struct device *i2s_dev = DEVICE_DT_GET(I2S_NODE);


	struct i2s_config config = {
		.word_size = SAMPLE_BIT_WIDTH,
		.channels = NUMBER_OF_CHANNELS,
		.format = I2S_FMT_DATA_FORMAT_I2S,
		.options = I2S_OPT_BIT_CLK_CONT |
			   I2S_OPT_FRAME_CLK_MASTER,
		.frame_clk_freq = SAMPLE_FREQUENCY,
		.mem_slab = &mem_slab,
		.block_size = BLOCK_SIZE,
		.timeout = TIMEOUT,
	};


	printk("I2S audio passthrough test\n");


	if (k_mem_slab_init(&mem_slab, slab_buffer, BLOCK_SIZE,
			    BLOCK_COUNT) < 0) {
		printk("Slab initialization failed\n");
		return 0;
	}


	if (!device_is_ready(i2s_dev)) {
		printk("SAI1 is not ready\n");
		return 0;
	}


	if (!configure_i2s(i2s_dev, &config) ||
	    !init_codec(&config) ||
	    !prepare_tx(i2s_dev) ||
	    !start_i2s(i2s_dev)) {
		return 0;
	}


	k_work_submit(&codec_start_work);


	printk("I2S audio passthrough started%s\n",
	       TEST_TONE ? " (TONE TEST)" : "");


	int settle = SETTLE_BLOCKS;
#if PRINT_LEVELS
	int peak_l = 0, peak_r = 0, count = 0;
#endif


	while (1) {
		void *block;
		size_t block_size;
		int ret;


		ret = i2s_read(i2s_dev, &block, &block_size);
		if (ret < 0) {
			printk("I2S read failed: %d\n", ret);
			break;
		}


		int state = atomic_get(&codec_state);


		if (state < 0) {
			printk("Codec startup failed\n");
			k_mem_slab_free(&mem_slab, block);
			break;
		}


#if PRINT_LEVELS
		measure_peaks(block, block_size, &peak_l, &peak_r);
		if (++count >= BLOCKS_PER_SECOND) {
			printk("RX peak L=%d R=%d (codec_state=%d)\n",
			       peak_l, peak_r, state);
			peak_l = peak_r = count = 0;
		}
#endif


#if TEST_TONE
		fill_tone(block, block_size);
#elif LEFT_TO_BOTH
		left_to_both(block, block_size);
#endif


		if (settle > 0) {
			/* Keep the output silent until the codec is up */
			memset(block, 0, block_size);


			if (state == 1 && --settle == 0) {
				unmute_codec();
			}
		}


		ret = i2s_write(i2s_dev, block, block_size);
		if (ret < 0) {
			printk("I2S write failed: %d\n", ret);
			k_mem_slab_free(&mem_slab, block);
			break;
		}
	}


	i2s_trigger(i2s_dev, I2S_DIR_BOTH, I2S_TRIGGER_DROP);


	return 0;
}