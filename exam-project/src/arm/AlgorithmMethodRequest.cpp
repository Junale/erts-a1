#include "AlgorithmMethodRequest.hpp"

#include <utility>

AlgorithmMethodRequest::AlgorithmMethodRequest(
    std::string data, std::promise<std::list<std::string>> promise)
    : data_(std::move(data)), promise_(std::move(promise))
{
}

void AlgorithmMethodRequest::setException(std::exception_ptr error)
{
    promise_.set_exception(error);
}
