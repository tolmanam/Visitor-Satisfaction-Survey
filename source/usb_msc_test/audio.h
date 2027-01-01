#ifndef AUDIO_H_
#define AUDIO_H_

#include <stdbool.h>
#include <stddef.h>

void audio_init(void);
void audio_task(void);
bool audio_is_playing(void);
size_t audio_pick_random(void);
const char *audio_preset_name(size_t idx);
void audio_play_preset(size_t idx);
size_t audio_preset_count(void);

#endif
