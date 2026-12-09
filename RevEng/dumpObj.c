// dumpobj Read a Nova assembler object tape and display contents as
// address/value pairs

// A sixteen bit word is punch least significant byte first

// ie first character is bits 8-15 and second is bits 0 to 7, with
// 0 being the most significant bit

// The tape is punched in blocks separated by null characters

// Block Types:
//  data
//  start
//  error

// data block
//
//  word     contents
//   1       ~wc
//   2       address
//   3       checksum
//   4       data word 1
//            ...
//  3+n      data word n
//
//  wc is the 2's complement of the number of data words
//  NB bit 0 will be 1.
//
//  Normally 16 data words per block
//
//  Sum of all words in the block should be 0

// Start block
//  word     contents
//   1       1
//   2       s|address
//   3       checksum
//
//  if s=0, transfer to address
//  if s=1. halt

// Error block
//  word     contents
//   1       >1
//   2       garbage
//   

// output format
//
// %06o %06o   addr, data
//
// %6s %06o    "START ", addr
// %6s %06o    "HALT  ", addr

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>


// 0: end of tape
// 1: ok

static uint16_t blk[3+16];
static int nwds;

static void checksum (int n) {
  uint16_t cs;
  cs = 0;
  for (int i = 0; i < n; i ++) {
    cs += blk[i];
  }
  if (cs != 0) {
    fprintf (stderr, "cksm %06o n %d\n", cs, n);
    for (int i = 0; i < n; i ++) {
      fprintf (stderr, "%2d %06o\n", i, blk[i]);
    }
  }
}

static void skipNulls (void) {
  for (;;) {
    int ch = getchar ();
    if (ch == EOF) {
      // Handle end-of-file or read error
      return;
    }
    uint8_t val = (uint8_t) ch;
    if (val == 0)
      continue;
    ungetc (ch, stdin);
    return;
  }
}

// 0 EOF
// 1 ok

static int readWd (uint16_t * wd) {
  // LSB
  int ch = getchar ();
  if (ch == EOF)
    return 0;
  uint8_t lsb = (uint8_t) ch;
  // MSB
  ch = getchar ();
  if (ch == EOF)
    return 0;
  uint8_t msb = (uint8_t) ch;
  * wd = (((uint16_t) msb) << 8) | lsb;
  return 1;
}


static int readBlk (void) {
  // Skip leading nulls
  skipNulls ();
  // Read first word (data, address, error)
  if (! readWd (& blk[0]))
    return 0; // end of tape

  if (blk[0] & 0x4000) { // If MSB set, data block

    // Calculate number of words
    int16_t n = - ((int16_t) blk[0]);
    if (n > 16) {
      fprintf (stderr, "wc of %d > 16\n");
      exit (1);
    }

    // Get address
    if (! readWd (& blk[1]))
      return 0; // end of tape

    // Get checksum
    if (! readWd (& blk[2]))
      return 0; // end of tape

    // Get n data words
    for (int16_t i = 0; i < n; i ++) {
      if (! readWd (& blk[i + 3]))
        return 0; // end of tape
    }

    // Verify checksum
    checksum (3 + n);

    // print data
    for (int16_t i = 0; i < n; i ++) {
      printf ("%06o %06o\n", blk[1] + i, blk [3 + i]);
    }

  } else if (blk[0] == 1) { // If wc == 1, start block
    // get address and start/halt
    if (! readWd (& blk[1]))
      return 0; // end of tape
    // get checksum
    if (! readWd (& blk[2]))
      return 0; // end of tape
    // Verify checksum
    checksum (3);
    // Print start address
    if (blk[1] & 0x4000) {
      printf ("HALT   %06o\n", blk[1] & 0x7fff);
    } else {
      printf ("START  %06o\n", blk[1] & 0x7fff);
    }


  } else { // error block
    // Read garbage word
    if (! readWd (& blk[1]))
      return 0; // end of tape
  }

  return 1; // block read ok
}


int main (int argc, char * argv) {
  while (readBlk ())
    ;
  return 0;
}



