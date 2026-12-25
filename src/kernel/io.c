
#include <io.h>

#define PIT_CH0_DATA 0x40u
#define PIT_CMD_PORT 0x43u
#define PIT_CH0_MODE0_LH 0x30u
#define PIT_CH0_LATCH 0x00u
#define PIT_FREQ_HZ 1193182u
#define PIT_TICKS_1MS 1193u

void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void io_outb(uint16_t port, uint8_t value)
{
    outb(port, value);
}

uint8_t io_inb(uint16_t port)
{
    return inb(port);
}

void wait(uint32_t ms)
{
    const uint16_t ticks = PIT_TICKS_1MS;

    /*
        uint32_t i = 0; --> Start a ms counter at 0
        i < ms; --> Is `i` less than ms? If so keep looping
        ++i --> Increment `i` by one at the end and repeat the loop
    */
    for (uint32_t i = 0; i < ms; ++i)
    {
        outb(PIT_CMD_PORT, PIT_CH0_MODE0_LH);                // Configure channel 0, send low byte then high byte, use Mode 0 (one-shot countdown)
        outb(PIT_CH0_DATA, (uint8_t)(ticks & 0xFFu));        // Send the low byte of `ticks` to CH0's data port
        outb(PIT_CH0_DATA, (uint8_t)((ticks >> 8) & 0xFFu)); // Send the high byte of `ticks` to port 0x40, loading the full 16-bit value and starting countdown
        // REMINDER: (ticks & 0xFFu) masks the low bits, and ((ticks >> 8) & 0xFFu) kind of switches the twos positions so it masks the high bits

        for (;;)
        {
            outb(PIT_CMD_PORT, PIT_CH0_LATCH); // Latch channel 0's current count

            uint8_t low = inb(PIT_CH0_DATA);  // Read 1, gives bits 0-7
            uint8_t high = inb(PIT_CH0_DATA); // Read 2, gives bits 8-15

            uint16_t remaining = (uint16_t)(((uint16_t)high << 8) | low); // Combine high and low bytes into current 16-bit count and force uint16_t

            if (remaining == 0u || remaining > ticks) // Stop waiting if count hit 0 or wrapped past the starting tick count
            {
                break;
            }
            __asm__ volatile("pause");
        }
    }
}