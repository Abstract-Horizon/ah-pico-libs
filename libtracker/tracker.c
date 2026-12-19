#include <stdlib.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "pico/rand.h"

#include "hstx_packet.h"

// extended periods nabbed from a taketracker module :D
// 2 extra octaves, one below the lowest note, and one above the highest note!

#define ALIGNED __attribute__((aligned(4)))

#define MOD_EXTENDED_PERIODS_SIZE 64
#define MOD_EXTENDED_PERIODS_ELEMENTS 61
#define OUTPUT_FREQUENCY 48000
#define MOD_CHANNELS 4

// the desired order at 44100hz (trying to keep the value somewhat low so it renders/plays faster. for the standard filter, only the first byte of self._mod_channel_byte_last is used)
#define MOD_FILTER_ORDER_BASE 64

// the desired delay length at 44100hz
#define MOD_DELAY_LENGTH_BASE 2000


int16_t _mod_extended_periods[MOD_EXTENDED_PERIODS_SIZE][MOD_EXTENDED_PERIODS_ELEMENTS] = {
    // no finetune
    {
        1712, 1616, 1524, 1440, 1356, 1280, 1208, 1140, 1076, 1016, 960, 906,
        856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
        428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
        214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113,
        107, 101, 95, 90, 85, 80, 76, 72, 68, 64, 60, 56, 0
    },
    { // finetune +1
        1700, 1604, 1514, 1430, 1348, 1274, 1202, 1134, 1070, 1010, 954, 900,
        850, 802, 757, 715, 674, 637, 601, 567, 535, 505, 477, 450,
        425, 401, 379, 357, 337, 318, 300, 284, 268, 253, 239, 225,
        213, 201, 189, 179, 169, 159, 150, 142, 134, 126, 119, 113,
        106, 100, 94, 89, 84, 79, 75, 71, 67, 63, 59, 56, 0
    },
    {  // +2
        1688, 1592, 1504, 1418, 1340, 1264, 1194, 1126, 1064, 1004, 948, 894,
        844, 796, 752, 709, 670, 632, 597, 563, 532, 502, 474, 447,
        422, 398, 376, 355, 335, 316, 298, 282, 266, 251, 237, 224,
        211, 199, 188, 177, 167, 158, 149, 141, 133, 125, 118, 112,
        105, 99, 93, 88, 83, 78, 74, 70, 66, 62, 59, 56, 0
    },
    {  // +3
        1676, 1582, 1492, 1408, 1330, 1256, 1184, 1118, 1056, 996, 940, 888,
        838, 791, 746, 704, 665, 628, 592, 559, 528, 498, 470, 444,
        419, 395, 373, 352, 332, 314, 296, 280, 264, 249, 235, 222,
        209, 198, 187, 176, 166, 157, 148, 140, 132, 125, 118, 111,
        104, 99, 93, 88, 83, 78, 74, 70, 66, 62, 59, 56, 0
    },
    {  // +4
        1664, 1570, 1482, 1398, 1320, 1246, 1176, 1110, 1048, 990, 934, 882,
        832, 785, 741, 699, 660, 623, 588, 555, 524, 495, 467, 441,
        416, 392, 370, 350, 330, 312, 294, 278, 262, 247, 233, 220,
        208, 196, 185, 175, 165, 156, 147, 139, 131, 124, 117, 110,
        104, 98, 92, 87, 82, 77, 73, 69, 65, 62, 58, 56, 0
    },
    {  // +5
        1652, 1558, 1472, 1388, 1310, 1238, 1168, 1102, 1040, 982, 926, 874,
        826, 779, 736, 694, 655, 619, 584, 551, 520, 491, 463, 437,
        413, 390, 368, 347, 328, 309, 292, 276, 260, 245, 232, 219,
        206, 195, 184, 174, 164, 155, 146, 138, 130, 123, 116, 109,
        103, 97, 92, 87, 82, 77, 73, 69, 65, 61, 58, 56, 0
    },
    {  // +6
        1640, 1548, 1460, 1378, 1302, 1228, 1160, 1094, 1032, 974, 920, 868,
        820, 774, 730, 689, 651, 614, 580, 547, 516, 487, 460, 434,
        410, 387, 365, 345, 325, 307, 290, 274, 258, 244, 230, 217,
        205, 193, 183, 172, 163, 154, 145, 137, 129, 122, 115, 109,
        102, 96, 91, 86, 81, 77, 72, 68, 64, 61, 57, 56, 0
    },
    {  // +7
        1628, 1536, 1450, 1368, 1292, 1220, 1150, 1086, 1026, 968, 914, 862,
        814, 768, 725, 684, 646, 610, 575, 543, 513, 484, 457, 431,
        407, 384, 363, 342, 323, 305, 288, 272, 256, 242, 228, 216,
        204, 192, 181, 171, 161, 152, 144, 136, 128, 121, 114, 108,
        102, 96, 90, 85, 80, 76, 72, 68, 64, 60, 57, 56, 0
    },
    {  // -8
        1814, 1712, 1616, 1524, 1440, 1356, 1280, 1208, 1140, 1076, 1016, 960,
        907, 856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480,
        453, 428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240,
        226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120,
        113, 107, 101, 95, 90, 85, 80, 75, 71, 67, 63, 60, 0
    },
    {  // -7
        1800, 1700, 1604, 1514, 1430, 1350, 1272, 1202, 1134, 1070, 1010, 954,
        900, 850, 802, 757, 715, 675, 636, 601, 567, 535, 505, 477,
        450, 425, 401, 379, 357, 337, 318, 300, 284, 268, 253, 238,
        225, 212, 200, 189, 179, 169, 159, 150, 142, 134, 126, 119,
        112, 106, 100, 94, 89, 84, 79, 75, 71, 67, 63, 59, 0
    },
    {  // -6
        1788, 1688, 1592, 1504, 1418, 1340, 1264, 1194, 1126, 1064, 1004, 948,
        894, 844, 796, 752, 709, 670, 632, 597, 563, 532, 502, 474,
        447, 422, 398, 376, 355, 335, 316, 298, 282, 266, 251, 237,
        223, 211, 199, 188, 177, 167, 158, 149, 141, 133, 125, 118,
        111, 105, 99, 94, 88, 83, 79, 74, 70, 66, 62, 59, 0
    },
    {  // -5
        1774, 1676, 1582, 1492, 1408, 1330, 1256, 1184, 1118, 1056, 996, 940,
        887, 838, 791, 746, 704, 665, 628, 592, 559, 528, 498, 470,
        444, 419, 395, 373, 352, 332, 314, 296, 280, 264, 249, 235,
        222, 209, 198, 187, 176, 166, 157, 148, 140, 132, 125, 118,
        111, 104, 99, 93, 88, 83, 78, 74, 70, 66, 62, 59, 0
    },
    {  // -4
        1762, 1664, 1570, 1482, 1398, 1320, 1246, 1176, 1110, 1048, 988, 934,
        881, 832, 785, 741, 699, 660, 623, 588, 555, 524, 494, 467,
        441, 416, 392, 370, 350, 330, 312, 294, 278, 262, 247, 233,
        220, 208, 196, 185, 175, 165, 156, 147, 139, 131, 123, 117,
        110, 104, 98, 92, 87, 82, 78, 73, 69, 65, 61, 58, 0
    },
    {  // -3
        1750, 1652, 1558, 1472, 1388, 1310, 1238, 1168, 1102, 1040, 982, 926,
        875, 826, 779, 736, 694, 655, 619, 584, 551, 520, 491, 463,
        437, 413, 390, 368, 347, 328, 309, 292, 276, 260, 245, 232,
        219, 206, 195, 184, 174, 164, 155, 146, 138, 130, 123, 116,
        109, 103, 97, 92, 86, 82, 77, 73, 69, 65, 61, 58, 0
    },
    {  // -2
        1736, 1640, 1548, 1460, 1378, 1302, 1228, 1160, 1094, 1032, 974, 920,
        868, 820, 774, 730, 689, 651, 614, 580, 547, 516, 487, 460,
        434, 410, 387, 365, 345, 325, 307, 290, 274, 258, 244, 230,
        217, 205, 193, 183, 172, 163, 154, 145, 137, 129, 122, 115,
        108, 102, 96, 91, 86, 81, 77, 72, 68, 64, 61, 57, 0
    },
    {  // -1
        1724, 1628, 1536, 1450, 1368, 1292, 1220, 1150, 1086, 1026, 968, 914,
        862, 814, 768, 725, 684, 646, 610, 575, 543, 513, 484, 457,
        431, 407, 384, 363, 342, 323, 305, 288, 272, 256, 242, 228,
        216, 203, 192, 181, 171, 161, 152, 144, 136, 128, 121, 114,
        108, 101, 96, 90, 85, 80, 76, 72, 68, 64, 60, 58, 0
    }
};

