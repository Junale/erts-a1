#include "./ResultFilter.hpp"
#include "../communication/CommunicationHandler.hpp"
#include "../communication/ErrorHandler.hpp"

#include <string>

namespace
{
    bool hasSingleWinner(const std::list<std::string> &data)
    {
        return data.size() == 1 && !data.front().empty();
    }
}

void ResultFilter::handle(const std::list<std::string> &data,
                          double executionTime,
                          int requestId,
                          std::string executionType)
{
    if (!hasSingleWinner(data))
    {
        ErrorHandler::instance().report(
            "Result for id \"" +
            std::to_string(requestId) + "\" of the " +
            executionType +
            " execution failed: expected exactly one nonempty most frequent word");
        return;
    }

    const std::string response =
        "Result for id \"" +
        std::to_string(requestId) + "\" of the " +
        executionType + " execution was done in \"" +
        std::to_string(executionTime) +
        "\" time with resulting secret code: \"" +
        data.front() + "\"";
    CommunicationHandler::instance().sendResponse(response);
}
