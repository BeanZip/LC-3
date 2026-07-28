#include "../include/chlog.h"
#include "../include/mem.h"
#include "../include/reg.h"
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

uint16_t swap16(uint16_t x) { return (x << 8) | (x >> 8); }

void read_image_file(FILE *file, Memory *memory)
{
  uint16_t origin;
  fread(&origin, sizeof(origin), 1, file);
  origin = swap16(origin);
  uint16_t max_read = MEMORY_MAX - origin;
  uint16_t *p = memory->bytes + origin;
  size_t read = fread(p, sizeof(uint16_t), max_read, file);
  while (read-- > 0)
  {
    *p = swap16(*p);
    ++p;
  }
}

int read_image(const char *img_path, Memory *memory)
{
  FILE *file = fopen(img_path, "rb");
  if (!file)
  {
    return 0;
  };
  read_image_file(file, memory);
  fclose(file);
  return 1;
}

typedef struct
{
  Memory memory;
  Registers reg;
} lc_3;

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
HANDLE hStdin;
DWORD fdwOldMode, fdwMode;
#elif defined(__unix__) || defined(__unix) || defined(__linux__) || defined(__APPLE__)
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/select.h>
struct termios orig_termios;
#endif

void disable_input_buffering()
{
#ifdef _WIN32
  hStdin = GetStdHandle(STD_INPUT_HANDLE);
  GetConsoleMode(hStdin, &fdwOldMode); /* save old mode */
  fdwMode = fdwOldMode & ~(ENABLE_ECHO_INPUT |
                           ENABLE_LINE_INPUT); /* turn off echo and line edit */
  SetConsoleMode(hStdin, fdwMode);             /* set new mode */
  FlushConsoleInputBuffer(hStdin);             /* clear buffer */
#elif defined(__unix__) || defined(__APPLE__)
  struct termios new_termios;
  tcgetattr(STDIN_FILENO, &orig_termios); /* save old settings */
  new_termios = orig_termios;
  new_termios.c_lflag &= ~(ICANON | ECHO); /* disable buffered i/o and echo */
  tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
#endif
}

void restore_input_buffering()
{
#ifdef _WIN32
  SetConsoleMode(hStdin, fdwOldMode);
#elif defined(__unix__) || defined(__APPLE__)
  tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
#endif
}

uint16_t check_key()
{
#ifdef _WIN32
  return _kbhit() ? 1 : 0;
#elif defined(__unix__) || defined(__APPLE__)
  fd_set readfds;
  FD_ZERO(&readfds);
  FD_SET(STDIN_FILENO, &readfds);

  struct timeval timeout;
  timeout.tv_sec = 0;
  timeout.tv_usec = 0;

  return select(STDIN_FILENO + 1, &readfds, NULL, NULL, &timeout) > 0;
#else
  return 0;
#endif
}

void handle_interrupt(int signal)
{
  restore_input_buffering();
  printf("\n");
  exit(-2);
}

int main(int argc, const char *argv[])
{
  lc_3 lc3;
  lc3.memory.bytes = (uint16_t *)malloc(MEMORY_MAX * sizeof(uint16_t));
  if (argc < 2)
  {
    log_info("lc3 [image-file] ...\n");
    exit(2);
  }

  for (int j = 1; j < argc; ++j)
  {
    if (!read_image(argv[j], &lc3.memory))
    {
      log_err("failed to load image: %s", argv[j]);
      exit(1);
    }
  }

  signal(SIGINT, handle_interrupt);
  disable_input_buffering();
  execute(&lc3.reg, &lc3.memory);
  restore_input_buffering();
  free(lc3.memory.bytes);
}
