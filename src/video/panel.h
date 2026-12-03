/*
 * kmscon - Display scale from the panel's physical size
 *
 * Copyright (c) 2026 kmscon contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files
 * (the "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

/*
 * The automatic font size looks at pixels only, which is too small on a dense
 * panel such as a phone's. This computes an integer scale from the panel's
 * physical size, the same way as phoc_utils_compute_scale() in phoc:
 *
 *   dpi   = height_px * 25.4 / height_mm
 *   scale = ceil(dpi / 180), at least 1, and at most what leaves the screen
 *           360x540 logical pixels.
 *
 * Physical sizes some vendors fill in with an aspect ratio are ignored.
 */

#ifndef VIDEO_PANEL_H
#define VIDEO_PANEL_H

#include <stdbool.h>
#include <stdint.h>

#define PANEL_DPI_PER_SCALE 180
#define PANEL_MIN_LOGICAL_WIDTH 360
#define PANEL_MIN_LOGICAL_HEIGHT 540

/* True if the size in mm is really an aspect ratio, in either orientation */
static inline bool panel_size_is_aspect_ratio(unsigned int mm_width, unsigned int mm_height)
{
	static const unsigned int ratios[][2] = {
		{16, 9}, {16, 10}, {160, 90}, {160, 100}, {1600, 900}, {1600, 1000},
	};
	unsigned int i;

	for (i = 0; i < sizeof(ratios) / sizeof(ratios[0]); i++) {
		if ((mm_width == ratios[i][0] && mm_height == ratios[i][1]) ||
		    (mm_width == ratios[i][1] && mm_height == ratios[i][0]))
			return true;
	}
	return false;
}

/*
 * native_height and mm_height are the panel's, in the same orientation. width
 * and height are the pixels used now, in any orientation. Returns 1 when the
 * physical size is unknown or not to be trusted.
 */
static inline unsigned int panel_scale(unsigned int native_height, unsigned int mm_width,
				       unsigned int mm_height, unsigned int width,
				       unsigned int height)
{
	unsigned int short_side = width < height ? width : height;
	unsigned int long_side = width < height ? height : width;
	unsigned int scale, cap;
	uint64_t num;

	if (!native_height || !mm_width || !mm_height)
		return 1;
	if (panel_size_is_aspect_ratio(mm_width, mm_height))
		return 1;

	/* ceil(dpi / 180) = ceil(height_px * 254 / (height_mm * 10 * 180)) */
	num = (uint64_t)native_height * 254;
	scale = (num + (uint64_t)mm_height * 10 * PANEL_DPI_PER_SCALE - 1) /
		((uint64_t)mm_height * 10 * PANEL_DPI_PER_SCALE);

	cap = short_side / PANEL_MIN_LOGICAL_WIDTH;
	if (long_side / PANEL_MIN_LOGICAL_HEIGHT < cap)
		cap = long_side / PANEL_MIN_LOGICAL_HEIGHT;

	if (scale > cap)
		scale = cap;
	return scale < 1 ? 1 : scale;
}

#endif /* VIDEO_PANEL_H */
