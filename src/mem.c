#include "../include/mem.h"

void write_memory(Memory *memory, uint16_t addr, uint16_t val) {
  memory->bytes[addr] = val;
}

uint16_t read_memory(Memory *memory, uint16_t addr) {
  return memory->bytes[addr];
}
