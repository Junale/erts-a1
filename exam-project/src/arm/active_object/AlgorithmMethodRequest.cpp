#include "./AlgorithmMethodRequest.hpp"
#include "../result/ResultPipe.hpp"

#include <utility>

AlgorithmMethodRequest::AlgorithmMethodRequest(
    std::string data, int requestId, std::string executionType)
    : data_(std::move(data)), requestId_(requestId),
      executionType_(std::move(executionType)), executionTime_(0.0)
{
}

AlgorithmMethodRequest::~AlgorithmMethodRequest()
{
}

const std::string &AlgorithmMethodRequest::data() const noexcept
{
    return data_;
}

int AlgorithmMethodRequest::requestId() const noexcept
{
    return requestId_;
}

const std::string &AlgorithmMethodRequest::executionType() const noexcept
{
    return executionType_;
}

double AlgorithmMethodRequest::executionTime() const noexcept
{
    return executionTime_;
}

void AlgorithmMethodRequest::setExecutionTime(double executionTime)
{
    executionTime_ = executionTime;
}

ResultPipe &AlgorithmMethodRequest::getResultPipe() const
{
    return ResultPipe::instance();
}
