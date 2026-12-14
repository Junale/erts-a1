#include "./SoftwareAlgorithmMethodRequest.hpp"

#include "../communication/ErrorHandler.hpp"

#include "xtime_l.h"

#include <cstring>
#include <exception>
#include <list>
#include <map>
#include <string>
#include <utility>

SoftwareAlgorithmMethodRequest::SoftwareAlgorithmMethodRequest(
    std::string data, int requestId)
    : AlgorithmMethodRequest(std::move(data), requestId, "software")
{
}

void SoftwareAlgorithmMethodRequest::execute()
{
    const auto reportError = [this](const std::string &error)
    {
        ErrorHandler::instance().report(
            "Request for id \"" + std::to_string(requestId()) +
            "\" of the " + executionType() +
            " execution failed: " + error);
    };

    try
    {
        XTime start;
        XTime_GetTime(&start);
        const char* separators = " \n\t\r,.!?;:()\"'";
        std::map<std::string, int> counts;
        std::string currentWord;
        // A trailing separator flushes the last word.
        for (char c : data() + ' ') {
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
        getResultPipe().handle(winners, executionTime(), requestId(),
                               executionType());
    }
    catch (const std::exception &error)
    {
        reportError(error.what());
    }
    catch (...)
    {
        reportError("Unknown software execution failure");
    }
}
