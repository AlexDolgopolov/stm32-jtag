#ifndef JTAG_FRONT_H
#define JTAG_FRONT_H

#include "stdint.h"

uint32_t read_reg(uint16_t regno);
uint32_t read_mem(uint32_t address);
void write_reg(uint16_t regno, uint32_t regval);
void write_mem(uint32_t address, uint32_t regval);
void halt();
void step();
void resume();
void wait_halt();
void reset();
void set_breakpoint(uint32_t address);

#endif