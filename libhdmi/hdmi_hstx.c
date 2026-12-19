

// This file is combination of files from pico-examples and pico-hdmi:
// https://github.com/raspberrypi/pico-examples/blob/master/hstx/dvi_out_hstx_encoder/dvi_out_hstx_encoder.c
// and
// https://github.com/fliperama86/pico_hdmi/blob/main/src/video_output.c

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/structs/bus_ctrl.h"
#include "hardware/structs/hstx_ctrl.h"
#include "hardware/structs/hstx_fifo.h"
#include "hardware/structs/xip_ctrl.h"
#include "hardware/structs/sio.h"
#include "hardware/vreg.h"
#include "pico/multicore.h"
#include "pico/sem.h"
#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include <string.h>

#include "hdmi_hstx.h"
#include "hstx_data_island_queue.h"

#define ALIGNED __attribute__((aligned(4)))

// ----------------------------------------------------------------------------
// DVI constants

#define TMDS_CTRL_00 0x354u
#define TMDS_CTRL_01 0x0abu
#define TMDS_CTRL_10 0x154u
#define TMDS_CTRL_11 0x2abu

#define SYNC_V0_H0 (TMDS_CTRL_00 | (TMDS_CTRL_00 << 10) | (TMDS_CTRL_00 << 20))
#define SYNC_V0_H1 (TMDS_CTRL_01 | (TMDS_CTRL_00 << 10) | (TMDS_CTRL_00 << 20))
#define SYNC_V1_H0 (TMDS_CTRL_10 | (TMDS_CTRL_00 << 10) | (TMDS_CTRL_00 << 20))
#define SYNC_V1_H1 (TMDS_CTRL_11 | (TMDS_CTRL_00 << 10) | (TMDS_CTRL_00 << 20))

uint16_t ALIGNED *scan_line_double_buffer[2] = {0, 0};

#define HSTX_CMD_RAW         (0x0u << 12)
#define HSTX_CMD_RAW_REPEAT  (0x1u << 12)
#define HSTX_CMD_TMDS        (0x2u << 12)
#define HSTX_CMD_TMDS_REPEAT (0x3u << 12)
#define HSTX_CMD_NOP         (0xfu << 12)

// Map semantic pulse state to the actual wire levels. CVT reduced blanking
// uses mixed polarity (H positive, V negative), unlike the CTA modes here.
#define TMDS_CTRL_SYMBOL(v, h) ((v) ? ((h) ? TMDS_CTRL_11 : TMDS_CTRL_10) : ((h) ? TMDS_CTRL_01 : TMDS_CTRL_00))
// #define _TMDS_VON_HON TMDS_CTRL_SYMBOL(MODE_V_SYNC_POLARITY, MODE_H_SYNC_POLARITY)
// #define _TMDS_VON_HOFF TMDS_CTRL_SYMBOL(MODE_V_SYNC_POLARITY, !MODE_H_SYNC_POLARITY)
// #define _TMDS_VOFF_HON TMDS_CTRL_SYMBOL(!MODE_V_SYNC_POLARITY, MODE_H_SYNC_POLARITY)
// #define _TMDS_VOFF_HOFF TMDS_CTRL_SYMBOL(!MODE_V_SYNC_POLARITY, !MODE_H_SYNC_POLARITY)

// Data Island preamble: Lane 0 = sync, Lanes 1&2 = CTRL_01 pattern
// Per HDMI 1.3a Table 5-2: CTL0=1, CTL1=0, CTL2=1, CTL3=0
// #define PREAMBLE_V0_H0 (_TMDS_VON_HON | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20))
// #define PREAMBLE_V1_H0 (_TMDS_VOFF_HON | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20))
// #define PREAMBLE_V0_H1 (_TMDS_VON_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20))
// #define PREAMBLE_V1_H1 (_TMDS_VOFF_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20))

// Video preamble: Lane 0 = sync, Lane 1 = CTRL_01, Lane 2 = CTRL_00
// Per HDMI 1.3a Table 5-2: CTL0=1, CTL1=0, CTL2=0, CTL3=0
// #define VIDEO_PREAMBLE_V0_H1 (_TMDS_VON_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_00 << 20))
// #define VIDEO_PREAMBLE_V1_H1 (_TMDS_VOFF_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_00 << 20))

