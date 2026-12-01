#ifndef ERTS_EXAM_HLS_SIMPLE_HPP
#define ERTS_EXAM_HLS_SIMPLE_HPP

constexpr int simpleMaxText = 256;
constexpr int simpleMaxWords = 128;
constexpr int simpleWordSize = 17;

// Input is validated by the ARM pipeline: at most 256 bytes and 16 bytes per word.
// Only the first winner_count rows of best_words contain results.
void word_frequency_simple(const char text[simpleMaxText], int length,
                           char best_words[simpleMaxWords][simpleWordSize],
                           int* winner_count, int* best_count);

#endif
