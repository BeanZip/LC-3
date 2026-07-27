#pragma once

#include "mem.h"
#include <stdint.h>

enum {
  FL_POS = 1 << 0,
  FL_ZRO = 1 << 1,
  FL_NEG = 1 << 2,
};

typedef struct {
  uint16_t reg[8];
  uint16_t pc;
  uint16_t condition_flag;
} Registers;

void execute(Registers *reg, Memory *memory);
