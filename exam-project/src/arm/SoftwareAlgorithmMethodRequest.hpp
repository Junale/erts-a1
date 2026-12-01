#ifndef ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "AlgorithmMethodRequest.hpp"

#include <map>
#include <string_view>

class SoftwareAlgorithmMethodRequest : public AlgorithmMethodRequest {
public:
    using AlgorithmMethodRequest::AlgorithmMethodRequest;

    void execute() override
    {
        constexpr std::string_view separators = " \n\t\r,.!?;:()\"'";
        std::map<std::string, int> counts;
        std::string word;
        for (char c : data_ + ' ') {
            if (separators.find(c) == std::string_view::npos) {
                word += (c >= 'A' && c <= 'Z') ? static_cast<char>(c + ('a' - 'A')) : c;
            } else if (!word.empty()) {
                ++counts[word];
                word.clear();
            }
        }

        int maximum = 0;
        std::list<std::string> winners;
        for (const auto& entry : counts) {
            if (entry.second > maximum) {
                maximum = entry.second;
                winners.clear();
            }
            if (entry.second == maximum) {
                winners.push_back(entry.first);
            }
        }
        promise_.set_value(std::move(winners));
    }
};

#endif