#define MOD_SINE_TABLE_SIZE 64

int16_t _mod_sine_table[MOD_SINE_TABLE_SIZE] = {
    0, 24, 49, 74, 97, 120, 141, 161,
    180, 197, 212, 224, 235, 244, 250, 253,
    255, 253, 250, 244, 235, 224, 212, 197,
    180, 161, 141, 120, 97, 74, 49, 24
};

// the protracker sine table is only half a wave, so we're completing it here
// for a in range(0, len(_mod_sine_table)):
//     _mod_sine_table.append(0 - _mod_sine_table[a])

char _mod_funk_table[] = {  // this sounds like something i made up, but it's actually called the funk table :D
    0, 5, 6, 7, 8, 10, 11, 13, 16,
    19, 22, 26, 32, 43, 64, 128
};

int32_t _mod_get_frequency(uint16_t period) {
    if (period > 0) {
        return 7093789 / (period * 2);
    } else {
        return 0;
    }
};

uint16_t _index_of(int16_t array[], int16_t element) {
    for (int i = 0; i < MOD_EXTENDED_PERIODS_ELEMENTS; i++) {
        if (array[i] == element) {
            return i;
        }
    }
    return -1;
};

int16_t _mod_get_period_note(uint16_t period) {  // returns the note value
    int16_t note = -1;
    bool found = false;
    for (int i = 0; i < 16; i++) {
        int16_t *period_set = _mod_extended_periods[i];
        if (!found) {
            note = _index_of(period_set, period);
            if (note >= 0 && !found) {
                found = true;
            }
        }
        if (!found) {
            note = _index_of(period_set, period + 1);
            if (note >= 0) {
                found = true;
            }
        }
        if (!found) {
            note = _index_of(period_set, period - 1);
            if (note >= 0) {
                found = true;
            }
        }
    }
    return note;
};

int16_t _mod_get_finetune_period(uint16_t period, uint16_t finetune) {
    // What happens in result of _mod_get_period_note is -1?
    return _mod_extended_periods[finetune][_mod_get_period_note(period)];
};

int16_t differences[MOD_EXTENDED_PERIODS_ELEMENTS] = {0};

int16_t _mod_get_closest_period(uint16_t period, uint16_t finetune) {
    int16_t *finetune_table = _mod_extended_periods[finetune];
    int16_t min_a = 32767;
    for (int i = 0; i < MOD_EXTENDED_PERIODS_ELEMENTS; i++) {
        int16_t a = period - finetune_table[i];
        a = a < 0 ? -a : a;
        differences[i] = a;
        if (a < min_a) {
            min_a = a;
        }
    }
    return finetune_table[_index_of(differences, min_a)];
};

int32_t _get_panned_bytes_left(int32_t byte, int16_t pan) {  // expects (and returns) a signed byte between -32768 and 32767. pan value is between -1 and 1 (left and right)
    return (int32_t)(byte * ((pan / 2) - 0.5));
}

int32_t _get_panned_bytes_right(int32_t byte, int16_t pan) {  // expects (and returns) a signed byte between -32768 and 32767. pan value is between -1 and 1 (left and right)
    return 0 - (int32_t)((byte * ((pan / 2) + 0.5)));
}

uint32_t _sample_rate = OUTPUT_FREQUENCY;

// https://modarchive.org/forums/index.php?topic=2709.0
uint16_t _mod_get_tempo_length(uint16_t mod_tempo) {
    return (uint16_t)(2500.0 / mod_tempo) * (_sample_rate / 1000.0);
}

int16_t _amplify = 1;
uint16_t _buffer_size = 1024;
uint16_t _mod_tempo = 125;
uint16_t _mod_ticks = 6;

char *_mod_file;
uint32_t _mod_file_size;

uint16_t _mod_channels = MOD_CHANNELS;
uint16_t _mod_lines;
bool mod_looped;

uint32_t _mod_pointer = 0;
uint16_t _mod_samples_amount;

typedef struct mod_sample_def_type {
    uint16_t length;
    int16_t finetune;
    uint16_t volume;
    uint16_t loop_start;
    uint16_t loop_length;
} mod_sample_def;

mod_sample_def _mod_samples[32];
uint32_t ALIGNED _mod_samples_offset[32] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

uint16_t _mod_song_length = 0;

uint16_t _mod_order[128] = {0};
uint32_t ALIGNED *_mod_pattern_offsets;

uint16_t channel_current;

uint16_t _mod_period_amount;

int16_t _mod_channel_byte[MOD_CHANNELS] = {0, 0, 0, 0}; // the current byte in each channel, summed together later on

int16_t _mod_filter_order_base = MOD_FILTER_ORDER_BASE;  // the desired order at 44100hz (trying to keep the value somewhat low so it renders/plays faster. for the standard filter, only the first byte of self._mod_channel_byte_last is used)
int16_t _mod_filter_order = (int16_t)(MOD_FILTER_ORDER_BASE * OUTPUT_FREQUENCY / 44100); // 69
int16_t _mod_delay_length_base = MOD_DELAY_LENGTH_BASE;  // the desired delay length at 44100hz
int16_t _mod_delay_length = (int16_t)(MOD_DELAY_LENGTH_BASE * OUTPUT_FREQUENCY / 44100); // 2176

int16_t _mod_delay_counter = 0;

int16_t _mod_channel_pan[MOD_CHANNELS] = {0, 0, 0, 0};

