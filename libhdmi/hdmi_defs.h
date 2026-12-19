#ifndef __HDMI_DEFS_H
#define __HDMI_DEFS_H

#include "pico/stdlib.h"

typedef struct  __attribute__((aligned(4))) hdmi_definition_s {
	bool h_sync_polarity;
	bool v_sync_polarity;

	uint16_t h_front_porch;
	uint16_t h_sync_width;
	uint16_t h_back_porch;
	uint16_t h_active_pixels;

	uint16_t v_front_porch;
	uint16_t v_sync_width;
	uint16_t v_back_porch;
	uint16_t v_active_lines;

    uint16_t v_total_lines;

	uint32_t bit_clk_khz;
	uint32_t clock_divisor;

	bool dvi_only;
	bool di_hsync_active;

	uint16_t cea_vic;
	uint16_t sync_after_di;
} hdmi_definition;  // 34 bytes long - rounded to 36 (divisible by 4)

typedef struct  __attribute__((aligned(4))) screen_definition_s {
    uint16_t bitplanes;
    uint16_t fb_width;
    uint16_t fb_height;
    uint16_t padding;
    uint32_t* bp0;
    uint32_t* bp1;
    uint32_t* bp2;
    uint32_t* bp3;
    uint32_t* bp4;
    uint32_t* bp5;

    uint16_t* palette;

    hdmi_definition* hdmi_def;
} screen_definition;  // 40 bytes long

extern hdmi_definition hdmi_timing_640x480p_60hz;
extern hdmi_definition hdmi_timing_640x480p_60hz_2;
extern hdmi_definition hdmi_timing_800x600p_60hz;
extern hdmi_definition hdmi_timing_800x480p_60hz;
extern hdmi_definition hdmi_timing_800x600p_reduced_60hz;
extern hdmi_definition hdmi_timing_960x540p_60hz;
extern hdmi_definition hdmi_timing_1024x600p_26hz;

#endif
