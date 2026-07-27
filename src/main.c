#include "../include/chlog.h"
#include "../include/mem.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

uint16_t swap16(uint16_t x) { return (x << 8) | (x >> 8); }

void read_image_file(FILE *file, Memory *memory) {
  uint16_t origin;
  fread(&origin, sizeof(origin), 1, file);
  origin = swap16(origin);
  uint16_t max_read = MEMORY_MAX - origin;
  uint16_t *p = memory->bytes + origin;
  size_t read = fread(p, sizeof(uint16_t), max_read, file);
  while (read-- > 0) {
    *p = swap16(*p);
    ++p;
  }
}

int read_image(const char *img_path, Memory *memory) {
  FILE *file = fopen(img_path, "rb");
  if (!file) {
    return 0;
  };
  read_image_file(file, memory);
  fclose(file);
  return 1;
}

int main(int argc, const char *argv[]) {
  Memory *memory = malloc(sizeof(Memory));
  memory->bytes = malloc(sizeof(uint16_t) * MEMORY_MAX);
  if (argc < 2) {
    printf("lc3 [image-file1] ...\n");
    return 2;
  }

  for (int j = 1; j < argc; ++j) {
    if (!read_image(argv[j], memory)) {
    }
  }

  free(memory->bytes);
  free(memory);
}
