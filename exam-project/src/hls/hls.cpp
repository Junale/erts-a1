
#include <string.h>

#define MAX_TEXT 256
#define MAX_WORDS 256
#define MAX_WORD_LEN 16

// Check whether a character separates words
bool is_separator(char c) {
  return (c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == ',' ||
          c == '.' || c == '!' || c == '?' || c == ';' || c == ':' ||
          c == '(' || c == ')' || c == '"' || c == '\'');
}

// Convert uppercase ASCII letters to lowercase
char to_lower(char c) {
  if (c >= 'A' && c <= 'Z')
    return c + ('a' - 'A');

  return c;
}

// Compare two words
bool word_equal(char a[MAX_WORD_LEN + 1], char b[MAX_WORD_LEN + 1]) {

  for (int i = 0; i < MAX_WORD_LEN; i++) {
    if (a[i] != b[i])
      return false;

    if (a[i] == '\0')
      return true;
  }

  return true;
}

// Main accelerator
void word_frequency(char text[MAX_TEXT], int length,
                    char best_word[MAX_WORD_LEN + 1], int *best_count) {

#pragma HLS INTERFACE m_axi port = text offset = slave bundle = gmem depth = 256
#pragma HLS INTERFACE m_axi port = best_word offset = slave bundle =           \
    gmem depth = 17
#pragma HLS INTERFACE m_axi port = best_count offset = slave bundle =          \
    gmem depth = 1

#pragma HLS INTERFACE s_axilite port = text bundle = control
#pragma HLS INTERFACE s_axilite port = length bundle = control
#pragma HLS INTERFACE s_axilite port = best_word bundle = control
#pragma HLS INTERFACE s_axilite port = best_count bundle = control
#pragma HLS INTERFACE s_axilite port = return bundle = control

  char words[MAX_WORDS][MAX_WORD_LEN + 1];
  int counts[MAX_WORDS];

  char current[MAX_WORD_LEN + 1];

  int unique_count = 0;
  int current_length = 0;

  // Initialize frequency array
  for (int i = 0; i < MAX_WORDS; i++) {
    counts[i] = 0;
  }

  // MAP + REDUCE
  for (int i = 0; i <= length; i++) {

    char c = (i == length) ? ' ' : text[i];

    if (!is_separator(c)) {

      if (current_length < MAX_WORD_LEN) {
        current[current_length] = to_lower(c);
        current_length++;
      }

    } else {

      if (current_length > 0) {

        current[current_length] = '\0';

        // Search for an existing word
        int found = -1;

        for (int j = 0; j < unique_count; j++) {
          if (word_equal(current, words[j])) {
            found = j;
            break;
          }
        }

        // Reduce: update existing frequency
        if (found >= 0) {
          counts[found]++;
        }

        // Otherwise insert a new word
        else if (unique_count < MAX_WORDS) {

          for (int k = 0; k <= MAX_WORD_LEN; k++) {
            words[unique_count][k] = current[k];
          }

          counts[unique_count] = 1;
          unique_count++;
        }

        current_length = 0;
      }
    }
  }

  // SELECTOR
  int maximum = 0;
  int maximum_index = -1;

  for (int i = 0; i < unique_count; i++) {

    if (counts[i] > maximum) {
      maximum = counts[i];
      maximum_index = i;
    }
  }

  // Write result
  if (maximum_index >= 0) {

    for (int i = 0; i <= MAX_WORD_LEN; i++) {
      best_word[i] = words[maximum_index][i];
    }

    *best_count = maximum;
  }

  else {
    best_word[0] = '\0';
    *best_count = 0;
  }
}
