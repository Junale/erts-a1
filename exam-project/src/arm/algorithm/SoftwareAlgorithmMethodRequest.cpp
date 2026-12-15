#include "./SoftwareAlgorithmMethodRequest.hpp"

#include <utility>

SoftwareAlgorithmMethodRequest::SoftwareAlgorithmMethodRequest(
    std::string data, int requestId)
    : AlgorithmMethodRequest(std::move(data), requestId, "software")
{
}

AlgorithmBuffers *SoftwareAlgorithmMethodRequest::buffers()
{
    static AlgorithmBuffers buffer;
    return &buffer;
}

bool SoftwareAlgorithmMethodRequest::runAlgorithm(
    AlgorithmBuffers &buffer, int length, XTime &elapsedCounts)
{
    XTime start;
    XTime_GetTime(&start);
    word_frequency_simple(buffer.text, length, buffer.bestWords,
                          &buffer.winnerCount, &buffer.bestCount);
    XTime end;
    XTime_GetTime(&end);
    elapsedCounts = end - start;
    return true;
}

bool SoftwareAlgorithmMethodRequest::is_separator(char c)
{
    return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == ',' ||
           c == '.' || c == '!' || c == '?' || c == ';' || c == ':' ||
           c == '(' || c == ')' || c == '"' || c == '\'';
}

bool SoftwareAlgorithmMethodRequest::same_word(const char a[SIMPLE_WORD_SIZE], const char b[SIMPLE_WORD_SIZE])
{
    for (int i = 0; i < SIMPLE_WORD_SIZE; ++i)
    {
        if (a[i] != b[i])
        {
            return false;
        }
        if (a[i] == '\0')
        {
            return true;
        }
    }
    return true;
}

void SoftwareAlgorithmMethodRequest::word_frequency_simple(const char text[SIMPLE_MAX_TEXT], int length,
                                                           char best_words[SIMPLE_MAX_WORDS][SIMPLE_WORD_SIZE],
                                                           int *winner_count, int *best_count)
{
    char words[SIMPLE_MAX_WORDS][SIMPLE_WORD_SIZE] = {};
    int word_count = 0;
    int word_length = 0;
    for (int i = 0; i <= SIMPLE_MAX_TEXT && i <= length; ++i)
    {
        const char c = i == length ? ' ' : text[i];
        if (is_separator(c))
        {
            if (word_length > 0)
            {
                ++word_count;
                word_length = 0;
            }
        }
        else if (word_count < SIMPLE_MAX_WORDS && word_length < SIMPLE_WORD_SIZE - 1)
        {
            words[word_count][word_length] =
                c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
            ++word_length;
        }
    }

    *winner_count = 0;
    *best_count = 0;
    // Count each word by comparing it with all words, skipping duplicate winners.
    for (int i = 0; i < word_count; ++i)
    {
        int count = 0;
        bool first_occurrence = true;
        for (int j = 0; j < word_count; ++j)
        {
            if (same_word(words[i], words[j]))
            {
                ++count;
                if (j < i)
                {
                    first_occurrence = false;
                }
            }
        }
        if (!first_occurrence)
        {
            continue;
        }
        if (count > *best_count)
        {
            *best_count = count;
            *winner_count = 0;
        }
        if (count == *best_count)
        {
            for (int k = 0; k < SIMPLE_WORD_SIZE; ++k)
            {
                best_words[*winner_count][k] = words[i][k];
            }
            ++*winner_count;
        }
    }
}