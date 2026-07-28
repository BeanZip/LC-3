#include "../include/reg.h"
#include "../include/mem.h"
#include "../include/opcodes.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <conio.h>
#endif
#define PC_START 0x3000

uint16_t sign_extend(uint16_t x, int bit_count)
{
  if ((x >> (bit_count - 1)) & 1)
  {
    x |= (0xFFFF << bit_count);
  }
  return x;
}

void update_flags(Registers *reg, uint16_t r)
{
  reg->condition_flag = (reg->reg[r] == 0)    ? FL_ZRO
                        : (reg->reg[r] >> 15) ? FL_NEG
                                              : FL_POS;
}

void execute(Registers *reg, Memory *memory)
{
  reg->condition_flag = FL_ZRO;
  reg->pc = PC_START;

  int running = 1;
  while (running)
  {
    uint16_t instr = read_memory(memory, reg->pc++);
    uint16_t op = instr >> 12;

    switch (op)
    {
    case OP_ADD:
    {
      uint16_t r1 = (instr >> 6) & 0x7;
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t imm_flag = (instr >> 5) & 0x1;

      if (imm_flag)
      {
        uint16_t imm5 = sign_extend(instr & 0x1F, 5);
        reg->reg[r0] = reg->reg[r1] + imm5;
      }
      else
      {
        uint16_t r2 = instr & 0x7;
        reg->reg[r0] = reg->reg[r1] + reg->reg[r2];
      }
      update_flags(reg, r0);
    }
    break;
    case OP_AND:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t r1 = (instr >> 6) & 0x7;
      uint16_t imm_flag = (instr >> 5) & 0x1;

      if (imm_flag)
      {
        uint16_t imm5 = sign_extend(instr & 0x1F, 5);
        reg->reg[r0] = reg->reg[r1] & imm5;
      }
      else
      {
        uint16_t r2 = instr & 0x7;
        reg->reg[r0] = reg->reg[r1] & reg->reg[r2];
      }
      update_flags(reg, r0);
      break;
    }
    case OP_NOT:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t r1 = (instr >> 6) & 0x7;

      reg->reg[r0] = ~reg->reg[r1];
      update_flags(reg, r0);
    }
    break;
    case OP_BR:
    {
      uint16_t pc_offset = sign_extend(instr & 0x1FF, 9);
      uint16_t cond_flag = (instr >> 9) & 0x7;
      if (cond_flag & reg->condition_flag)
      {
        reg->pc += pc_offset;
      }
    }
    break;
    case OP_JMP:
    {
      uint16_t r1 = (instr >> 6) & 0x7;
      reg->pc = reg->reg[r1];
    }
    break;
    case OP_JSR:
    {
      uint16_t long_flag = (instr >> 11) & 1;
      reg->reg[7] = reg->pc;
      if (long_flag)
      {
        uint16_t long_pc_offset = sign_extend(instr & 0x7FF, 11);
        reg->pc += long_pc_offset;
      }
      else
      {
        uint16_t r1 = (instr >> 6) & 0x7;
        reg->pc = reg->reg[r1];
      }
    }
    break;
    case OP_LD:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t pc_offset = sign_extend(instr & 0x1FF, 9);
      reg->reg[r0] = read_memory(memory, reg->pc + pc_offset);
      update_flags(reg, r0);
    }
    break;
    case OP_LDI:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t pc_offset = sign_extend(instr & 0x1FF, 9);

      reg->reg[r0] =
          read_memory(memory, read_memory(memory, reg->pc + pc_offset));
      update_flags(reg, r0);
    }
    break;
    case OP_LDR:
    {
      uint16_t r1 = (instr >> 6) & 0x7;
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t offset = sign_extend(instr & 0x3F, 6);
      reg->reg[r0] = read_memory(memory, reg->reg[r1] + offset);
    }
    break;
    case OP_LEA:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t pc_offset = sign_extend(instr & 0x1FF, 9);
      reg->reg[r0] = reg->pc + pc_offset;
      update_flags(reg, r0);
    }
    break;
    case OP_ST:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t pc_offset = sign_extend(instr & 0x1FF, 9);
      write_memory(memory, reg->pc + pc_offset, reg->reg[r0]);
    }
    break;
    case OP_STI:
    {
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t pc_offset = sign_extend(instr & 0x1FF, 9);
      write_memory(memory, read_memory(memory, reg->pc + pc_offset),
                   reg->reg[r0]);
    }
    break;
    case OP_STR:
      uint16_t r0 = (instr >> 9) & 0x7;
      uint16_t r1 = (instr >> 6) & 0x7;
      uint16_t offset = sign_extend(instr & 0x3F, 6);
      write_memory(memory, reg->reg[r1] + offset, reg->reg[r0]);
      break;
    case OP_TRAP:
    {
      reg->reg[7] = reg->pc;
      switch (instr & 0xFF)
      {
      case TRAP_GETC:
#ifdef _WIN32
        reg->reg[0] = (uint16_t)_getch();
#else
        reg->reg[0] = (uint16_t)getchar();
#endif
        update_flags(reg, 0);
        break;
      case TRAP_OUT:
        putc((char)reg->reg[0], stdout);
        fflush(stdout);
        break;
      case TRAP_PUTS:
      {
        uint16_t *c = memory->bytes + reg->reg[0];
        while (*c)
        {
          putc((char)*c, stdout);
          ++c;
        }
        fflush(stdout);
      }
      break;
      case TRAP_IN:
      {
        printf("Enter a character: ");
#ifdef _WIN32
        int ch = _getch();
        putc(ch, stdout);
        fflush(stdout);
        reg->reg[0] = (uint16_t)ch;
#else
        char c = getchar();
        putc(c, stdout);
        fflush(stdout);
        reg->reg[0] = (uint16_t)c;
#endif
        update_flags(reg, 0);
      }
      break;
      case TRAP_PUTSP:
      {
        uint16_t *c = memory->bytes + reg->reg[0];
        while (*c)
        {
          char char1 = (*c) & 0xFF;
          putc(char1, stdout);
          char char2 = (*c) >> 8;
          if (char2)
            putc(char2, stdout);
          ++c;
        }
      }
      break;
      case TRAP_HALT:
        puts("HALT");
        fflush(stdout);
        running = 0;
        break;
      default:
        break;
      }
    }
    break;
    case OP_RES:
    case OP_RTI:
    default:
      abort();
      break;
    }
  }
}
