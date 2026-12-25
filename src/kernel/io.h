#ifndef IO_H
#define IO_H

#include <stdint.h>

void outb(uint16_t port, uint8_t value);
uint8_t inb(uint16_t port);

void io_outb(uint16_t port, uint8_t value);
uint8_t io_inb(uint16_t port);
void wait(uint32_t ms);

#endif /* IO_H */
