/*
 * Copyright (c) 2019 Linaro Limited
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>

#include <zephyr/drivers/display.h>
#include <zephyr/drivers/video.h>
#include <zephyr/sys/util.h>
#define LOG_LEVEL CONFIG_LOG_DEFAULT_LEVEL
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(main);

#define VIDEO_DEV_SW "VIDEO_SW_GENERATOR"


#define TEST_PIXFMT VIDEO_PIX_FMT_XRGB32
#define TEST_BPP    4
#define TEST_WIDTH  640
#define TEST_HEIGHT 480

#if DT_HAS_CHOSEN(zephyr_display)
static inline int display_setup(const struct device *const display_dev, const uint32_t pixfmt)
{
	struct display_capabilities capabilities;
	int ret = 0;

	if (!device_is_ready(display_dev)) {
		LOG_ERR("Device %s not found", display_dev->name);
		return -ENODEV;
	}

	printk("\nDisplay device: %s\n", display_dev->name);

	display_get_capabilities(display_dev, &capabilities);

	printk("- Capabilities:\n");
	printk("  x_resolution = %u, y_resolution = %u, supported_pixel_formats = %u\n"
	       "  current_pixel_format = %u, current_orientation = %u\n\n",
	       capabilities.x_resolution, capabilities.y_resolution,
	       capabilities.supported_pixel_formats, capabilities.current_pixel_format,
	       capabilities.current_orientation);

	/* Set display pixel format to match the one in use by the camera */
	switch (pixfmt) {
	case VIDEO_PIX_FMT_RGB565:
		ret = display_set_pixel_format(display_dev, PIXEL_FORMAT_BGR_565);
		break;
	case VIDEO_PIX_FMT_XRGB32:
		ret = display_set_pixel_format(display_dev, PIXEL_FORMAT_ARGB_8888);
		break;
	default:
		return -ENOTSUP;
	}

	if (ret) {
		LOG_ERR("Unable to set display format");
		return ret;
	}

	return display_blanking_off(display_dev);
}

#define LCD_NODE       DT_NODELABEL(lcdif)
#define LCD_WIDTH      DT_PROP(LCD_NODE, width)
#define LCD_HEIGHT     DT_PROP(LCD_NODE, height)

static inline void video_display_frame(
    const struct device *const display_dev,
    const struct video_buffer *const vbuf,
    const struct video_format fmt)
{
    struct display_buffer_descriptor buf_desc;

    const uint32_t bpp = TEST_BPP;

    /* Read LCD dimensions from devicetree */
    const uint32_t lcd_width = LCD_WIDTH;
    const uint32_t lcd_height = LCD_HEIGHT;

    /* Select the portion of the frame that fits the LCD */
    uint32_t width = MIN(fmt.width, lcd_width);
    uint32_t height = MIN(fmt.height, lcd_height);

    /* Center crop in the camera buffer */
    uint32_t src_x = (fmt.width - width) / 2;
    uint32_t src_y = (fmt.height - height) / 2;

    /* Center the cropped frame on the LCD */
    uint32_t dst_x = (lcd_width - width) / 2;
    uint32_t dst_y = (lcd_height - height) / 2;

    const uint8_t *src = (const uint8_t *)vbuf->buffer +
                         (src_y * fmt.pitch) +
                         (src_x * bpp);

    buf_desc.width = width;
    buf_desc.height = height;
    buf_desc.pitch = fmt.pitch / bpp;
    buf_desc.buf_size = ((height - 1) * fmt.pitch) +
                        (width * bpp);

    int ret = display_write(display_dev, dst_x, dst_y,
                            &buf_desc, src);

    if (ret != 0) {
        LOG_ERR("Display write failed: %d", ret);
    }
}

#endif

int main(void)
{
	struct video_buffer *buffers[2], *vbuf;
	struct video_format fmt;
	struct video_caps caps;
	unsigned int frame = 0;
	size_t bsize;
	int i = 0;
	int err;

#if DT_HAS_CHOSEN(zephyr_camera)
	const struct device *const video_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_camera));

	if (!device_is_ready(video_dev)) {
		LOG_ERR("%s: video device is not ready", video_dev->name);
		return 0;
	}
#else
	const struct device *const video_dev = device_get_binding(VIDEO_DEV_SW);

	if (video_dev == NULL) {
		LOG_ERR("%s: video device not found or failed to initialized", VIDEO_DEV_SW);
		return 0;
	}
