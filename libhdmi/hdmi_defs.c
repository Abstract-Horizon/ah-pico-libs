#include "hdmi_defs.h"

// #define W_GUARDBAND 2
// #define W_PREAMBLE 8
// #define W_DATA_PACKET 32
// #define W_DATA_ISLAND (W_GUARDBAND + W_DATA_PACKET + W_GUARDBAND) = 36

#define ALIGNED __attribute__((aligned(4)))

// VGA -- we do this mode properly, with a pretty comfortable clk_sys (252 MHz)
hdmi_definition ALIGNED hdmi_timing_640x480p_60hz = {
    .h_sync_polarity   = false,
    .h_front_porch     = 16,
    .h_sync_width      = 64,
    .h_back_porch      = 120,
    .h_active_pixels   = 640,

    .v_sync_polarity   = false,
    .v_front_porch     = 1,
    .v_sync_width      = 3,
    .v_back_porch      = 16,
    .v_active_lines    = 480,

    // .v_total_lines     = .v_front_porch + .v_sync_width + .v_back_porch + .v_active_lines,
    // .v_total_lines     = .1 + .3 + .16 + .480,

    .bit_clk_khz       = 372000,
    .clock_divisor     = 3,

    .dvi_only          = false,
    .cea_vic           = 0,

    // if MODE_H_SYNC_WIDTH >= (W_PREAMBLE + W_DATA_ISLAND) (42)
    //     DI_IN_HSYNC 1
    //     DI_HSYNC_ACTIVE true
    //     SYNC_AFTER_DI (MODE_H_SYNC_WIDTH - W_PREAMBLE - W_DATA_ISLAND)
    // else
    //     DI_IN_HSYNC 0
    //     DI_HSYNC_ACTIVE false
    .di_hsync_active   = false,
    .sync_after_di     = 0
};


hdmi_definition ALIGNED hdmi_timing_640x480p_60hz_2 = {
    .h_sync_polarity   = false,
    .h_front_porch     = 16,
    .h_sync_width      = 96,
    .h_back_porch      = 48,
    .h_active_pixels   = 640,

    .v_sync_polarity   = false,
    .v_front_porch     = 10,
    .v_sync_width      = 2,
    .v_back_porch      = 33,
    .v_active_lines    = 480,

    .bit_clk_khz       = 252000,
    .clock_divisor     = 1,

    .dvi_only          = true,
    .cea_vic           = 1,

    .di_hsync_active   = false,
    .sync_after_di     = 0
};


hdmi_definition ALIGNED hdmi_timing_800x600p_60hz = {
    .h_sync_polarity   = false,
    .h_front_porch     = 44,
    .h_sync_width      = 128,
    .h_back_porch      = 88,
    .h_active_pixels   = 800,

    .v_sync_polarity   = false,
    .v_front_porch     = 1,
    .v_sync_width      = 4,
    .v_back_porch      = 23,
    .v_active_lines    = 600,

    .bit_clk_khz       = 400000,
    .clock_divisor     = 1,

    .dvi_only          = true,
    .cea_vic           = 0,

    .di_hsync_active   = false,
    .sync_after_di     = 0
};


hdmi_definition ALIGNED hdmi_timing_800x480p_60hz = {
    .h_sync_polarity   = false,
    .h_front_porch     = 24,
    .h_sync_width      = 72,
    .h_back_porch      = 96,
    .h_active_pixels   = 800,

    .v_sync_polarity   = true,
    .v_front_porch     = 3,
    .v_sync_width      = 10,
    .v_back_porch      = 7,
    .v_active_lines    = 480,

    .bit_clk_khz       = 295200,
    .clock_divisor     = 1,

    .dvi_only          = true,
    .cea_vic           = 0,

    .di_hsync_active   = false,
    .sync_after_di     = 0
};


hdmi_definition ALIGNED hdmi_timing_800x600p_reduced_60hz = {
    .h_sync_polarity   = true,
    .h_front_porch     = 48,
    .h_sync_width      = 32,
    .h_back_porch      = 80,
    .h_active_pixels   = 800,

    .v_sync_polarity   = false,
    .v_front_porch     = 3,
    .v_sync_width      = 4,
    .v_back_porch      = 11,
    .v_active_lines    = 600,

    .bit_clk_khz       = 354000,
    .clock_divisor     = 1,

    .dvi_only          = true,
    .cea_vic           = 0,

    .di_hsync_active   = false,
    .sync_after_di     = 0
};


hdmi_definition ALIGNED hdmi_timing_960x540p_60hz = {
    .h_sync_polarity   = true,
    .h_front_porch     = 16,
    .h_sync_width      = 32,
    .h_back_porch      = 96,
    .h_active_pixels   = 960,

    .v_sync_polarity   = true,
    .v_front_porch     = 2,
    .v_sync_width      = 6,
    .v_back_porch      = 15,
    .v_active_lines    = 540,

    .bit_clk_khz       = 372000,
    .clock_divisor     = 3,

    .dvi_only          = true,
    .cea_vic           = 0,

    .di_hsync_active   = false,
    .sync_after_di     = 0
};


hdmi_definition ALIGNED hdmi_timing_1024x600p_26hz = {
    .h_sync_polarity   = false,
    .h_front_porch     = 40,
    .h_sync_width      = 40,
    .h_back_porch      = 40,
    .h_active_pixels   = 1024,

    .v_sync_polarity   = false,
    .v_front_porch     = 4,
    .v_sync_width      = 4,
    .v_back_porch      = 10,
    .v_active_lines    = 600,

    // .v_total_lines     = .v_front_porch + .v_sync_width + .v_back_porch + .v_active_lines,
    // .v_total_lines     = .1 + .3 + .16 + .480,

    .bit_clk_khz       = 372000,
    .clock_divisor     = 4,

    .dvi_only          = true,
    .cea_vic           = 0,

    .di_hsync_active   = false,
    .sync_after_di     = 0
};
