// dumpobj Read a Nova assembler object tape and 
// generate assembly source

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

#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>


// 0: end of tape
// 1: ok

static uint16_t blk[3+16];
static int nwds;
// Next address after last block
static int nextAddr = -1;
// Address being disassembled
static int addr;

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


static char disbuf[129];

// memory reference instructions
//
//       .              .              .              .              . 
//    15   14   13   12   11   10    9    8    7    6    5    4    3    2    1    0
//     0    1    2    3    4    5    6    7    8    9   10   11   12   13   14   15
//   | 0 | command           |  @  |  index |         disp                          |
//
//  0 -  0   1  zero
//  1 -  4   4  command
//  5 -  5   1  addressing mode
//  6 -  7   2  index
//  8 - 15   8  displacement

// command
//  0 00000 000 JMP
//  1 00001 004 JSR
//  2 00010 010 ISZ
//  3 00011 014 DSZ
//  4 00100 020 LDA 0
//  5 00101 024 LDA 1
//  6 00110 030 LDA 2
//  7 00111 034 LDA 3
//  8 01000 040 STA 0
//  9 01001 044 STA 1
// 10 01010 050 STA 2
// 11 01011 054 STA 3
// 12 01100 060 IO
// 13 01101 064 IO
// 14 01110 070 IO
// 15 01111 074 IO

// Arithmetic and Logical Functions
//
//       .              .              .              .              . 
//    15   14   13   12   11   10    9    8    7    6    5    4    3    2    1    0
//     0    1    2    3    4    5    6    7    8    9   10   11   12   13   14   15
//   | 1 | src ac  | dst ac  | function     |  shift  | carry   | NL  |  skip       |
//
//  0 -  0   1  one
//  1 -  2   2  src ac
//  3 -  4   2  dst ac
//  5 -  7   2  function
//  8 - 15   8  displacement
//
//  function
//  0  COM
//  1  NEG
//  2  MOV
//  3  INC
//  4  ADD
//  5  SUB
//  6  ADC
//  7  AND

// IO
//
//       .              .              .              .              . 
//    15   14   13   12   11   10    9    8    7    6    5    4    3    2    1    0
//     0    1    2    3    4    5    6    7    8    9   10   11   12   13   14   15
//   | 0    1    1 |   ac    | transfer     |  cntl   | device code                 |
//

static void disaddr (uint16_t w) {
  uint16_t mode = (w >> 10) & 01;
  uint16_t index = (w >> 8) & 03;
  uint8_t disp = (w >> 0) & 0377;
  int8_t sdisp = (int8_t) disp;
  char str[32];

  if (mode)
    strcat (disbuf, "@");

  switch (index) {

    case 0: // zero page; disp is unsigned
      sprintf (str, "%o", disp);
      strcat (disbuf, str);
      break;

    case 1: // PC relative disp is signed
      if (sdisp >= 0) {
        sprintf (str, ".+%o", disp);
      } else {
        sprintf (str, ".-%o", - ((int) sdisp));
      }
      strcat (disbuf, str);
      break;

    case 2:
    case 3:
      if (sdisp >= 0) {
        sprintf (str, "%o,%o", disp, index);
      } else {
        sprintf (str, "-%o,%o", - ((int) sdisp), index);
      }
      strcat (disbuf, str);
      break;
  }
}


static void dismra (uint16_t w, char * opc, int ac) {
  char str[32];
  sprintf (str, "%s\t%d,", opc, ac);
  strcat (disbuf, str);
  disaddr (w);
}


static void dismr (uint16_t w, char * opc) {
  char str[32];
  sprintf (str, "%s\t", opc);
  strcat (disbuf, str);
  disaddr (w);
}


static void disunk (uint16_t w) {
  char str[32];
  sprintf (str, "%06o\t; ???", w);
  strcat (disbuf, str);
}


static void disdata (uint16_t w) {
  char str[32];
  sprintf (str, "%06o", w);
  strcat (disbuf, str);
}


static void disal (uint16_t w) {
  char * funcs[8] = { "COM", "NEG", "MOV", "INC", "ADC", "SUB", "ADD", "AND" };
  char * crys[4] = { "", "Z", "O", "C" };
  char * sfts[4] = { "", "L", "R", "S" };
  char * skps[8] = { "", ",SKP", ",SZC", ",SNC", ",SZR", ",SNR", ",SEZ", ",SBN" };
  char * nols[2] = { "", "#" };
  uint16_t func = (w >> 8) & 07;
  uint16_t src = (w >> 13) & 03;
  uint16_t dst = (w >> 11) & 03;
  uint16_t shift = (w >> 6) & 03;
  uint16_t carry = (w >> 4) & 03;
  uint16_t noload = (w >> 3) & 01;
  uint16_t skip = (w >> 0) & 07;
  char str[32];

  sprintf (str, "%s%s%s%s\t%o,%o%s", funcs[func], crys[carry], sfts[shift], nols[noload], src, dst, skps[skip]);
  strcat (disbuf, str);
}


