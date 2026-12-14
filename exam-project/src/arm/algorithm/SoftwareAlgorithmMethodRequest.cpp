#include "./SoftwareAlgorithmMethodRequest.hpp"

#include "xtime_l.h"

#include <cstring>
#include <map>
#include <utility>

void SoftwareAlgorithmMethodRequest::execute()
{
    XTime start;
    XTime_GetTime(&start);
    const char* separators = " \n\t\r,.!?;:()\"'";
    std::map<std::string, int> counts;
    std::string currentWord;
    // A trailing separator flushes the last word.
    for (char c : data_ + ' ') {
        if (std::strchr(separators, c) != nullptr) {
            if (!currentWord.empty()) {
                ++counts[currentWord];
                currentWord.clear();
            }
        } else {
            if (c >= 'A' && c <= 'Z') {
                c = static_cast<char>(c + ('a' - 'A'));
            }
            currentWord += c;
        }
    }

    int maximum = 0;
    std::list<std::string> winners;
    for (std::map<std::string, int>::const_iterator entry = counts.begin();
         entry != counts.end(); ++entry) {
        if (entry->second > maximum) {
            maximum = entry->second;
            winners.clear();
        }
        if (entry->second == maximum) {
            winners.push_back(entry->first);
        }
    }
    XTime end;
    XTime_GetTime(&end);
    const XTime elapsedCounts = end - start;
    setExecutionTime(
        static_cast<double>(elapsedCounts) * 1000.0 / COUNTS_PER_SECOND);
    setValue(std::move(winners));
}