// Video preamble and guard band widths (HDMI 1.3a Section 5.2.2)
#define W_VIDEO_PREAMBLE 8
#define W_VIDEO_GUARD_BAND 2

// Video guard band: Per HDMI 1.3a Table 5-5
// CH0 = 0b1011001100 (0x2CC), CH1 = 0b0100110011 (0x133), CH2 = 0b1011001100 (0x2CC)
#define VIDEO_GUARD_BAND (0x2CCu | (0x133u << 10) | (0x2CCu << 20))

#define MODE_HSTX_CSR_CLKDIV 5

uint32_t preamble_v0_h0 = 0;
uint32_t preamble_v1_h0 = 0;
uint32_t preamble_v0_h1 = 0;
uint32_t preamble_v1_h1 = 0;

// Video preamble: Lane 0 = sync, Lane 1 = CTRL_01, Lane 2 = CTRL_00
// Per HDMI 1.3a Table 5-2: CTL0=1, CTL1=0, CTL2=0, CTL3=0
uint32_t video_preamble_v0_h1 = 0;
uint32_t video_preamble_v1_h1 = 0;


// ----------------------------------------------------------------------------
// HSTX command lists

// Lists are padded with NOPs to be >= HSTX FIFO size, to avoid DMA rapidly
// pingponging and tripping up the IRQs.

// static uint32_t vblank_line_vsync_off[] = {
//     HSTX_CMD_RAW_REPEAT | MODE_H_FRONT_PORCH, SYNC_V1_H1,
//     HSTX_CMD_RAW_REPEAT | MODE_H_SYNC_WIDTH,  SYNC_V1_H0,
//     HSTX_CMD_RAW_REPEAT | (MODE_H_BACK_PORCH + MODE_H_ACTIVE_PIXELS), SYNC_V1_H1,
//     HSTX_CMD_NOP
// };
//
// static uint32_t vblank_line_vsync_on[] = {
//     HSTX_CMD_RAW_REPEAT | MODE_H_FRONT_PORCH, SYNC_V0_H1,
//     HSTX_CMD_RAW_REPEAT | MODE_H_SYNC_WIDTH,  SYNC_V0_H0,
//     HSTX_CMD_RAW_REPEAT | (MODE_H_BACK_PORCH + MODE_H_ACTIVE_PIXELS), SYNC_V0_H1,
//     HSTX_CMD_NOP
// };
//
// static uint32_t vactive_line[] = {
//     HSTX_CMD_RAW_REPEAT | MODE_H_FRONT_PORCH, SYNC_V1_H1, HSTX_CMD_NOP,
//     HSTX_CMD_RAW_REPEAT | MODE_H_SYNC_WIDTH,  SYNC_V1_H0, HSTX_CMD_NOP,
//     HSTX_CMD_RAW_REPEAT | MODE_H_BACK_PORCH,  SYNC_V1_H1, HSTX_CMD_TMDS | MODE_H_ACTIVE_PIXELS
// };

static uint32_t vblank_line_vsync_off[] = {
    HSTX_CMD_RAW_REPEAT, SYNC_V1_H1,
    HSTX_CMD_RAW_REPEAT,  SYNC_V1_H0,
    HSTX_CMD_RAW_REPEAT, SYNC_V1_H1,
    HSTX_CMD_NOP
};

static uint32_t vblank_line_vsync_on[] = {
    HSTX_CMD_RAW_REPEAT, SYNC_V0_H1,
    HSTX_CMD_RAW_REPEAT,  SYNC_V0_H0,
    HSTX_CMD_RAW_REPEAT, SYNC_V0_H1,
    HSTX_CMD_NOP
};

static uint32_t vactive_line[] = {
    HSTX_CMD_RAW_REPEAT, SYNC_V1_H1, HSTX_CMD_NOP,
    HSTX_CMD_RAW_REPEAT,  SYNC_V1_H0, HSTX_CMD_NOP,
    HSTX_CMD_RAW_REPEAT,  SYNC_V1_H1, HSTX_CMD_TMDS
};

// ----------------------------------------------------------------------------
// DMA logic

#define DMACH_PING 0
#define DMACH_PONG 1

// First we ping. Then we pong. Then... we ping again.
static bool dma_pong = false;

