
#include <cstring>
#include <iostream>

#define SIMPLE_MAX_TEXT 256
#define SIMPLE_MAX_WORDS 128
#define SIMPLE_WORD_SIZE 17

// Input is validated by the ARM pipeline: at most 256 bytes and 16 bytes per word.
// Only the first winner_count rows of best_words contain results.
void word_frequency_simple(const char text[SIMPLE_MAX_TEXT], int length,
                           char best_words[SIMPLE_MAX_WORDS][SIMPLE_WORD_SIZE],
                           int *winner_count, int *best_count);

int main()
{

  char text[SIMPLE_MAX_TEXT] = "hello world hello FPGA world hello";

  char best_words[SIMPLE_MAX_WORDS][SIMPLE_WORD_SIZE] = {};
  int winner_count = 0;
  int best_count = 0;

  int length = strlen(text);

  // Call the updated HLS function
  word_frequency_simple(text, length, best_words,
                        &winner_count, &best_count);

  std::cout << "Input: " << text << std::endl;

  std::cout << "Number of winning words: "
            << winner_count << std::endl;

  std::cout << "Maximum frequency: "
            << best_count << std::endl;

  std::cout << "Most frequent word(s):" << std::endl;

  for (int i = 0; i < winner_count; i++)
  {
    std::cout << best_words[i] << std::endl;
  }

  // Expected result:
  // hello -> 3
  // world -> 2
  // FPGA  -> 1

  bool passed = (winner_count == 1 &&
                 best_count == 3 &&
                 strcmp(best_words[0], "hello") == 0);

  if (passed)
  {
    std::cout << "TEST PASSED" << std::endl;
    return 0;
  }

  std::cout << "TEST FAILED" << std::endl;
  return 1;
}
