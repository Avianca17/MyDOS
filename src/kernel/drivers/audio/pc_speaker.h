#ifndef PCSPEAKER_H
#define PCSPEAKER_H

#include <io.h>
#include <stdint.h>

void pc_speaker_start_tone(uint32_t freq);
void pc_speaker_stop(void);
void pc_speaker_beep(void);
void pc_speaker_play_freq(uint32_t freq, uint32_t duration_ms);

#endif // PCSPEAKER_H