// A ping and a pong are cued up initially, so the first time we enter this
// handler it is to cue up the second ping after the first ping has completed.
// This is the third scanline overall (-> =2 because zero-based).
volatile uint16_t v_scanline = 2;

// This just counts video frames
volatile uint32_t video_frame_count;

hdmi_definition* hdmi_def;

// During the vertical active period, we take two IRQs per scanline: one to
// post the command list, and another to post the pixels.
static bool vactive_cmdlist_posted = false;

static uint32_t vactive_di_ping[128], vactive_di_pong[128], vactive_di_null[128];
static uint32_t vblank_di_ping[128], vblank_di_pong[128], vblank_di_null[128];
static uint32_t vblank_di_len, vblank_di_null_len;
static uint32_t vactive_di_len, vactive_di_null_len;

static uint32_t vblank_acr_vsync_on[64], vblank_acr_vsync_on_len;
static uint32_t vblank_acr_vsync_off[64], vblank_acr_vsync_off_len;
static uint32_t vblank_infoframe_vsync_on[64], vblank_infoframe_vsync_on_len;
static uint32_t vblank_infoframe_vsync_off[64], vblank_infoframe_vsync_off_len;
static uint32_t vblank_avi_infoframe[64], vblank_avi_infoframe_len;


static uint32_t build_line_with_di(hdmi_definition* hdmi_def, uint32_t *buf, const uint32_t *di_words, bool vsync, bool active) {
    uint32_t *p = buf;
    uint32_t sync_h0 = vsync ? SYNC_V0_H0 : SYNC_V1_H0;
    uint32_t sync_h1 = vsync ? SYNC_V0_H1 : SYNC_V1_H1;

    if (hdmi_def->di_hsync_active) {
        // DI inside the hsync pulse (original layout, wide-hsync modes)
        uint32_t preamble = vsync ? preamble_v0_h0 : preamble_v1_h0;

        *p++ = HSTX_CMD_RAW_REPEAT | hdmi_def->h_front_porch;
        *p++ = sync_h1;
        *p++ = HSTX_CMD_NOP;

        *p++ = HSTX_CMD_RAW_REPEAT | W_PREAMBLE;
        *p++ = preamble;
        *p++ = HSTX_CMD_NOP;

        *p++ = HSTX_CMD_RAW | W_DATA_ISLAND;
        for (int i = 0; i < W_DATA_ISLAND; i++)
            *p++ = di_words[i];
        *p++ = HSTX_CMD_NOP;

        *p++ = HSTX_CMD_RAW_REPEAT | hdmi_def->sync_after_di;
        *p++ = sync_h0;
        *p++ = HSTX_CMD_NOP;

        if (active) {
            uint32_t video_preamble = vsync ? video_preamble_v0_h1 : video_preamble_v1_h1;

            *p++ = HSTX_CMD_RAW_REPEAT | (hdmi_def->h_back_porch - W_VIDEO_PREAMBLE - W_VIDEO_GUARD_BAND);
            *p++ = sync_h1;
            *p++ = HSTX_CMD_NOP;

            *p++ = HSTX_CMD_RAW_REPEAT | W_VIDEO_PREAMBLE;
            *p++ = video_preamble;
            *p++ = HSTX_CMD_NOP;

            *p++ = HSTX_CMD_RAW_REPEAT | W_VIDEO_GUARD_BAND;
            *p++ = VIDEO_GUARD_BAND;

            *p++ = HSTX_CMD_TMDS | hdmi_def->h_active_pixels;
        } else {
            *p++ = HSTX_CMD_RAW_REPEAT | (hdmi_def->h_back_porch + hdmi_def->h_active_pixels);
            *p++ = sync_h1;
            *p++ = HSTX_CMD_NOP;
        }
    } else {
        // DI in back porch, after hsync pulse (narrow-hsync modes like 720p60)
        uint32_t preamble = vsync ? preamble_v0_h1 : preamble_v1_h1;

        // Front porch
        *p++ = HSTX_CMD_RAW_REPEAT | hdmi_def->h_front_porch;
        *p++ = sync_h1;
        *p++ = HSTX_CMD_NOP;

        // HSync pulse (clean, no embedded DI)
        *p++ = HSTX_CMD_RAW_REPEAT | hdmi_def->h_sync_width;
        *p++ = sync_h0;
        *p++ = HSTX_CMD_NOP;

        // DI preamble (H inactive, lanes 1&2 = CTRL_01)
        *p++ = HSTX_CMD_RAW_REPEAT | W_PREAMBLE;
        *p++ = preamble;
        *p++ = HSTX_CMD_NOP;

        // DI packet
        *p++ = HSTX_CMD_RAW | W_DATA_ISLAND;
        for (int i = 0; i < W_DATA_ISLAND; i++) {
            *p++ = di_words[i];
        }
        *p++ = HSTX_CMD_NOP;

        if (active) {
            uint32_t video_preamble = vsync ? video_preamble_v0_h1 : video_preamble_v1_h1;

            // Remainder of back porch before video preamble
            *p++ = HSTX_CMD_RAW_REPEAT |
                   (hdmi_def->h_back_porch - W_PREAMBLE - W_DATA_ISLAND - W_VIDEO_PREAMBLE - W_VIDEO_GUARD_BAND);
            *p++ = sync_h1;
            *p++ = HSTX_CMD_NOP;

            *p++ = HSTX_CMD_RAW_REPEAT | W_VIDEO_PREAMBLE;
            *p++ = video_preamble;
            *p++ = HSTX_CMD_NOP;

            *p++ = HSTX_CMD_RAW_REPEAT | W_VIDEO_GUARD_BAND;
            *p++ = VIDEO_GUARD_BAND;

            *p++ = HSTX_CMD_TMDS | hdmi_def->h_active_pixels;
        } else {
            // Remainder of back porch + full active area as control period
            *p++ = HSTX_CMD_RAW_REPEAT | (hdmi_def->h_back_porch - W_PREAMBLE - W_DATA_ISLAND + hdmi_def->h_active_pixels);
            *p++ = sync_h1;
            *p++ = HSTX_CMD_NOP;
        }
    }
    return (uint32_t)(p - buf);
}

