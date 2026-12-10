// Convert tape dump txt file to nova object tape

// #Tape Label: FINAL PROGAM OBJ. TTY COPY UNVERIFIED
// #Start
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 F0 FF 00 00 3E 67 01 03 00 04 00 1A C0 0B 00
// 08 00 09 00 0A 00 0A 00 0A 58 14 5B 14 5E 14 00
// 00 00 00 00 00 00 00 00 00 F0 FF 10 00 A9 61 00
// 14 71 0C 00 18 00 15 00 16 07 16 01 14 98 10 05
// 00 06 00 07 00 08 00 09 00 0A 00 0C 00 0D 00 00
// 00 F0 FF 20 00 7D 6F 40 10 00 10 80 10 80 1A C0
// ...
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
// 00 00 00 

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

int main (int argc, char * argv[]) {
  char * lineptr = NULL;
  size_t n;
  for (;;) {
    int nr = getline (& lineptr, & n, stdin);
    if (nr == -1)
      return 0;
    if (n == 0)
      continue;
    if (lineptr[0] == '#')
      continue;
    uint32_t d[16];
    nr = sscanf (lineptr, "%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x", & d[0], & d[1], & d[2], & d[3], & d[4], & d[5], & d[6], & d[7], & d[8], & d[9], & d[10], & d[11], & d[12], & d[13], & d[14], & d[15]);
    for (int i = 0; i < nr; i ++)
      putchar (d[i]);
  }
}

