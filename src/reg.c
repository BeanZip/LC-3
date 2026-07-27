#include "../include/reg.h"
#include "../include/mem.h"
#include "../include/opcodes.h"
#define PC_START 0x3000

uint16_t sign_extend(uint16_t x, int bit_count) {
  if ((x >> (bit_count - 1)) & 1) {
    x |= (0xFFFF << bit_count);
  }
  return x;
}

void update_flags(Registers *reg, uint16_t r) {
  reg->condition_flag = (reg->reg[r] == 0)    ? FL_ZRO
                        : (reg->reg[r] >> 15) ? FL_NEG
                                              : FL_POS;
}

void execute(Registers *reg, Memory *memory) {
  reg->condition_flag = FL_ZRO;
  reg->pc = PC_START;

  int running = 1;
  while (running) {
    uint16_t instr = read_memory(memory, reg->pc);
    uint16_t op = instr >> 12;

    switch (op) {
    case OP_ADD: {
      reg->reg[0] = (instr >> 9) & 0x7;
      reg->reg[1] = (instr >> 6) & 0x7;
      uint16_t imm_flag = (instr >> 5) & 0x1;

      if (imm_flag) {
        uint16_t imm5 = sign_extend(instr & 0x1F, 5);
        reg->reg[0] = reg->reg[1] + imm5;
      } else {
        reg->reg[2] = instr & 0x7;
        reg->reg[0] = reg->reg[1] + reg->reg[2];
      }
      update_flags(reg, reg->reg[0]);
    } break;
    case OP_AND: {
      reg->reg[0] = (instr >> 9) & 0x7;
      reg->reg[1] = (instr >> 6) & 0x7;
      uint16_t imm_flag = (instr >> 5) & 0x1;

      if (imm_flag) {
        uint16_t imm5 = sign_extend(instr & 0x1F, 5);
        reg->reg[0] = reg->reg[1] & imm5;
      } else {
        reg->reg[2] = instr & 0x7;
        reg->reg[0] = reg->reg[1] & reg->reg[2];
      }
      update_flags(reg, reg->reg[0]);
      break;
    }
    }
  }
}
