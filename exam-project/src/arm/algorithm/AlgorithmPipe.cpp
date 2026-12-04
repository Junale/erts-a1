#include "AlgorithmPipe.hpp"
#include "SoftwareAlgorithmMethodRequest.hpp"

#include <memory>
#include <stdexcept>
#include <utility>

AlgorithmPipe::AlgorithmPipe()
    : filters_(1), scheduler_(activationQueue_)
{
}

AlgorithmPipe& AlgorithmPipe::instance()
{
    static AlgorithmPipe pipe;
    return pipe;
}

void AlgorithmPipe::handle(const std::string& data)
{
    const std::list<std::string> result = executeSoftware(data).get();
    getFilter().handle(result);
}

std::future<std::list<std::string>> AlgorithmPipe::executeSoftware(const std::string& data)
{
    std::promise<std::list<std::string>> promise;
    auto future = promise.get_future();
    std::unique_ptr<SoftwareAlgorithmMethodRequest> request(
        new SoftwareAlgorithmMethodRequest(data, std::move(promise)));
    scheduler_.enqueue(std::move(request));
    return future;
}

std::future<std::list<std::string>> AlgorithmPipe::executeHardware(const std::string&)
{
    throw std::logic_error("AlgorithmPipe::executeHardware is not implemented");
}

Scheduler& AlgorithmPipe::scheduler() noexcept
{
    return scheduler_;
}

ResultFilter& AlgorithmPipe::getFilter()
{
    return filters_.front();
}
