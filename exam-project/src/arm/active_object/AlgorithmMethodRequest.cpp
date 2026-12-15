#include "./AlgorithmMethodRequest.hpp"
#include "../communication/ErrorHandler.hpp"
#include "../result/ResultPipe.hpp"

#include <cstring>
#include <exception>
#include <list>
#include <utility>

AlgorithmMethodRequest::AlgorithmMethodRequest(
    std::string data, int requestId, std::string executionType)
    : data_(std::move(data)), requestId_(requestId),
      executionType_(std::move(executionType))
{
}

AlgorithmMethodRequest::~AlgorithmMethodRequest()
{
}

void AlgorithmMethodRequest::execute()
{
    try
    {
        AlgorithmBuffers *buffer = buffers();
        if (buffer == nullptr)
        {
            return;
        }

        std::memset(buffer->text, 0, sizeof(buffer->text));
        std::memset(buffer->bestWords, 0, sizeof(buffer->bestWords));
        buffer->winnerCount = 0;
        buffer->bestCount = 0;
        std::memcpy(buffer->text, data_.data(), data_.size());

        XTime elapsedCounts;
        if (!runAlgorithm(*buffer, static_cast<int>(data_.size()), elapsedCounts))
        {
            return;
        }
        const double executionTime =
            static_cast<double>(elapsedCounts) * 1000.0 / COUNTS_PER_SECOND;

        std::list<std::string> words;
        for (int i = 0; i < buffer->winnerCount; ++i)
        {
            int length = 0;
            while (length < simpleWordSize && buffer->bestWords[i][length] != '\0')
            {
                ++length;
            }
            words.push_back(std::string(buffer->bestWords[i], length));
        }
        ResultPipe::instance().handle(words, executionTime, requestId_,
                                      executionType_);
    }
    catch (const std::exception &error)
    {
        ErrorHandler::instance().report(
            "Request for id \"" + std::to_string(requestId_) + "\" of the " +
            executionType_ + " execution failed: " + error.what());
    }
    catch (...)
    {
        ErrorHandler::instance().report(
            "Request for id \"" + std::to_string(requestId_) + "\" of the " +
            executionType_ + " execution failed: unknown error");
    }
}

int AlgorithmMethodRequest::requestId() const noexcept
{
    return requestId_;
}