// ACR N values from HDMI spec Table 7-1; CTS computed from actual pixel clock.
// Formula: f_audio = f_TMDS * N / (128 * CTS)  =>  CTS = f_TMDS * N / (128 * f_audio)
static uint32_t get_acr_n(uint32_t sample_rate) {
    switch (sample_rate) {
        case 32000:
            return 4096;
        case 44100:
            return 6272;
        case 48000:
            return 6144;
        case 88200:
            return 12544;
        case 96000:
            return 12288;
        case 176400:
            return 25088;
        case 192000:
            return 24576;
        default:
            return 6144; // fallback to 48kHz
    }
}

static void get_acr_params(uint32_t sample_rate, uint32_t *n, uint32_t *cts) {
    *n = get_acr_n(sample_rate);
    uint32_t pixel_clock = clock_get_hz(clk_hstx) / MODE_HSTX_CSR_CLKDIV;
    uint64_t denominator = 128ULL * sample_rate;
    *cts = (uint32_t)((((uint64_t)pixel_clock * *n) + (denominator / 2)) / denominator);
}

static void configure_audio_packets(hdmi_definition* hdmi_def, uint32_t sample_rate) {
    hstx_di_queue_set_sample_rate(hdmi_def, sample_rate);

    // Derive the audio packet cadence from the actual pixel clock instead of
    // assuming exactly 60.000 Hz. 720p currently runs from 372 MHz sys_clk
    // (74.4 MHz pixel clock), so frame rate is slightly above nominal CEA 60 Hz.
    // ACR still advertises 48 kHz; if we also emit 800 samples every video
    // frame, stricter sinks eventually overflow their audio clock domain.
    uint32_t pixel_clock_hz = clock_get_hz(clk_hstx) / MODE_HSTX_CSR_CLKDIV;
    uint64_t pacing_numerator = ((uint64_t)sample_rate * (hdmi_def->h_front_porch + hdmi_def->h_sync_width + hdmi_def->h_back_porch + hdmi_def->h_active_pixels)) << 16;
    uint32_t spl_fp = (uint32_t)(pacing_numerator / pixel_clock_hz);
#if PICO_HDMI_EXACT_AUDIO_PACING
    uint32_t pacing_remainder = (uint32_t)(pacing_numerator - (uint64_t)spl_fp * pixel_clock_hz);
    hstx_di_queue_set_samples_per_line_exact(spl_fp, pacing_remainder, pixel_clock_hz);
#else
    hstx_di_queue_set_samples_per_line_fp(spl_fp);
#endif

    hstx_packet_t packet;
    hstx_data_island_t island;

    uint32_t acr_n;
    uint32_t acr_cts;
    get_acr_params(sample_rate, &acr_n, &acr_cts);
    hstx_packet_set_acr(&packet, acr_n, acr_cts);
    hstx_encode_data_island(hdmi_def, &island, &packet, true, hdmi_def->di_hsync_active);
    vblank_acr_vsync_on_len = build_line_with_di(hdmi_def, vblank_acr_vsync_on, island.words, true, false);
    hstx_encode_data_island(hdmi_def, &island, &packet, false, hdmi_def->di_hsync_active);
    vblank_acr_vsync_off_len = build_line_with_di(hdmi_def, vblank_acr_vsync_off, island.words, false, false);

    hstx_packet_set_audio_infoframe(&packet, sample_rate, 2, 16);
    hstx_encode_data_island(hdmi_def, &island, &packet, true, hdmi_def->di_hsync_active);
    vblank_infoframe_vsync_on_len = build_line_with_di(hdmi_def, vblank_infoframe_vsync_on, island.words, true, false);
    hstx_encode_data_island(hdmi_def, &island, &packet, false, hdmi_def->di_hsync_active);
    vblank_infoframe_vsync_off_len = build_line_with_di(hdmi_def, vblank_infoframe_vsync_off, island.words, false, false);
}

