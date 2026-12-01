
#include <cstring>
#include <iostream>

#define MAX_TEXT 256
#define MAX_WORD_LEN 16

void word_frequency(char text[MAX_TEXT], int length,
                    char best_word[MAX_WORD_LEN + 1], int *best_count);

int main() {

  char text[MAX_TEXT] = "hello world hello FPGA world hello";

  char result[MAX_WORD_LEN + 1];
  int frequency = 0;

  int length = strlen(text);

  word_frequency(text, length, result, &frequency);

  std::cout << "Input: " << text << std::endl;

  std::cout << "Most frequent word: " << result << std::endl;

  std::cout << "Frequency: " << frequency << std::endl;

  if (strcmp(result, "hello") == 0 && frequency == 3) {

    std::cout << "TEST PASSED" << std::endl;
    return 0;
  }

  std::cout << "TEST FAILED" << std::endl;
  return 1;
}
