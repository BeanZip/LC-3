#pragma once

#include "mem.h"
#include <stdint.h>

enum {
  FL_POS = 1 << 0,
  FL_ZRO = 1 << 1,
  FL_NEG = 1 << 2,
};

enum {
  TRAP_GETC = 0x20,
  TRAP_OUT = 0x21,
  TRAP_PUTS = 0x22,
  TRAP_IN = 0x23,
  TRAP_PUTSP = 0x24,
  TRAP_HALT = 0x25
};

enum { MR_KBSR = 0xFE00, MR_KBDR = 0xFE02 };

typedef struct {
  uint16_t reg[8];
  uint16_t pc;
  uint16_t condition_flag;
} Registers;

uint16_t sign_extend(uint16_t x, int bit_count);
void update_flags(Registers *reg, uint16_t r);
void execute(Registers *reg, Memory *memory);
