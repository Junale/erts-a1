#include "SoftwareAlgorithmMethodRequest.hpp"

#include <map>
#include <string_view>
#include <utility>

void SoftwareAlgorithmMethodRequest::execute()
{
    constexpr std::string_view separators = " \n\t\r,.!?;:()\"'";
    std::map<std::string, int> counts;
    std::string currentWord;
    // A trailing separator flushes the last word.
    for (char c : data_ + ' ') {
        if (separators.find(c) != std::string_view::npos) {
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
    for (const auto& [word, count] : counts) {
        if (count > maximum) {
            maximum = count;
            winners.clear();
        }
        if (count == maximum) {
            winners.push_back(word);
        }
    }
    promise_.set_value(std::move(winners));
}
