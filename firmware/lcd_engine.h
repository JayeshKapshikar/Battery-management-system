#pragma once
#include <stdint.h>
#include <string.h>

// Keeps a copy of what is on a 16x2 LCD and writes only changed characters.
class LcdEngine {
 public:
  typedef void (*WriteFn)(uint8_t col, uint8_t row, const char* text);
  explicit LcdEngine(WriteFn w) : write_(w) { memset(shown_, ' ', sizeof(shown_)); }

  // Returns the number of characters written.
  int show(uint8_t row, const char* text) {
    char next[16];
    size_t n = strlen(text);
    for (size_t i = 0; i < 16; ++i) next[i] = i < n ? text[i] : ' ';
    int written = 0;
    for (uint8_t c = 0; c < 16;) {
      if (next[c] == shown_[row][c]) { ++c; continue; }
      char run[17];
      uint8_t start = c, len = 0;
      while (c < 16 && next[c] != shown_[row][c]) {
        run[len++] = next[c];
        shown_[row][c] = next[c];
        ++c;
      }
      run[len] = '\0';
      write_(start, row, run);
      written += len;
    }
    return written;
  }
 private:
  WriteFn write_;
  char shown_[2][16];
};