#endif

	printk("Video device: %s\n", video_dev->name);

	/* Get capabilities */
	if (video_get_caps(video_dev, VIDEO_EP_OUT, &caps)) {
		LOG_ERR("Unable to retrieve video capabilities");
		return 0;
	}

	printk("- Capabilities:\n");
	while (caps.format_caps[i].pixelformat) {
		const struct video_format_cap *fcap = &caps.format_caps[i];
		/* fourcc to string */
		printk("  %c%c%c%c width [%u; %u; %u] height [%u; %u; %u]\n",
		       (char)fcap->pixelformat, (char)(fcap->pixelformat >> 8),
		       (char)(fcap->pixelformat >> 16), (char)(fcap->pixelformat >> 24),
		       fcap->width_min, fcap->width_max, fcap->width_step, fcap->height_min,
		       fcap->height_max, fcap->height_step);
		i++;
	}

	/* Explicitly configure a format the CSI pipeline supports */
	fmt.pixelformat = TEST_PIXFMT;
	fmt.width = TEST_WIDTH;
	fmt.height = TEST_HEIGHT;
	fmt.pitch = TEST_WIDTH * TEST_BPP;

	err = video_set_format(video_dev, VIDEO_EP_OUT, &fmt);
	if (err != 0) {
		LOG_ERR("Unable to set video format %ux%u - %d", fmt.width, fmt.height, err);
		return 0;
	}

	/* Read back what the pipeline actually applied */
	err = video_get_format(video_dev, VIDEO_EP_OUT, &fmt);
	if (err != 0) {
		LOG_ERR("Unable to retrieve video format - %d", err);
		return 0;
	}

	printk("- Active format: %c%c%c%c %ux%u pitch %u\n", (char)fmt.pixelformat,
	       (char)(fmt.pixelformat >> 8), (char)(fmt.pixelformat >> 16),
	       (char)(fmt.pixelformat >> 24), fmt.width, fmt.height, fmt.pitch);

#if DT_HAS_CHOSEN(zephyr_display)
	const struct device *const display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

	if (!device_is_ready(display_dev)) {
		LOG_ERR("%s: display device not ready.", display_dev->name);
		return 0;
	}

	err = display_setup(display_dev, fmt.pixelformat);
	if (err) {
		LOG_WRN("Unable to set up display (%d), continuing without it", err);
	}
#endif

	/* Size to allocate for each buffer */
	bsize = fmt.pitch * fmt.height;

	/* Alloc video buffers and enqueue for capture */
	for (i = 0; i < ARRAY_SIZE(buffers); i++) {
		/*
		 * For some hardwares, such as the PxP used on i.MX RT1170 to do image rotation,
		 * buffer alignment is needed in order to achieve the best performance
		 */
		buffers[i] = video_buffer_aligned_alloc(bsize, CONFIG_VIDEO_BUFFER_POOL_ALIGN);
		if (buffers[i] == NULL) {
			LOG_ERR("Unable to alloc video buffer");
			return 0;
		}

		video_enqueue(video_dev, VIDEO_EP_OUT, buffers[i]);
	}

	/* Start video capture */
	if (video_stream_start(video_dev)) {
		LOG_ERR("Unable to start capture (interface)");
		return 0;
	}

	printk("Capture started\n");

	/* Grab video frames */
	while (1) {
		err = video_dequeue(video_dev, VIDEO_EP_OUT, &vbuf, K_SECONDS(2));
		if (err) {
			LOG_ERR("Unable to dequeue video buf");
			 continue;
		}

		printk("Got frame %u! size: %u; timestamp %u ms\n", frame++, vbuf->bytesused,
		       vbuf->timestamp);

		if (vbuf->bytesused >= 16) {
			const uint32_t *w = (const uint32_t *)vbuf->buffer;

			printk("  data: %08x %08x %08x %08x\n", w[0], w[1], w[2], w[3]);
		}

#if DT_HAS_CHOSEN(zephyr_display)
		video_display_frame(display_dev, vbuf, fmt);
#endif

		err = video_enqueue(video_dev, VIDEO_EP_OUT, vbuf);
		if (err) {
			LOG_ERR("Unable to requeue video buf");
			return 0;
		}
	}
}