// ================================================================================================

void __not_in_flash_func(dma_irq_handler)() {

    // TODO maybe we can introduce separate structure to hold these values - not sure what is faster?
    bool vsync_active = (v_scanline >= hdmi_def->v_front_porch && v_scanline < (hdmi_def->v_front_porch + hdmi_def->v_sync_width));
    bool front_porch = (v_scanline < hdmi_def->v_front_porch);
    bool back_porch = (v_scanline >= hdmi_def->v_front_porch + hdmi_def->v_sync_width &&
                         v_scanline < hdmi_def->v_front_porch + hdmi_def->v_sync_width + hdmi_def->v_back_porch);
    bool active_video = (!vsync_active && !front_porch && !back_porch);

    // dma_pong indicates the channel that just finished, which is the one
    // we're about to reload.
    uint ch_num = dma_pong ? DMACH_PONG : DMACH_PING;
    dma_channel_hw_t *ch = &dma_hw->ch[ch_num];
    dma_hw->intr = 1u << ch_num;
    dma_pong = !dma_pong;

    // Advance audio/data-island scheduler exactly once per scanline (HDMI
    // mode only). All 525 lines tick: audio packets must be spread across
    // the whole frame INCLUDING blanking -- delivering only on active lines
    // leaves a 45-line gap every frame, i.e. 60 Hz delivery modulation that
    // sinks audibly resample around (+-60 Hz sidebands on a pure tone).
    if (!hdmi_def->dvi_only && !vactive_cmdlist_posted) {
        hstx_di_queue_tick();
    }

    if (vsync_active) {
        // V-Sync
        if (hdmi_def->dvi_only) {
            ch->read_addr = (uintptr_t)vblank_line_vsync_on;
            ch->transfer_count = count_of(vblank_line_vsync_on);
            if (v_scanline == hdmi_def->v_front_porch) {
                video_frame_count++;
            }
        } else {
            if (v_scanline == hdmi_def->v_front_porch) {
                ch->read_addr = (uintptr_t)vblank_acr_vsync_on;
                ch->transfer_count = vblank_acr_vsync_on_len;
                video_frame_count++;
                // TODO do we want to introduce a callback here?
                // if (vsync_callback)
                //     vsync_callback();
            } else {
                ch->read_addr = (uintptr_t)vblank_infoframe_vsync_on;
                ch->transfer_count = vblank_infoframe_vsync_on_len;
            }
        }
    } else if (active_video && !vactive_cmdlist_posted) {
        // Active start
        if (hdmi_def->dvi_only) {
            ch->read_addr = (uintptr_t)vactive_line;
            ch->transfer_count = count_of(vactive_line);
        } else {
            uint32_t *buf = dma_pong ? vactive_di_ping : vactive_di_pong;
            const uint32_t *di_words = hstx_di_queue_get_audio_packet();
            if (di_words) {
                vactive_di_len = build_line_with_di(hdmi_def, buf, di_words, false, true);
                ch->read_addr = (uintptr_t)buf;
                ch->transfer_count = vactive_di_len;
            } else {
                ch->read_addr = (uintptr_t)vactive_di_null;
                ch->transfer_count = vactive_di_null_len;
            }
        }
        vactive_cmdlist_posted = true;
    } else if (active_video && vactive_cmdlist_posted) {
        // Active data
        ch->read_addr = (uintptr_t)scan_line_double_buffer[v_scanline & 1];
        ch->transfer_count = hdmi_def->h_active_pixels / 2;
        vactive_cmdlist_posted = false;
    } else {
        // Blanking
        if (hdmi_def->dvi_only) {
            ch->read_addr = (uintptr_t)vblank_line_vsync_off;
            ch->transfer_count = count_of(vblank_line_vsync_off);
        } else {
            bool send_acr = (v_scanline >= (hdmi_def->v_front_porch + hdmi_def->v_sync_width) && v_scanline < (hdmi_def->v_total_lines - hdmi_def->v_active_lines) && (v_scanline % 4 == 0));

            if (send_acr) {
                ch->read_addr = (uintptr_t)vblank_acr_vsync_off;
                ch->transfer_count = vblank_acr_vsync_off_len;
            } else if (v_scanline == 0) {
                ch->read_addr = (uintptr_t)vblank_avi_infoframe;
                ch->transfer_count = vblank_avi_infoframe_len;
            } else {
                const uint32_t *di_words = hstx_di_queue_get_audio_packet();
                if (di_words) {
                    uint32_t *buf = dma_pong ? vblank_di_ping : vblank_di_pong;
                    vblank_di_len = build_line_with_di(hdmi_def, buf, di_words, false, false);
                    ch->read_addr = (uintptr_t)buf;
                    ch->transfer_count = vblank_di_len;
                } else {
                    ch->read_addr = (uintptr_t)vblank_di_null;
                    ch->transfer_count = vblank_di_null_len;
                }
            }
        }
    }

    if (!vactive_cmdlist_posted) {
        v_scanline = (v_scanline + 1) % hdmi_def->v_total_lines;
    }
}