uint32_t _mod_sample_offset[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
double _mod_sample_position[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_sample_number[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # actually contains the number of the currently playing sample, even if none is specified!
bool _mod_sample_playing[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels
int16_t _mod_sample_volume[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels

int16_t _mod_period[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_next_period[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # used for protracker's note delay behaviour with looped samples (this will contain the actual current period, but it won't play it until the note delay is reached)
int16_t _mod_raw_period[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_raw_period_inc_delay[MOD_CHANNELS] = {0, 0, 0, 0};  // [0] * self._mod_channels  # raw period + pattern delay (so when a pattern is being delayed, there's still a period number in this variable... self._mod_raw_period would contain 0 in this case)

int16_t _mod_frequency[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_effect_number[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_effect_param[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_volslide_amount[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
bool _mod_volslide_fine[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels  # if true, the volume is slid on the first tick ONLY
bool _mod_port_fine[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels  # same but for fine pitch slides
int16_t _mod_note_cut_ticks[MOD_CHANNELS] = {-1, -1, -1, -1};  //  [-1] * self._mod_channels  # counts down, when it reaches 0, the note is cut. -1 means no cut, -2 means the note is ignored
int16_t _mod_note_delay_ticks[MOD_CHANNELS] = {-1, -1, -1, -1};  //  [-1] * self._mod_channels  # counts down, when it reaches 0, the note is played. -1 means no delay
int16_t _mod_port_amount[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_tone_period[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # the period we're sliding from
bool _mod_tone_sliding[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels
int16_t _mod_arp_counter[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels

int16_t _mod_arp_periods[MOD_CHANNELS][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};

int16_t _mod_arp_period[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
bool _mod_vibrato[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels
int16_t _mod_vibrato_counter[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_vibrato_offset[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # offsets the period value without actually changing it
int16_t _mod_vibrato_wave[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_vibrato_retrigger[MOD_CHANNELS] = {true, true, true, true};  //  [True] * self._mod_channels  # if true, the vibrato counter is reset as usual
bool _mod_tremolo[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels
int16_t _mod_tremolo_counter[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_tremolo_offset[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_tremolo_wave[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
bool _mod_tremolo_retrigger[MOD_CHANNELS] = {true, true, true, true};  //  [True] * self._mod_channels
int16_t _mod_retrig_speed[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_invert_loop_counter[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # 0  =  no inversion
int16_t _mod_invert_loop_position[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_invert_loop_speed[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_finetune_temp[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # for the "set finetune" effect, which doesn't directly affect the sample. if there's no effect, this'll contain the default finetune, otherwise, it'll be overridden. this is used when finding the frequency based on the period values, so it's actually very important!
bool _mod_glissando[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels


bool _mod_loop_play_full[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels  # if this is false, the sample's loop will play as expected. if the sample is looping but the loop starts at 0, this will be true, meaning the whole sample will have to play through before looping
int16_t _mod_sample_number_cued[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # the next sample to be played once a loop's finished, if another sample number is specified (if a sample is just being played normally from the start, this should match self._mod_sample_number!)
bool _mod_offset_flag[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels
bool _mod_offset_delay_flag[MOD_CHANNELS] = {false, false, false, false};  //  [False] * self._mod_channels

int16_t _mod_tone_memory[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_offset_memory[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_vibrato_memory[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels
int16_t _mod_tremolo_memory[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels

int16_t _mod_pattern_loop_start[MOD_CHANNELS] = {-1, -1, -1, -1};  //  [-1] * self._mod_channels  # -1 if there's no loop right now
int16_t _mod_pattern_loop_end[MOD_CHANNELS] = {-1, -1, -1, -1};  //  [-1] * self._mod_channels
int16_t _mod_pattern_loop_counter[MOD_CHANNELS] = {0, 0, 0, 0};  //  [0] * self._mod_channels  # counts down on every loop

int16_t _mod_pattern_delay = 0;  // if 0, there's no delay. if above 0, it counts down. the pattern only plays if this is 0 and self._mod_pattern_delay_finished is true
bool _mod_pattern_delay_finished = true;   // if this is false, it waits until the next line to stop advancing the mod pointer (without this flag, it would hang on whatever channel the effect was encountered on)

uint16_t _mod_next_position = 0;
uint16_t _mod_next_line = 0;
bool _mod_next_line_offset = false;  // in protracker, using a pattern delay alongside a line break adds 1 to the line... for some reason
bool _mod_position_break = false;
bool _mod_line_break = false;

uint16_t mod_order_position = 0;

uint16_t mod_line = 0;
uint16_t _mod_current_loop = 0;   // different to the "loops" variable, this increases until it reaches "loops"

uint16_t _mod_ms_per_tick = 0;

uint16_t _mod_ticks_counter = 0;
uint16_t _mod_ticks_counter_actual = 0;  // the actual tick counter (e.g. by default this'll be from 0-5)
uint16_t _mod_ticks_counter_actual_previous = 0;


void setup_song(char *mod_file, uint32_t mod_file_size) {
    for (int a = 0; a < 32; a++) {
        _mod_sine_table[a + 32] = 0 - _mod_sine_table[a];
    }

    _mod_file = mod_file;
    _mod_file_size = mod_file_size;

    _mod_pointer = 0;

    _mod_lines = 64;

    _mod_pointer = 20;
    _mod_samples_amount = 31;

    for (int a = 0; a < _mod_samples_amount; a++) {
        _mod_pointer += 22;

        _mod_samples[a].length = (_mod_file[_mod_pointer + 1] | (_mod_file[_mod_pointer] << 8)) * 2;
        _mod_pointer += 2;

        _mod_samples[a].finetune = _mod_file[_mod_pointer];
        _mod_pointer += 1;

        _mod_samples[a].volume = _mod_file[_mod_pointer];
        _mod_pointer += 1;

        _mod_samples[a].loop_start = (_mod_file[_mod_pointer + 1] | (_mod_file[_mod_pointer] << 8)) * 2;
        _mod_pointer += 2;
        _mod_samples[a].loop_length = (_mod_file[_mod_pointer + 1] | (_mod_file[_mod_pointer] << 8)) * 2;
        _mod_pointer += 2;
    }

    // mod_sample_def sample = _mod_samples[31];
    _mod_samples[31].length = 4;
    _mod_samples[31].finetune = 0;
    _mod_samples[31].volume = 0;
    _mod_samples[31].loop_start = 0;
    _mod_samples[31].loop_length = 4;
    _mod_samples_offset[31] = 0;

    _mod_song_length = _mod_file[_mod_pointer];
    _mod_pointer += 2;

    uint16_t mod_pattern_amount = 0;
    for (int a = 0; a < 128; a++) {
        char order = _mod_file[_mod_pointer];
        _mod_order[a] = order;
        if (order > mod_pattern_amount) {
            mod_pattern_amount = order;
        }
        _mod_pointer += 1;
    }
    _mod_pointer += 4;
    mod_pattern_amount += 1;

    _mod_pattern_offsets = malloc(mod_pattern_amount * 4);
    for (int a = 0; a < mod_pattern_amount; a++) {
        _mod_pattern_offsets[a] = _mod_pointer;
        _mod_pointer += _mod_channels * 4 * _mod_lines;
    }

    for (int a = 0; a < _mod_samples_amount; a++) {
        _mod_samples_offset[a] = _mod_pointer;
        _mod_pointer += _mod_samples[a].length;
    }

    channel_current = 0;  // used when rendering individual channels

    // -----------------
    // beginning of song setup

    _mod_period_amount = MOD_EXTENDED_PERIODS_ELEMENTS;

    // _mod_filter_order = (int16_t)((_mod_filter_order_base * _sample_rate / OUTPUT_FREQUENCY));
    // _mod_delay_length = (int16_t)((_mod_delay_length_base * _sample_rate / OUTPUT_FREQUENCY));
    _mod_filter_order = (int16_t)_mod_filter_order_base;
    _mod_delay_length = (int16_t)_mod_delay_length_base;
    _mod_delay_counter = 0;

    for (int a = 0; a < _mod_channels; a++) {
        if (a % 4 == 1 || a % 4 == 2) {
            _mod_channel_pan[a] = 1;
        } else {
            _mod_channel_pan[a] = -1;
        }
    }

    _mod_pointer = _mod_pattern_offsets[_mod_order[mod_order_position]];

    _mod_ms_per_tick = _mod_get_tempo_length(_mod_tempo);
}

void run_tracker_loop(audio_sample_t *samples, int number_of_samples) {

    for (int output_sample_number = 0; output_sample_number < number_of_samples; output_sample_number++) {
        int16_t sample_byte = 0;

        uint16_t sample_number = 0;
        uint16_t period = 0;
        uint16_t effect = 0;

        uint16_t param = 0; // TODO is this right?

        if (mod_order_position >= _mod_song_length) {
            mod_order_position = 0;
            _mod_pointer = _mod_pattern_offsets[_mod_order[mod_order_position]];
        }

        if (mod_line < _mod_lines) {
            if (_mod_ticks_counter == 0) {
                bool mod_pattern_delay_encountered = false;
                for (int channel = 0; channel < _mod_channels; channel++) {
                    if (_mod_pattern_delay_finished) {
                        char effect_number = _mod_file[_mod_pointer + 2] & 0xf;  // ssssh copypasta
                        char effect_param = _mod_file[_mod_pointer + 3];
                        if (effect_number == 0xf) {  // set tempo/ticks (checked for all channels for the note delay - fixes the weird behaviour in ode2ptk - hey, that rhymes)
                            if (effect_param < 32) {
                                _mod_ticks = effect_param;
                            } else {
                                _mod_tempo = effect_param;
                                _mod_ms_per_tick = _mod_get_tempo_length(_mod_tempo);
                            }
                        }
                    }
                    _mod_pointer += 4;
                }

                _mod_pointer -= 4 * _mod_channels;

                for (int channel = 0; channel < _mod_channels; channel++) {
                    // difference between self._mod_period and self._mod_raw_period:
                    // self._mod_period is only changed if the period is non-zero
                    // self._mod_raw_period is the raw period value - for example, it's used when checking if there's a sample number and no period... (this usually doesn't need to be touched)

                    _mod_effect_number[channel] = _mod_file[_mod_pointer + 2] & 0xf;
                    _mod_effect_param[channel] = _mod_file[_mod_pointer + 3];

                    if (_mod_pattern_delay_finished) {
                        period = ((_mod_file[_mod_pointer] & 0xf) << 8) + _mod_file[_mod_pointer + 1];  // the period can be changed, even if there's no sample number
                        _mod_raw_period[channel] = period;
                        _mod_raw_period_inc_delay[channel] = period;
                        sample_number = (_mod_file[_mod_pointer] & 0xf0) + (_mod_file[_mod_pointer + 2] >> 4);
                        if (sample_number > _mod_samples_amount) {
                            sample_number = 0;
                        }
                        _mod_port_amount[channel] = 0;
                        _mod_volslide_amount[channel] = 0;
                    } else {
                        sample_number = 0;
                        _mod_raw_period[channel] = 0;
                        _mod_effect_number[channel] = 0;
                        _mod_effect_param[channel] = 0;
                    }

                    // portamento effects MUST be handled here!
                    // otherwise the periods won't be correct (the periods are updated in the code after this)
                    // that's because with the tone portamento, it uses the LAST period as the period to slide from, and then the current period is grabbed after that
                    if (_mod_effect_number[channel] == 0x1) {  // slide up
                        _mod_port_amount[channel] = _mod_effect_param[channel];
                        _mod_port_fine[channel] = false;
                    }
                    if (_mod_effect_number[channel] == 0x2) {  // slide down
                        _mod_port_amount[channel] = 0 - _mod_effect_param[channel];
                        _mod_port_fine[channel] = false;
                    }
                    _mod_tone_sliding[channel] = false;
                    if ((_mod_effect_number[channel] == 0x3 || _mod_effect_number[channel] == 0x5) && _mod_tone_period[channel] > 0) {
                        _mod_tone_sliding[channel] = true;
                    }
                    if (_mod_effect_number[channel] == 0x3) {
                        if (period > 0) {
                            if (_mod_tone_period[channel] > 0) {
                                _mod_tone_sliding[channel] = true;
                            }
                            _mod_tone_period[channel] = _mod_get_finetune_period(period, _mod_finetune_temp[channel]);
                        }
                        if (_mod_effect_param[channel] > 0) {
                            _mod_tone_memory[channel] = _mod_effect_param[channel];
                        }
                    }

                    if (_mod_pattern_delay_finished) {
                        _mod_retrig_speed[channel] = 0;
                    }

                    if (sample_number > 0) {  // finetune check...
                        _mod_finetune_temp[channel] = _mod_samples[sample_number - 1].finetune;
                    }

                    // extended effects are here because the note delay is checked before the sample plays
                    if (_mod_effect_number[channel] == 0xe) {  // extended effects
                        effect = _mod_effect_param[channel] >> 4;
                        param = _mod_effect_param[channel] & 0xf;

                        if (effect == 0xc) {  // note cut
                            if (param == 0) {  // ec0 is equivalent to c00
                                _mod_sample_volume[channel] = 0;
                            } else {
                                if (param >= _mod_ticks) {  // if the cut amount is the same as the ticks per line, the note plays normally
                                    _mod_note_cut_ticks[channel] = -1;
                                } else {
                                    _mod_note_cut_ticks[channel] = param;
                                }
                            }
                        }
                        _mod_note_delay_ticks[channel] = -1;  // no note delay effect, reset it
                        if (effect == 0xd) {  // note delay
                            if (param >= _mod_ticks) {  // if the delay amount is the same as the ticks per line, the note is ignored
                                _mod_note_delay_ticks[channel] = -2;  // pro coder skillz
                            } else {
                                _mod_note_delay_ticks[channel] = param;
                            }
                        }
                        if (effect == 0xa) {  // fine volume slide up
                            _mod_volslide_amount[channel] = param;
                            _mod_volslide_fine[channel] = true;
                        }
                        if (effect == 0xb) {  // fine volume slide down
                            _mod_volslide_amount[channel] = 0 - param;
                            _mod_volslide_fine[channel] = true;
                        }
                        if (effect == 0x1) {  // fine portamento up
                            _mod_port_amount[channel] = param;
                            _mod_port_fine[channel] = true;
                        }
                        if (effect == 0x2) {  // fine portamento down
                            _mod_port_amount[channel] = 0 - param;
                            _mod_port_fine[channel] = true;
                        }
                        if (effect == 0x9) {  // note retrigger
                            if (param > 0) {
                                _mod_retrig_speed[channel] = param;
                                _mod_sample_playing[channel] = true;
                                _mod_sample_position[channel] = 0.0f;
                            }
                        }
                        if (effect == 0x5) {  // set finetune
                            _mod_finetune_temp[channel] = param;
                        }
                        if (effect == 0xf) {  // invert loop
                            if (param == 0) {
                                _mod_invert_loop_speed[channel] = 0;
                            } else {
                                _mod_invert_loop_counter[channel] = 0;
                                _mod_invert_loop_speed[channel] = _mod_funk_table[param];
                            }
                        }
                        int16_t wave_type = param % 4;
                        int16_t wave_retrigger = param % 8 < 4;
                        if (effect == 0x4) {  // vibrato wave type
                            _mod_vibrato_wave[channel] = wave_type;
                            _mod_vibrato_retrigger[channel] = wave_retrigger;
                        }
                        if (effect == 0x7) {  // tremolo wave type
                            _mod_tremolo_wave[channel] = wave_type;
                            _mod_tremolo_retrigger[channel] = wave_retrigger;
                        }
                        if (effect == 0x3) {  // glissando control
                            _mod_glissando[channel] = param > 0;
                        }

                        if (effect == 0x8) {  // set panning
                            if (param == 15) {
                                _mod_channel_pan[channel] = 1;
                            } else {
                                _mod_channel_pan[channel] = ((param - 8) / 8);
                            }
                        }

                        if (effect == 0x6) {  // pattern loop
                            if (param == 0) {  // set loop start
                                _mod_pattern_loop_start[channel] = mod_line;
                            } else {  // loop x amount of times
                                _mod_pattern_loop_end[channel] = mod_line;
                                if (_mod_pattern_loop_counter[channel] == 0) {
                                    _mod_pattern_loop_counter[channel] = param + 1;
                                }
                            }
                        }
                        if (effect == 0xe) {  // pattern delay:
                            _mod_pattern_delay = param;
                        }
                    }

                    if (sample_number > 0) {  // is a sample playing?
                        _mod_invert_loop_counter[channel] = 0;
                        if (_mod_samples[sample_number - 1].length == 0 && _mod_pattern_delay_finished) {   // is the current sample empty?
                            sample_number = 32;  // play an empty "sample"
                        }
                        _mod_sample_number_cued[channel] = sample_number;  // "cue up" the next sample
                        if (_mod_samples[sample_number - 1].loop_start == 0 && _mod_samples[sample_number - 1].loop_length > 2) {  // is this sample looping and does the loop start at 0?
                            if (!_mod_sample_playing[channel]) {  // is there no sample currently playing?
                                _mod_loop_play_full[channel] = true;  // the full sample must be played first
                            }
                        } else {  // not looping
                            if (!_mod_sample_playing[channel]) {
                                _mod_loop_play_full[channel] = false;  // idk if this is correct, half of the loop code is guess work and playing it by ear
                            }
                        }
                        if (_mod_sample_position[channel] == 0.0f) {  // sample hasn't played yet?
                            _mod_sample_number[channel] = sample_number;  // ...play it
                        }
                        // if the sample is empty, none of that code will be executed, so nothing will be played
                        sample_number -= 1;
                        if (_mod_sample_number[channel] > 0 && _mod_raw_period[channel] == 0) {  // sample number, no period?
                            if (_mod_note_delay_ticks[channel] == -1 && sample_number != 31) {  // if there's a note delay, the volume will be set once the counter reaches 0
                                _mod_sample_volume[channel] = _mod_samples[sample_number].volume;
                            }
                        } else if (_mod_sample_number[channel] > 0 && _mod_raw_period[channel] > 0) {  // sample number and period...
                            _mod_sample_offset[channel] = _mod_samples_offset[sample_number];
                            if (!_mod_tone_sliding[channel]) {  // don't reset the sample position or volume if sliding notes
                                if (_mod_note_delay_ticks[channel] == -1) {  // or (self._mod_note_delay_ticks[channel] > 0 and self._mod_samples[sample_number]["loop_length"] > 2 and self._legacy):  # this'll always be -1 unless there's a note delay effect
                                    _mod_sample_playing[channel] = true;

                                    _mod_sample_position[channel] = 0.0f;
                                }
                            }
                            if (_mod_note_delay_ticks[channel] == -1) {  // or (self._mod_note_delay_ticks[channel] > 0 and self._mod_samples[sample_number]["loop_length"] > 2 and self._legacy):
                                _mod_sample_volume[channel] = _mod_samples[sample_number].volume;
                            }
                        }
                        sample_number += 1;
                    } else if (sample_number == 0) {  // no sample number...
                        if (_mod_raw_period[channel] > 0) {  // period, no sample?
                            if (_mod_note_delay_ticks[channel] == -1 && !_mod_tone_sliding[channel]) {
                                _mod_sample_playing[channel] = true;

                                _mod_sample_position[channel] = 0.0f;
                            }
                        }
                    }
                    if (_mod_raw_period[channel] > 0) {  // period, regardless of sample number?
                        if (_mod_samples[_mod_sample_number_cued[channel] - 1].loop_start == 0) {  // i seriously have no clue if this is correct
                            _mod_loop_play_full[channel] = true;  // a period will reset this flag
                        }
                        if (_mod_sample_number[channel] != _mod_sample_number_cued[channel]) {
                            _mod_sample_offset[channel] = _mod_samples_offset[_mod_sample_number_cued[channel] - 1];
                            _mod_sample_position[channel] = 0.0f;
                        }
                        _mod_sample_number[channel] = _mod_sample_number_cued[channel];
                    }

                    if (_mod_effect_number[channel] != 0x3 && period > 0) {  // if there's a slide before a period, this changes it before the slide so it slides to the correct period (slideperiodslideslideperiod)
                        // that comment continues to crack me up
                        // TODO
                        // _mod_tone_period[channel] = _mod_get_finetune_period(period, _mod_finetune_temp[channel]);
                    }

                    if (_mod_tone_period[channel] == 0 && period > 0) {  // nothing to slide from, use the current period
                        _mod_tone_period[channel] = period;
                    }
                    if (period > 0 && !_mod_tone_sliding[channel] && _mod_pattern_delay_finished) {  // the period>0 fixes a bug related to pattern delays, if there's a period on the last channel, the period value will contain that, so without the check all channels will have the same period!
                       int16_t mod_period_temp = 0;
                        // TODO
                        mod_period_temp = _mod_get_finetune_period(period, _mod_finetune_temp[channel]);
                        if (_mod_note_delay_ticks[channel] == -1) {
                            _mod_period[channel] = mod_period_temp;
                        } else {
                            _mod_next_period[channel] = mod_period_temp;
                        }
                        _mod_arp_period[channel] = period;  // are you kidding me, that's all i had to do the entire time, i was faffing around and turns out i was trying to find the finetuned period of a finetuned period, SSCCHHHHEEEEE
                    }
                    if (_mod_sample_volume[channel] > 64) {
                        _mod_sample_volume[channel] = 64;
                    }


                    if (_mod_effect_number[channel] == 0x0) {  // arpeggio
                        if (_mod_effect_param[channel] > 0) {  // 0 means ignore
                            _mod_arp_counter[channel] = 0;  // reset the counter every time the effect is encountered
                            int16_t period_note = _mod_get_period_note(_mod_arp_period[channel]);
                            int16_t sample_finetune = _mod_finetune_temp[channel];
                            int16_t sample_finetune_temp = sample_finetune;
                            bool sample_finetune_temp_changed = false;  // so the finetune isn't repeatedly increased

                            if (_mod_effect_param[channel] >> 4 == 0) {
                                _mod_arp_periods[channel][1] = _mod_extended_periods[sample_finetune][period_note];
                            } else {
                                int16_t period_1 = period_note + (_mod_effect_param[channel] >> 4);  // this actually contains the note number, not the period... ;) (the reason it's the period amount+1 is because there's like this extra "period" containing no note when arpeggiating, causing a "cutting" effect)
                                if (period_1 == _mod_period_amount) {
                                    _mod_arp_periods[channel][1] = 0;  // don't play the note at all
                                } else {
                                    if (period_1 > _mod_period_amount) {
                                        sample_finetune_temp += 1;  // when a wraparound occurs, the finetune is increased by one, because on the amiga, the period table is stored as one long list, so it reaches the lowest note of the finetune next to the one used with the current sample!
                                        sample_finetune_temp %= MOD_EXTENDED_PERIODS_SIZE; // sizeof(_mod_extended_periods); // TODO - is this correct?
                                        sample_finetune_temp_changed = true;
                                        period_1 -= _mod_period_amount;
                                    }
                                    _mod_arp_periods[channel][1] = _mod_extended_periods[sample_finetune_temp][period_1];
                                }
                            }
                            if ((_mod_effect_param[channel] & 0xf) == 0) {
                                _mod_arp_periods[channel][2] = _mod_extended_periods[sample_finetune][period_note];
                            } else {
                                int16_t period_2 = period_note + (_mod_effect_param[channel] & 0xf);
                                if (period_2 == _mod_period_amount) {
                                    _mod_arp_periods[channel][2] = 0;
                                } else {
                                    if (period_2 > _mod_period_amount) {
                                        if (!sample_finetune_temp_changed) {  // no need to set the flag here since it's the last of the 2 periods!
                                            sample_finetune_temp += 1;
                                            sample_finetune_temp %= MOD_EXTENDED_PERIODS_SIZE; // sizeof(_mod_extended_periods); // TODO is this correct?
                                        }
                                        period_2 -= _mod_period_amount;
                                    }
                                    _mod_arp_periods[channel][2] = _mod_extended_periods[sample_finetune_temp][period_2];
                                }
                            }
                            _mod_arp_periods[channel][0] = _mod_extended_periods[sample_finetune][period_note];
                        } else {
                            _mod_arp_periods[channel][0] = 0;
                            _mod_arp_periods[channel][1] = 0;
                            _mod_arp_periods[channel][2] = 0;
                            _mod_arp_counter[channel] = 0;
                        }
                    } else {
                        _mod_arp_periods[channel][0] = 0;
                        _mod_arp_periods[channel][1] = 0;
                        _mod_arp_periods[channel][2] = 0;
                        _mod_arp_counter[channel] = 0;
                    }

                    if (_mod_effect_number[channel] == 0xb) {  // position break
                        _mod_next_position = _mod_effect_param[channel];
                        _mod_position_break = true;
                    }
                    if (_mod_effect_number[channel] == 0xd) {  // line break
                        _mod_next_line = (((_mod_effect_param[channel] >> 4) * 10) + (_mod_effect_param[channel] & 0xf));
                        if (_mod_next_line_offset && mod_pattern_delay_encountered) {  // this ensures the line addition only happens if the line break is ALONGSIDE a pattern delay
                            _mod_next_line_offset = false;
                            _mod_next_line += 1;
                            if (_mod_next_line > 63) {
                                _mod_next_line = 0;
                                mod_order_position += 1;
                            }
                        }
                        _mod_line_break = true;
                    }

                    // if not estimating_length:
                    if (_mod_effect_number[channel] == 0x8) {  // set panning
                        if (_mod_effect_param[channel] == 255) {
                            _mod_channel_pan[channel] = 1;
                        } else {
                            _mod_channel_pan[channel] = (_mod_effect_param[channel] - 128) / 128;
                        }
                    }
                    if ((_mod_effect_number[channel] == 0xa || _mod_effect_number[channel] == 0x5 || _mod_effect_number[channel] == 0x6) && _mod_pattern_delay_finished) {  // volume slide/ + tone portamento/ + vibrato (volume slide doesn't have any memory)
                        _mod_volslide_fine[channel] = false;
                        if (_mod_effect_param[channel] >= 0x10) {  // slide up
                            _mod_volslide_amount[channel] = _mod_effect_param[channel] >> 4;
                        } else {  // slide down
                            _mod_volslide_amount[channel] = 0 - _mod_effect_param[channel];
                        }
                    }
                    if (_mod_effect_number[channel] == 0xc) {  // set volume
                        if (_mod_sample_number[channel] == 32) {
                            _mod_sample_volume[channel] = 0;
                        } else {
                            _mod_sample_volume[channel] = _mod_effect_param[channel];
                            if (_mod_sample_volume[channel] > 64) {
                                _mod_sample_volume[channel] = 64;
                            }
                        }
                    }

                    // the offset effect has a very specific behaviour in protracker:
                    // * only change the offset if the effect is either on its own or alongside a sample number/period
                    // * only play a sample with the offset if either:
                    //     * it's a period on its own
                    //     * it's a period and a sample number alongside an offset effect
                    //     * there's no tone portamento currently happening
                    _mod_offset_delay_flag[channel] = false;
                    if (_mod_effect_number[channel] == 0x9) {  // set offset
                        if (_mod_effect_param[channel] > 0) {
                            _mod_offset_memory[channel] = _mod_effect_param[channel] * 256;  // it's * 256 NOT 255!!!
                            if (_mod_offset_memory[channel] > _mod_samples[_mod_sample_number[channel] - 1].length) {
                                _mod_offset_memory[channel] = _mod_samples[_mod_sample_number[channel] - 1].length;
                            }
                        }
                    }
                    if (_mod_raw_period[channel] > 0 && sample_number > 0 && _mod_effect_number[channel] != 0x9) {
                        _mod_offset_flag[channel] = false;
                    } else if ((_mod_raw_period[channel] == 0 && sample_number > 0 && _mod_effect_number[channel] == 0x9) || (_mod_raw_period[channel] > 0 && sample_number > 0 && _mod_effect_number[channel] == 0x9)) {
                        _mod_offset_flag[channel] = true;
                    }
                    if (((_mod_raw_period[channel] > 0 && sample_number == 0 && _mod_effect_number[channel] != 0x9) || (_mod_raw_period[channel] > 0 && sample_number > 0 && _mod_effect_number[channel] == 0x9) || (_mod_raw_period[channel] > 0 && _mod_effect_number[channel] == 0x9)) && !_mod_tone_sliding[channel]) {
                        if (_mod_offset_flag[channel]) {
                            if (_mod_note_delay_ticks[channel] == -1) {
                                _mod_sample_position[channel] = (double)_mod_offset_memory[channel];
                            } else {
                                _mod_offset_delay_flag[channel] = true;
                            }
                        }
                    }
                    // vibrato/tremolo

                    _mod_vibrato[channel] = false;
                    _mod_tremolo[channel] = false;
                    int16_t memory = 0;
                    if (_mod_effect_number[channel] == 0x4) {  // vibrato
                        memory = _mod_vibrato_memory[channel];
                    } else if (_mod_effect_number[channel] == 0x7) {  // tremolo
                        memory = _mod_tremolo_memory[channel];
                    }

                    if (_mod_raw_period[channel] > 0) {  // if there's a period...
                        if (!_mod_vibrato[channel]) {  // ...and there's no vibrato...
                            if (_mod_vibrato_retrigger[channel]) {
                                _mod_vibrato_counter[channel] = 0;  // ...reset the counter, otherwise the note will play slightly out of tune
                                _mod_vibrato_offset[channel] = 0;
                            }
                        }
                        if (!_mod_tremolo[channel]) {
                            if (!_mod_tremolo_retrigger[channel]) {
                                _mod_tremolo_counter[channel] = 0;
                                _mod_tremolo_offset[channel] = 0;
                            }
                        }
                    }

                    if (_mod_effect_number[channel] == 0x4 || _mod_effect_number[channel] == 0x7) {  // vibrato/tremolo
                        if (_mod_effect_param[channel] > 0) {
                            if (_mod_effect_param[channel] >> 4 == 0) {  // speed continue (4xY)
                                memory = (memory & 0xf0) | (_mod_effect_param[channel] & 0xf);
                            } else if ((_mod_effect_param[channel] & 0xf) == 0) {  // depth continue (4Xy)
                                memory = (_mod_effect_param[channel] & 0xf0) | (memory & 0xf);
                            } else {   // speed and depth (4XY)
                                memory = _mod_effect_param[channel];
                            }
                        }
                    }
                    if (_mod_effect_number[channel] == 0x4) {  // vibrato
                        _mod_vibrato_memory[channel] = memory;
                    } else if (_mod_effect_number[channel] == 0x7) {  // tremolo
                        _mod_tremolo_memory[channel] = memory;
                        _mod_tremolo[channel] = true;
                    }

                    if (_mod_effect_number[channel] == 0x4 || _mod_effect_number[channel] == 0x6) {  // vibrato/volslide + vibrato
                        _mod_vibrato[channel] = true;
                        if (_mod_raw_period[channel] > 0) {
                            if (_mod_vibrato_retrigger[channel]) {
                                _mod_vibrato_counter[channel] = 0;
                            }
                        }
                    }

                    if (_mod_effect_number[channel] == 0x3 && _mod_raw_period[channel] > 0 && _mod_samples[_mod_sample_number[channel] - 1].length > 0) {
                        _mod_sample_playing[channel] = true;

                    }

                    // i was finding the finetuned version of a finetuned period... again
                    // ...words can't describe the way i exhaled when i realized this

                    if (_mod_pattern_delay_finished) {
                        _mod_pointer += 4;  // next channel
                    }
                }

                // channels finished
            }


            // while self._mod_ticks_counter < self._mod_ms_per_tick * self._mod_ticks:
            _mod_ticks_counter_actual_previous = _mod_ticks_counter_actual;
            _mod_ticks_counter_actual = (int16_t)((_mod_ticks_counter / (_mod_ms_per_tick * _mod_ticks)) * _mod_ticks);

            for (int channel = 0; channel < _mod_channels; channel++) {
                if (_mod_ticks_counter_actual_previous != _mod_ticks_counter_actual || _mod_ticks_counter == 0) {  // on every tick (including the first)
                    if (_mod_retrig_speed[channel] > 0) {
                        if (_mod_ticks_counter_actual % _mod_retrig_speed[channel] == 0) {
                            _mod_sample_playing[channel] = true;  // retrigger on all ticks

                            _mod_sample_position[channel] = 0.0f;
                        }
                    }
                    bool fine_condition = _mod_ticks_counter_actual > 0;
                    if (_mod_volslide_fine[channel]) {
                        fine_condition = _mod_ticks_counter_actual == 0;  // only fineslide on the first tick
                    }
                    if (fine_condition) {
                        if (_mod_volslide_amount[channel] >= 0) {
                            _mod_sample_volume[channel] += _mod_volslide_amount[channel];
                            if (_mod_sample_volume[channel] > 65) {
                                _mod_sample_volume[channel] = 65;
                            }
                        } else {
                            _mod_sample_volume[channel] += _mod_volslide_amount[channel];
                            if (_mod_sample_volume[channel] < 0) {
                                _mod_sample_volume[channel] = 0;
                            }
                        }
                    }

                    fine_condition = _mod_ticks_counter_actual > 0;
                    if (_mod_port_fine[channel]) {
                        fine_condition = _mod_ticks_counter == 0;  // only fineslide on the first tick
                    }
                    if (_mod_port_amount[channel] != 0 && fine_condition) {  // portamento happening?
                        _mod_period[channel] -= _mod_port_amount[channel];
                    }
                    if (_mod_tone_sliding[channel] && _mod_ticks_counter_actual > 0) {  // don't slide on the first tick
                        if (_mod_period[channel] < _mod_tone_period[channel] - _mod_tone_memory[channel]) {  // first note higher than second note?
                            _mod_period[channel] += _mod_tone_memory[channel];
                        } else if (_mod_period[channel] > _mod_tone_period[channel] + _mod_tone_memory[channel]) { // second note higher than first note?
                            _mod_period[channel] -= _mod_tone_memory[channel];
                        } else {
                            _mod_period[channel] = _mod_tone_period[channel];
                        }
                    }

                    if (_mod_period[channel] > 0) {
                        if (_mod_glissando[channel]) {
                            _mod_frequency[channel] = _mod_get_frequency(_mod_get_closest_period(_mod_period[channel], _mod_samples[sample_number].finetune));
                        } else {
                            if (_mod_arp_periods[channel][0] == 0 && _mod_arp_periods[channel][1] == 0 && _mod_arp_periods[channel][2] == 0) {  // no arpeggio?
                                _mod_frequency[channel] = _mod_get_frequency(_mod_period[channel] + _mod_vibrato_offset[channel]);
                            } else {
                                if (_mod_arp_periods[channel][_mod_arp_counter[channel]] > 0) {
                                    _mod_frequency[channel] = _mod_get_frequency(_mod_arp_periods[channel][_mod_arp_counter[channel]]);
                                } else {
                                    _mod_frequency[channel] = 0;
                                }
                            }
                        }
                    }
                    if (_mod_arp_periods[channel][0] != 0 && _mod_arp_periods[channel][1] != 0 && _mod_arp_periods[channel][2] != 0) {
                        _mod_arp_counter[channel] += 1;
                        if (_mod_arp_counter[channel] > 2) {
                            _mod_arp_counter[channel] = 0;
                        }
                    }
                }

                sample_number = _mod_sample_number[channel];
                if (sample_number > 0) {
                    sample_number -= 1;
                    if (_mod_samples[sample_number].loop_length <= 2) {  // sample isn't looping
                        if (((int)_mod_sample_position[channel]) > _mod_samples[sample_number].length - 1 || _mod_sample_position[channel] < 0.0f) {  // reached end of sample?
                            _mod_sample_playing[channel] = false;  // not looping, end sample

                        }
                    } else {  // sample is looping
                        if (_mod_loop_play_full[channel]) {  // the current sample's loop begins at 0, play the whole thing first
                            if (((int)_mod_sample_position[channel]) > _mod_samples[sample_number].length) {  // reached end?
                                _mod_loop_play_full[channel] = false;  // sample has played in full
                                if (_mod_samples[_mod_sample_number_cued[channel] - 1].loop_length <= 2) {  // is the cued sample looping?
                                    _mod_sample_playing[channel] = false;  // if not, stop playback
                                }
                                _mod_sample_number[channel] = _mod_sample_number_cued[channel];  // idk if this is technically correct
                                _mod_sample_offset[channel] = _mod_samples_offset[_mod_sample_number_cued[channel] - 1];
                                _mod_sample_position[channel] = (double)_mod_samples[_mod_sample_number_cued[channel] - 1].loop_start;
                            }
                        } else {  // sample has either played in full, or the loop begins after 0
                            if (((int)_mod_sample_position[channel]) > _mod_samples[sample_number].loop_length + _mod_samples[sample_number].loop_start) {  // reached loop point?
                                _mod_sample_position[channel] -= (double)_mod_samples[sample_number].loop_length;  // loop back
                                // it's not possible to simply set the position to the loop start, because the sample stepping accuracy will be lost, especially with higher notes
                                if (_mod_sample_number[channel] != _mod_sample_number_cued[channel]) {  // reached the loop end... is the currently looping sample number different to the cued one?
                                    if (_mod_samples[_mod_sample_number_cued[channel] - 1].loop_length > 2) {  // is the cued sample looping?
                                        if (_mod_sample_number_cued[channel] == 32) {
                                            _mod_sample_number[channel] = _mod_sample_number_cued[channel];
                                            _mod_sample_volume[channel] = 0;
                                        } else {
                                            _mod_sample_number[channel] = _mod_sample_number_cued[channel];
                                            _mod_sample_offset[channel] = _mod_samples_offset[_mod_sample_number_cued[channel] - 1];
                                            _mod_sample_position[channel] = (double)_mod_samples[_mod_sample_number_cued[channel] - 1].loop_start;
                                        }
                                    } else {  // cued sample isn't looping, so stop playback altogether
                                        _mod_sample_playing[channel] = false;
                                        _mod_sample_number[channel] = _mod_sample_number_cued[channel];
                                    }
                                }
                            }
                        }
                    }
                }

                if (_mod_ticks_counter_actual_previous != _mod_ticks_counter_actual) {  // a tick has occured
                    // because of the condition above, the first tick will be missed entirely, which is the correct behaviour
                    if (_mod_invert_loop_speed[channel] > 0) {
                        _mod_invert_loop_counter[channel] += _mod_invert_loop_speed[channel];
                        if (_mod_invert_loop_counter[channel] > 127) {
                            _mod_invert_loop_counter[channel] = 0;
                            _mod_invert_loop_position[channel] += 1;
                            if (_mod_invert_loop_position[channel] > _mod_samples[sample_number].loop_length + _mod_samples[sample_number].loop_start - 1) {
                                _mod_invert_loop_position[channel] = 0;
                            }

                            // TODO - this doesn't make any sense!
                            // int16_t sample_unsigned = (_mod_file[_mod_samples_offset[sample_number] + _mod_invert_loop_position[channel]] + 128) & 255;  // convert the sample byte to unsigned
                            // sample_unsigned = ~sample_unsigned & 255 ; // find the bitwise not of the byte
                            // sample_unsigned = (sample_unsigned + 128) & 255;  // convert it back to signed
                            // _mod_file[_mod_samples_offset[sample_number] + _mod_invert_loop_position[channel]] = sample_unsigned;
                        }
                    }

                    int16_t counter = 0;
                    int16_t memory = 0;
                    int16_t wave_type = 0;
                    if (_mod_vibrato[channel] || _mod_tremolo[channel]) {
                        if (_mod_vibrato[channel]) {
                            counter = _mod_vibrato_counter[channel];
                            memory = _mod_vibrato_memory[channel];
                            wave_type = _mod_vibrato_wave[channel];
                        } else {
                            counter = _mod_tremolo_counter[channel];
                            memory = _mod_tremolo_memory[channel];
                            wave_type = _mod_tremolo_wave[channel];
                        }
                        int16_t offset = 0;
                        int16_t depth = memory & 0xf;
                        if (wave_type == 0) {  // sine
                            offset = (_mod_sine_table[counter] * depth) / 128;
                        }
                        if (wave_type == 1) {  // ramp down
                            offset = ((counter - 32) * 8 * depth) / 128;
                        }
                        // the random waveform isn't implemented in protracker 2.3, square is used instead
                        if (wave_type == 3) {  // and not self._legacy:  # random
                            // offset = random.randint(0 - depth, depth);
                            offset = (int16_t)(get_rand_32() % (depth * 2) - depth);
                        }

                        if (_mod_vibrato[channel]) {
                            _mod_vibrato_offset[channel] = offset;
                            _mod_vibrato_counter[channel] += memory >> 4;

                            _mod_vibrato_counter[channel] = _mod_vibrato_counter[channel] % MOD_SINE_TABLE_SIZE; //  sizeof(_mod_sine_table);
                        } else {
                            _mod_tremolo_offset[channel] = offset;
                            _mod_tremolo_counter[channel] += memory >> 4;

                            _mod_tremolo_counter[channel] = _mod_tremolo_counter[channel] % MOD_SINE_TABLE_SIZE; // sizeof(_mod_sine_table);
                        }
                    }
                    if (_mod_note_cut_ticks[channel] >= 0) {  // note actually cutting?
                        _mod_note_cut_ticks[channel] -= 1;
                        if (_mod_note_cut_ticks[channel] == 0) {
                            _mod_note_cut_ticks[channel] = -1;
                            _mod_sample_volume[channel] = 0;
                        }
                    }
                    // despite the name, the note cut doesn't actually cut at all, it just changes the volume to 0
                    // if you put a sample number on the same line as a note cut, the volume will open up before being cut by the effect
                    if (_mod_note_delay_ticks[channel] >= 0) {  // note delayed?
                        _mod_note_delay_ticks[channel] -= 1;
                        if (_mod_note_delay_ticks[channel] == 0) {  // note delay finished?
                            _mod_note_delay_ticks[channel] = -1;
                            _mod_period[channel] = _mod_next_period[channel];  // just change the period without restarting the sample
                            _mod_frequency[channel] = _mod_get_frequency(_mod_period[channel]);
                            if (_mod_samples[sample_number].loop_length <= 2) {  // sample NOT looping?
                                if (_mod_offset_delay_flag[channel]) {
                                    _mod_sample_position[channel] = (double)_mod_offset_memory[channel];
                                } else {
                                    _mod_sample_position[channel] = 0.0f;  // sample isn't looping, so start it from the beginning
                                }
                            }
                            _mod_sample_playing[channel] = true;  // spent over an hour trying to figure out why this didn't work... turns out THIS LINE was in the wrong place... SSSSSSCCCCCCHHHHSSSSHHHHH

                            _mod_sample_volume[channel] = _mod_samples[sample_number].volume;
                        }
                    } else if (_mod_note_delay_ticks[channel] == -2) {  // previously specified delay command greater than the ticks per line?
                        _mod_note_delay_ticks[channel] = -1;  // the note didn't play, so reset tick counter
                        // this works because there are explicit checks to only play the note if the tick counter has reached -1!!
                    }
                }

                if (_mod_sample_offset[channel] == 0) {
                    _mod_sample_volume[channel] = 0;  // slightly janky way of not playing samples if no offset is specified!
                }

                double sample_step_rate = (double)_mod_frequency[channel] / (double)_sample_rate;

                // int16_t original_sample_byte = 0;

                uint32_t sample_byte_position = 0;
                if (_mod_sample_playing[channel]) {  // and (self._render_file is None or not self._render_channels or channel == channel_current):
                    sample_byte_position = (uint32_t)(_mod_sample_offset[channel] + ((uint32_t)_mod_sample_position[channel]));
                    if (sample_byte_position > _mod_file_size - 1) {
                        sample_byte_position = _mod_file_size - 1;
                    }

                    sample_byte = (_mod_file[sample_byte_position] + 128) & 255;  // sample byte converted to an unsigned value
                    // sample_byte = _mod_file[sample_byte_position] & 255;  // sample byte converted to an unsigned value
                    // original_sample_byte = sample_byte;

                    double sample_byte_f = (sample_byte - 128) / 128.0;  // convert to a value between -1 and 1

                    double volume = (double)(_mod_sample_volume[channel] + _mod_tremolo_offset[channel]);
                    if (volume > 64) {
                        volume = 64;
                    }
                    if (volume < 0) {
                        volume = 0;
                    }
                    volume /= 64.0;
                    volume *= _amplify;
                    sample_byte_f *= volume;
                    sample_byte_f /= _mod_channels;  // it makes way more sense to reduce the volume per-channel instead of overall
                    sample_byte = (int16_t)(sample_byte_f * 32768);
                    _mod_sample_position[channel] += sample_step_rate;

                } else {
                    sample_byte = 0;
                    // original_sample_byte = 0;
                }

                _mod_channel_byte[channel] = sample_byte;
            }

            // printf("%03d %03d: % 4d % 4d % 4d % 4d\n", mod_order_position, mod_line, _mod_channel_byte[0], _mod_channel_byte[1], _mod_channel_byte[2], _mod_channel_byte[3]);


            int32_t channel_sum_left = 0;
            int32_t channel_sum_right = 0;

            int32_t channel_byte;

            // for counter, channel_byte in enumerate(self._mod_channel_byte):
            for (int channel = 0; channel < _mod_channels; channel++) {
                channel_byte = _mod_channel_byte[channel];

                // channel_byte_panned = _get_panned_bytes(channel_byte, _mod_channel_pan[channel]);
                channel_sum_left += _get_panned_bytes_left(channel_byte, _mod_channel_pan[channel]) * 2;
                channel_sum_right += _get_panned_bytes_right(channel_byte, _mod_channel_pan[channel]) * 2;
            }

            if (channel_sum_left > 32767) {
                channel_sum_left = 32767;
            }
            if (channel_sum_left < -32768) {
                channel_sum_left = 32768;
            }
            if (channel_sum_right > 32767) {
                channel_sum_right = 32767;
            }
            if (channel_sum_right < -32768) {
                channel_sum_right = -32768;
            }

            // TODO - this doesn't make sense - we already have signed int16_t (in int32_t) - why then do lift all sums by 32768 x 2?
            // channel_sum_left += 32768;
            // channel_sum_right += 32768;
            // channel_sum_left = (channel_sum_left + 32768) & 65535;
            // channel_sum_right = (channel_sum_right + 32768) & 65535;

            // channel_sum_stereo = channel_sum_left | (channel_sum_right << 16);

            // TODO here put values in HDMI buffer!!!
            // TODO don't mis this TODO!!!
            // self._stream.write(channel_sum_stereo.to_bytes(length=4, byteorder="little"));

            samples[output_sample_number].left = channel_sum_left;
            samples[output_sample_number].right = channel_sum_right;
            // printf("play: % 7d % 7d\n", channel_sum_left, channel_sum_right);

            _mod_ticks_counter += 1;
            // self._mod_bytes_rendered += 1

            if (_mod_ticks_counter >= _mod_ms_per_tick * _mod_ticks) {
                _mod_ticks_counter = 0;
                _mod_ticks_counter_actual = 0;  // the actual tick counter (e.g. by default this'll be from 0-5)
                _mod_ticks_counter_actual_previous = 0;

                mod_looped = false;  // it only makes sense to add one loop at a time... this also fixes some duplicate loop errors
                if (_mod_pattern_delay == 0) {
                    if (_mod_position_break) {
                        if (!_mod_line_break) {  // position break on its own?
                            _mod_next_line = 0;  // if so, reset to beginning of pattern
                            if (_mod_next_position == mod_order_position) {  // if a position breaks to itself without a line break, that counts as a loop
                                _mod_current_loop += 1;
                                mod_looped = true;
                            }
                        }
                        _mod_pointer = _mod_pattern_offsets[_mod_order[_mod_next_position]] + (_mod_next_line * 4 * _mod_channels);
                        mod_order_position = _mod_next_position;  // change current order
                        mod_line = 0;  // reset line COUNTER
                    } else {
                        mod_line += 1;
                    }

                    // there's one pattern loop per channel!!
                    // bool any_pattern_loops = false;
                    for (int channel = 0; channel < _mod_channels; channel++) {
                        if (_mod_pattern_loop_start[channel] >= 0) {
                            if (_mod_pattern_loop_counter[channel] > 0 && mod_line - 1 == _mod_pattern_loop_end[channel]) {
                                mod_line = _mod_pattern_loop_start[channel];
                                _mod_pointer = _mod_pattern_offsets[_mod_order[mod_order_position]] + (mod_line * 4 * _mod_channels);
                                _mod_pattern_loop_counter[channel] -= 1;
                                if (_mod_pattern_loop_counter[channel] == 0) {
                                    _mod_pattern_loop_start[channel] = -1;
                                    mod_line = _mod_pattern_loop_end[channel] + 1;
                                    _mod_pattern_loop_end[channel] = -1;
                                    _mod_pointer = _mod_pattern_offsets[_mod_order[mod_order_position]] + (mod_line * 4 * _mod_channels);
                                }
                            }
                        }
                    }
                    if (_mod_line_break) {
                        mod_line = _mod_next_line;
                        _mod_pointer = _mod_pattern_offsets[_mod_order[mod_order_position]] + (_mod_next_line * 4 * _mod_channels);
                    }
                    _mod_position_break = false;
                    _mod_line_break = false;
                }
                if (_mod_pattern_delay > 0) {
                    _mod_pattern_delay_finished = false;
                    _mod_pattern_delay -= 1;
                } else {
                    _mod_pattern_delay_finished = true;
                }
            }
        }

        // =========================================================================================================================================
        // END OF PATTERN!!!

        if (mod_line >= _mod_lines) {  // if self.mod_line < self._mod_lines:
            if (!_mod_line_break) {  // position breaks reset the line anyway
                mod_line = 0;
            }
            if (_mod_song_length > 1) {
                mod_order_position += 1;
                if (mod_order_position == _mod_song_length) {  // reached the very last order?
                    mod_order_position = 0;
                    _mod_pointer = _mod_pattern_offsets[_mod_order[0]];
                    mod_line = 0;
                    if (!mod_looped) {
                        mod_looped = true;
                        _mod_current_loop += 1;
                    }
                }
            } else {
                if (!mod_looped) {
                    mod_looped = true;
                    _mod_current_loop += 1;
                }
            }
            _mod_pointer = _mod_pattern_offsets[_mod_order[mod_order_position]];
        }
    }
}
