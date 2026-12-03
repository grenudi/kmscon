#include <assert.h>
#include <stdlib.h>

#include "video/drm_shared_internal.h"
#include "video/panel.h"

/* Google Pixel 2 (walleye): 1080x1920, 62x110 mm declared by its panel driver (kmscon#650) */
static void test_phone(void)
{
	assert(panel_scale(1920, 62, 110, 1080, 1920) == 3);
	/* rotated by the terminal, the panel is the same */
	assert(panel_scale(1920, 62, 110, 1920, 1080) == 3);
}

/* Screens that are not dense keep the scale 1, so the pixel rule is the only one */
static void test_not_dense(void)
{
	/* 14" laptop, 1920x1080 on 309x174 mm: 158 dpi */
	assert(panel_scale(1080, 309, 174, 1920, 1080) == 1);
	/* 27" 4K monitor, 3840x2160 on 597x336 mm: 163 dpi */
	assert(panel_scale(2160, 597, 336, 3840, 2160) == 1);
}

static void test_dense(void)
{
	/* 13" 2560x1600 on 286x179 mm: 227 dpi */
	assert(panel_scale(1600, 286, 179, 2560, 1600) == 2);
	/* 720x1280 on 60x106 mm: 307 dpi */
	assert(panel_scale(1280, 60, 106, 720, 1280) == 2);
}

/* The scale is capped to keep 360x540 logical pixels */
static void test_cap(void)
{
	/* 720x1280 on 50x89 mm: 366 dpi would give 3, but 720/3 < 360 */
	assert(panel_scale(1280, 50, 89, 720, 1280) == 2);
	/* the pixels in use are what counts, not the native ones */
	assert(panel_scale(1920, 62, 110, 540, 960) == 1);
	/* nothing known about the pixels in use */
	assert(panel_scale(1920, 62, 110, 0, 0) == 1);
}

/* An aspect ratio in place of the physical size is ignored, in both orientations */
static void test_aspect_ratio(void)
{
	static const unsigned int ratios[][2] = {
		{16, 9}, {16, 10}, {160, 90}, {160, 100}, {1600, 900}, {1600, 1000},
	};
	unsigned int i;

	for (i = 0; i < sizeof(ratios) / sizeof(ratios[0]); i++) {
		assert(panel_size_is_aspect_ratio(ratios[i][0], ratios[i][1]));
		assert(panel_size_is_aspect_ratio(ratios[i][1], ratios[i][0]));
		assert(panel_scale(1920, ratios[i][1], ratios[i][0], 1080, 1920) == 1);
		assert(panel_scale(1920, ratios[i][0], ratios[i][1], 1080, 1920) == 1);
	}
	assert(!panel_size_is_aspect_ratio(62, 110));
	assert(!panel_size_is_aspect_ratio(309, 174));
}

static void test_unknown_size(void)
{
	assert(panel_scale(1920, 0, 0, 1080, 1920) == 1);
	assert(panel_scale(1920, 62, 0, 1080, 1920) == 1);
	assert(panel_scale(1920, 0, 110, 1080, 1920) == 1);
	assert(panel_scale(0, 62, 110, 1080, 1920) == 1);
}

/* Only the connectors of built-in panels have their physical size used */
static void test_connector(void)
{
	assert(drm_connector_is_builtin(DRM_MODE_CONNECTOR_DSI));
	assert(drm_connector_is_builtin(DRM_MODE_CONNECTOR_eDP));
	assert(drm_connector_is_builtin(DRM_MODE_CONNECTOR_LVDS));
	assert(drm_connector_is_builtin(DRM_MODE_CONNECTOR_DPI));

	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_HDMIA));
	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_HDMIB));
	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_DisplayPort));
	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_VGA));
	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_DVID));
	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_VIRTUAL));
	assert(!drm_connector_is_builtin(DRM_MODE_CONNECTOR_Unknown));
}

int main(void)
{
	test_phone();
	test_not_dense();
	test_dense();
	test_cap();
	test_aspect_ratio();
	test_unknown_size();
	test_connector();
	return EXIT_SUCCESS;
}
