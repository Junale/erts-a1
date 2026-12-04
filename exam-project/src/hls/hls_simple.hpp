#ifndef HLS_SIMPLE_HPP
#define HLS_SIMPLE_HPP

static const int simpleMaxText = 256;
static const int simpleMaxWords = 128;
static const int simpleWordSize = 17;

void word_frequency_simple(const char text[simpleMaxText], int length,
                           char best_words[simpleMaxWords][simpleWordSize],
                           int* winner_count, int* best_count);

#endif
