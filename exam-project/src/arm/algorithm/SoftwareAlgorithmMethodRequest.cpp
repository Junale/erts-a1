#include "./SoftwareAlgorithmMethodRequest.hpp"

#include "../communication/ErrorHandler.hpp"
#include "../../hls/hls_simple.hpp"

#include "xtime_l.h"

#include <cstring>
#include <exception>
#include <list>
#include <string>
#include <utility>

namespace
{
    // Static buffers keep large arrays off the FreeRTOS worker task stack.
    static char inputBuffer[simpleMaxText];
    static char outputBuffer[simpleMaxWords][simpleWordSize];
}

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
        if (data().size() > static_cast<std::size_t>(simpleMaxText))
        {
            reportError("Input exceeds maximum text length");
            return;
        }

        std::memset(inputBuffer, 0, sizeof(inputBuffer));
        std::memset(outputBuffer, 0, sizeof(outputBuffer));
        std::memcpy(inputBuffer, data().data(), data().size());

        int winnerCount = 0;
        int bestCount = 0;

        XTime start;
        XTime_GetTime(&start);
        word_frequency_simple(inputBuffer, static_cast<int>(data().size()),
                              outputBuffer, &winnerCount, &bestCount);
        XTime end;
        XTime_GetTime(&end);

        const XTime elapsedCounts = end - start;
        setExecutionTime(
            static_cast<double>(elapsedCounts) * 1000.0 / COUNTS_PER_SECOND);

        std::list<std::string> winners;
        for (int i = 0; i < winnerCount; ++i)
        {
            int length = 0;
            while (length < simpleWordSize && outputBuffer[i][length] != '\0')
            {
                ++length;
            }
            winners.push_back(std::string(outputBuffer[i], length));
        }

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