void hstx_hdmi_init(hdmi_definition* hdmi_def_par) {
    hdmi_def = hdmi_def_par;

    scan_line_double_buffer[0] = malloc(hdmi_def->h_active_pixels * 2 + 64); // extra 32 words for horizontal bit scrolling...
    scan_line_double_buffer[1] = malloc(hdmi_def->h_active_pixels * 2 + 64);

    uint32_t _TMDS_VON_HON = TMDS_CTRL_SYMBOL(hdmi_def->v_sync_polarity, hdmi_def->h_sync_polarity);
    uint32_t _TMDS_VON_HOFF = TMDS_CTRL_SYMBOL(hdmi_def->v_sync_polarity, !hdmi_def->h_sync_polarity);
    uint32_t _TMDS_VOFF_HON = TMDS_CTRL_SYMBOL(!hdmi_def->v_sync_polarity, hdmi_def->h_sync_polarity);
    uint32_t _TMDS_VOFF_HOFF = TMDS_CTRL_SYMBOL(!hdmi_def->v_sync_polarity, !hdmi_def->h_sync_polarity);

    preamble_v0_h0 = (_TMDS_VON_HON | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20));
    preamble_v1_h0 = (_TMDS_VOFF_HON | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20));
    preamble_v0_h1 = (_TMDS_VON_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20));
    preamble_v1_h1 = (_TMDS_VOFF_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_01 << 20));

    video_preamble_v0_h1 = (_TMDS_VON_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_00 << 20));
    video_preamble_v1_h1 = (_TMDS_VOFF_HOFF | (TMDS_CTRL_01 << 10) | (TMDS_CTRL_00 << 20));

    vblank_line_vsync_off[0] = HSTX_CMD_RAW_REPEAT | hdmi_def->v_front_porch;
    vblank_line_vsync_off[2] = HSTX_CMD_RAW_REPEAT | hdmi_def->h_sync_width;
    vblank_line_vsync_off[4] = HSTX_CMD_RAW_REPEAT | (hdmi_def->h_back_porch + hdmi_def->h_active_pixels);

    vblank_line_vsync_on[0] = HSTX_CMD_RAW_REPEAT | hdmi_def->h_front_porch;
    vblank_line_vsync_on[2] = HSTX_CMD_RAW_REPEAT | hdmi_def->h_sync_width;
    vblank_line_vsync_on[4] = HSTX_CMD_RAW_REPEAT | (hdmi_def->h_back_porch + hdmi_def->h_active_pixels);

    vactive_line[0] = HSTX_CMD_RAW_REPEAT | hdmi_def->h_front_porch;
    vactive_line[3] = HSTX_CMD_RAW_REPEAT | hdmi_def->h_sync_width;
    vactive_line[6] = HSTX_CMD_RAW_REPEAT | hdmi_def->h_back_porch;
    vactive_line[8] = HSTX_CMD_TMDS | hdmi_def->h_active_pixels;

    // This is helper field so we don't have to calculate this every time when needed
    // H_TOTAL_PIXELS is used only once and during the initialisation so no need for that, too.
    hdmi_def->v_total_lines = hdmi_def->v_front_porch + hdmi_def->v_sync_width + hdmi_def->v_back_porch + hdmi_def->v_active_lines;

    // Set v_total for audio packet timing
    hstx_di_queue_set_v_total(hdmi_def->v_total_lines);

    // Initialize HDMI audio packets (default 48kHz)
    configure_audio_packets(hdmi_def, 48000);

    hstx_packet_t packet;
    hstx_data_island_t island;

    uint8_t pixel_repetition = 0;

    bool aspect_19_6 = hdmi_def->h_active_pixels * 9 / 16 == hdmi_def->v_active_lines;

    // The compile-time timing profile owns its matching CEA VIC. In
    // particular, 720p50 must advertise VIC 19 rather than masquerading as
    // the otherwise geometrically similar 720p60 VIC 4 mode.
    hstx_packet_set_avi_infoframe_aspect(&packet, hdmi_def->cea_vic, pixel_repetition, aspect_19_6 != 0);
    hstx_encode_data_island(hdmi_def, &island, &packet, false, hdmi_def->di_hsync_active);
    vblank_avi_infoframe_len = build_line_with_di(hdmi_def, vblank_avi_infoframe, island.words, false, false);

    vblank_di_null_len = build_line_with_di(hdmi_def, vblank_di_null, hstx_get_null_data_island(hdmi_def, false, hdmi_def->di_hsync_active), false, false);
    vactive_di_null_len = build_line_with_di(hdmi_def, vactive_di_null, hstx_get_null_data_island(hdmi_def, false, hdmi_def->di_hsync_active), false, true);

    vblank_di_len = build_line_with_di(hdmi_def, vblank_di_ping, hstx_get_null_data_island(hdmi_def, false, hdmi_def->di_hsync_active), false, false);
    memcpy(vblank_di_pong, vblank_di_ping, sizeof(vblank_di_ping));

    // printf("Created all HSTX predefined di buffers\n");

    // Configure HSTX's TMDS encoder for RGB555 (TODO - remove this: RGB332???)
    hstx_ctrl_hw->expand_tmds =
        29 << HSTX_CTRL_EXPAND_TMDS_L0_ROT_LSB   |
        4  << HSTX_CTRL_EXPAND_TMDS_L0_NBITS_LSB |
        2 << HSTX_CTRL_EXPAND_TMDS_L1_ROT_LSB   |
        4  << HSTX_CTRL_EXPAND_TMDS_L1_NBITS_LSB |
        7 << HSTX_CTRL_EXPAND_TMDS_L2_ROT_LSB   |
        4  << HSTX_CTRL_EXPAND_TMDS_L2_NBITS_LSB ;

    // Pixels (TMDS) come in 4 8-bit chunks. Control symbols (RAW) are an
    // entire 32-bit word.
    hstx_ctrl_hw->expand_shift =
        2 << HSTX_CTRL_EXPAND_SHIFT_ENC_N_SHIFTS_LSB |
        16 << HSTX_CTRL_EXPAND_SHIFT_ENC_SHIFT_LSB |
        1 << HSTX_CTRL_EXPAND_SHIFT_RAW_N_SHIFTS_LSB |
        0 << HSTX_CTRL_EXPAND_SHIFT_RAW_SHIFT_LSB;

    // Serial output config: clock period of 5 cycles, pop from command
    // expander every 5 cycles, shift the output shiftreg by 2 every cycle.
    hstx_ctrl_hw->csr = 0;
    hstx_ctrl_hw->csr =
        HSTX_CTRL_CSR_EXPAND_EN_BITS |
        5u << HSTX_CTRL_CSR_CLKDIV_LSB |
        5u << HSTX_CTRL_CSR_N_SHIFTS_LSB |
        2u << HSTX_CTRL_CSR_SHIFT_LSB |
        HSTX_CTRL_CSR_EN_BITS;

    // Note we are leaving the HSTX clock at the SDK default of 125 MHz; since
    // we shift out two bits per HSTX clock cycle, this gives us an output of
    // 250 Mbps, which is very close to the bit clock for 480p 60Hz (252 MHz).
    // If we want the exact rate then we'll have to reconfigure PLLs.

    // HSTX outputs 0 through 7 appear on GPIO 12 through 19.
    // Pinout on Pico DVI sock:
    //
    //   GP12 D0+  GP13 D0-
    //   GP14 CK+  GP15 CK-
    //   GP16 D2+  GP17 D2-
    //   GP18 D1+  GP19 D1-

    // Assign clock pair to two neighbouring pins:
    hstx_ctrl_hw->bit[2] = HSTX_CTRL_BIT0_CLK_BITS;
    hstx_ctrl_hw->bit[3] = HSTX_CTRL_BIT0_CLK_BITS | HSTX_CTRL_BIT0_INV_BITS;
    for (uint lane = 0; lane < 3; ++lane) {
        // For each TMDS lane, assign it to the correct GPIO pair based on the
        // desired pinout:
        static const int lane_to_output_bit[3] = {0, 6, 4};
        int bit = lane_to_output_bit[lane];
        // Output even bits during first half of each HSTX cycle, and odd bits
        // during second half. The shifter advances by two bits each cycle.
        uint32_t lane_data_sel_bits =
            (lane * 10    ) << HSTX_CTRL_BIT0_SEL_P_LSB |
            (lane * 10 + 1) << HSTX_CTRL_BIT0_SEL_N_LSB;
        // The two halves of each pair get identical data, but one pin is inverted.
        hstx_ctrl_hw->bit[bit    ] = lane_data_sel_bits;
        hstx_ctrl_hw->bit[bit + 1] = lane_data_sel_bits | HSTX_CTRL_BIT0_INV_BITS;
    }

    for (int i = 12; i <= 19; ++i) {
        gpio_set_function(i, 0); // HSTX
    }

    // printf("HSTX hardware set up.\n");

    // Both channels are set up identically, to transfer a whole scanline and
    // then chain to the opposite channel. Each time a channel finishes, we
    // reconfigure the one that just finished, meanwhile the opposite channel
    // is already making progress.
    dma_channel_config c = dma_channel_get_default_config(DMACH_PING);
    channel_config_set_chain_to(&c, DMACH_PONG);
    channel_config_set_dreq(&c, DREQ_HSTX);
    dma_channel_configure(DMACH_PING, &c, &hstx_fifo_hw->fifo, vblank_line_vsync_off, count_of(vblank_line_vsync_off), false);

    c = dma_channel_get_default_config(DMACH_PONG);
    channel_config_set_chain_to(&c, DMACH_PING);
    channel_config_set_dreq(&c, DREQ_HSTX);
    dma_channel_configure(DMACH_PONG, &c, &hstx_fifo_hw->fifo, vblank_line_vsync_off, count_of(vblank_line_vsync_off), false);

    dma_hw->ints0 = (1u << DMACH_PING) | (1u << DMACH_PONG);
    dma_hw->inte0 = (1u << DMACH_PING) | (1u << DMACH_PONG);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    // TODO Is this really needed?
    // irq_set_priority(DMA_IRQ_0, 0);
    // printf("Enabling DMA_IRQ...\n");
    irq_set_enabled(DMA_IRQ_0, true);
    // printf("Enabled DMA_IRQ.\n");

    bus_ctrl_hw->priority = BUSCTRL_BUS_PRIORITY_DMA_W_BITS | BUSCTRL_BUS_PRIORITY_DMA_R_BITS;
    // printf("Set priority for DMA.\n");

    // printf("Starting DMACH_PING...\n");
    dma_channel_start(DMACH_PING);
    // printf("Started DMACH_PING.\n");
}
