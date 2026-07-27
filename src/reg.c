#include "../include/reg.h"

#define PC_START 0x3000

void execute(Registers *reg, Memory *memory) {
  reg->condition_flag = FL_ZRO;
  reg->pc = PC_START;
}
