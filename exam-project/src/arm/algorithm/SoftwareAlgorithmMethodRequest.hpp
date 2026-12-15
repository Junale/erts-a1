#ifndef ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "../active_object/AlgorithmMethodRequest.hpp"

#define SIMPLE_MAX_TEXT 256
#define SIMPLE_MAX_WORDS 128
#define SIMPLE_WORD_SIZE 17
class SoftwareAlgorithmMethodRequest : public AlgorithmMethodRequest
{
public:
    SoftwareAlgorithmMethodRequest(std::string data, int requestId);

private:
    AlgorithmBuffers *buffers() override;
    bool runAlgorithm(AlgorithmBuffers &buffers, int length,
                      XTime &elapsedCounts) override;
    bool is_separator(char c);
    bool same_word(const char a[SIMPLE_WORD_SIZE], const char b[SIMPLE_WORD_SIZE]);
    void word_frequency_simple(const char text[SIMPLE_MAX_TEXT], int length,
                               char best_words[SIMPLE_MAX_WORDS][SIMPLE_WORD_SIZE],
                               int *winner_count, int *best_count);
};

#endif