static void disio (uint16_t w) {
  uint16_t ac = (w >> 11) & 03;
  uint16_t transfer = (w >> 8) & 07;
  uint16_t ctrl = (w >> 6) & 03;
  uint16_t dev = (w >> 0) & 077;
  char * trans[8] = { "NIO", "DIA", "DOA", "DIB", "DOB", "DIC", "DOC", "SKP" };
  char * ctrls[4] = { "", "S", "C", "P" };
  char * skps[4] = { "BN", "BZ", "DN", "DZ" };
  char str[32];
  if (transfer == 0) { // NIO instructions do not specify an AC
    sprintf (str, "%s%s\t%o",     trans[transfer], ctrls[ctrl], dev);
  } else if (transfer == 7) { // SKP no AC, different CTRL
    if (ac != 0) { // assembler always set ac to 0, so not an instruction
      sprintf (str, "%06o", w);
    } else {
      sprintf (str, "%s%s\t%o", trans[transfer], skps[ctrl], dev);
    }
  } else {
    sprintf (str, "%s%s\t%o,%o", trans[transfer], ctrls[ctrl], ac, dev);
  }
  strcat (disbuf, str);
}


static char * disasm (uint16_t w) {

  strcpy (disbuf, "\t");

  // Don't disassemble page 0; the Nova assembler optimized addressing mode
  if (addr < 256) {
    disdata (w);
    return disbuf;
  }

  if ((w & 0100000) == 0) { // Memory reference
    uint16_t cmd = (w >> 11) & 017;
    switch (cmd) {
      case 000:
        dismr (w, "JMP");
        break;
      case 001:
        dismr (w, "JSR");
        break;
      case 002:
        dismr (w, "ISZ");
        break;
      case 003:
        dismr (w, "DSZ");
        break;
      case 004:
        dismra (w, "LDA", 0);
        break;
      case 005:
        dismra (w, "LDA", 1);
        break;
      case 006:
        dismra (w, "LDA", 2);
        break;
      case 007:
        dismra (w, "LDA", 3);
        break;
      case 010:
        dismra (w, "STA", 0);
        break;
      case 011:
        dismra (w, "STA", 1);
        break;
      case 012:
        dismra (w, "STA", 2);
        break;
      case 013:
        dismra (w, "STA", 3);
        break;
      case 014:
      case 015:
      case 016:
      case 017:
        disio (w);
        break;
    }
  } else { // Arithmetic/Logical
    disal (w);
  }
  return disbuf;
}


static void printSource (void) {

  // The block address is in blk[1]
  // Is this block adjacent to the previous block (if any)
  if (blk[1] != nextAddr) {
    // No, issue a .LOC
    printf ("\t.LOC\t%06o\r\n", blk[1]);
  }

  // print a comment with block address
  printf ("; %06o\r\n", blk[1]);
  // print the data
  for (int16_t i = 0; i < nwds; i ++) {
    addr = blk[1] + 1;
    //printf ("\t%06o\t\t\t; %s\r\n", blk[3 + i], disasm (blk[3 + i]));
    printf ("%s\t\t; %06o\r\n", disasm (blk[3 + i]), blk[3 + i]);
  }

  // Remember where we left off
  nextAddr = blk[1] + nwds;
}



static int readBlk (void) {
  // Skip leading nulls
  skipNulls ();
  // Read first word (data, address, error)
  if (! readWd (& blk[0]))
    return 0; // end of tape

  if (blk[0] & 0x4000) { // If MSB set, data block

    // Calculate number of words
    nwds = - ((int16_t) blk[0]);
    if (nwds > 16) {
      fprintf (stderr, "wc of %d > 16\n", nwds);
      exit (1);
    }

    // Get address
    if (! readWd (& blk[1]))
      return 0; // end of tape

    // Get checksum
    if (! readWd (& blk[2]))
      return 0; // end of tape

    // Get nwds data words
    for (int16_t i = 0; i < nwds; i ++) {
      if (! readWd (& blk[i + 3]))
        return 0; // end of tape
    }

    // Verify checksum
    checksum (3 + nwds);

    printSource ();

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
      //printf ("HALT   %06o\r\n", blk[1] & 0x7fff);
      printf ("\t.END\r\n");
    } else {
      //printf ("START  %06o\r\n", blk[1] & 0x7fff);
      printf ("\t.END\t%06o\r\n", blk[1] & 0x7fff);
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



