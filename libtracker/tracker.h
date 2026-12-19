#include <stdlib.h>

#include "pico/stdlib.h"
#include "hstx_packet.h"


extern uint16_t mod_line;
extern uint16_t mod_order_position;


void setup_song(char *mod_file, uint32_t mod_file_size);

void run_tracker_loop(audio_sample_t *samples, int number_of_samples);

