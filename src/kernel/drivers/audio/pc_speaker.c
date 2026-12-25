#include "pc_speaker.h"

#define PIT_MAX_DIVISOR 0xFFFFu
#define PIT_BASE_CLOCK_HZ 1193180u
#define PIT_CMD_PORT 0x43u
#define PIT_CH2_DATA_PORT 0x42u
#define PIT_CH2_SQUARE_WAVE 0xB6u
#define PIT_BYTE_MASK 0xFFu
#define PC_SPEAKER_PORT 0x61u
#define PC_SPEAKER_ENABLE_BIT 0x03u

void pc_speaker_start_tone(uint32_t freq) // freq = Frequency in Hertz
{
    if (freq == 0 || freq > PIT_BASE_CLOCK_HZ) // check for invalid frequency values
    {
        return; // Invalid frequency, do nothing
    }

    uint32_t divisor = PIT_BASE_CLOCK_HZ / freq; // calculate the divisor for the desired frequency

    if (divisor > PIT_MAX_DIVISOR) // if divisor is too large, set it to the maximum value
    {
        divisor = PIT_MAX_DIVISOR;
    }

    // Now send the divisor to PIT channel 2
    outb(PIT_CMD_PORT, PIT_CH2_SQUARE_WAVE);                     // Set PIT channel 2 to square wave mode
    outb(PIT_CH2_DATA_PORT, (uint8_t)(divisor & PIT_BYTE_MASK)); // Send the low byte of the divisor for the desired frequency
    outb(PIT_CH2_DATA_PORT, (uint8_t)(divisor >> 8));            // Send the high byte of the divisor for the desired frequency

    // Enable the PC speaker by setting the appropriate bits in port 0x61
    uint8_t speaker = inb(PC_SPEAKER_PORT);                 // Read the current state of the PC speaker port
    outb(PC_SPEAKER_PORT, speaker | PC_SPEAKER_ENABLE_BIT); // Set the bits to enable the PC speaker
}

void pc_speaker_stop(void)
{
    // Disable the PC speaker by clearing the appropriate bits in port 0x61
    uint8_t speaker = inb(PC_SPEAKER_PORT);                  // Read the current state of the PC speaker port
    outb(PC_SPEAKER_PORT, speaker & ~PC_SPEAKER_ENABLE_BIT); // Clear the bits to disable the PC speaker
}

void pc_speaker_beep(void)
{
    pc_speaker_start_tone(440); // Start a tone at 440 Hz (A4)
    wait(500);                  // Delay it a bit so we hear the tone
    pc_speaker_stop();          // Stop the tone
}

void pc_speaker_play_freq(uint32_t freq, uint32_t duration_ms)
{
    pc_speaker_start_tone(freq); // Start the tone at the specified frequency
    wait(duration_ms);
    pc_speaker_stop(); // Stop the tone
}