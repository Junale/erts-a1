#include "./AlgorithmPipe.hpp"
#include "./SoftwareAlgorithmMethodRequest.hpp"
#include "./HardwareAlgorithmMethodRequest.hpp"

#include <memory>
#include <stdexcept>
#include <utility>

AlgorithmPipe::AlgorithmPipe()
    : filters_(1), scheduler_(activationQueue_)
{
}

AlgorithmPipe &AlgorithmPipe::instance()
{
    static AlgorithmPipe pipe;
    return pipe;
}

void AlgorithmPipe::handle(const std::string &data)
{
    const std::list<std::string> result = executeSoftware(data).get();
    getFilter().handle(result);
}

AlgorithmResult AlgorithmPipe::executeSoftware(const std::string &data)
{
    AlgorithmResult result;
    std::unique_ptr<SoftwareAlgorithmMethodRequest> request(
        new SoftwareAlgorithmMethodRequest(data, result));
    scheduler_.enqueue(std::move(request));
    return result;
}

AlgorithmResult AlgorithmPipe::executeHardware(const std::string &data)
{
    AlgorithmResult result;
    std::unique_ptr<HardwareAlgorithmMethodRequest> request(
        new HardwareAlgorithmMethodRequest(data, result));
    scheduler_.enqueue(std::move(request));
    return result;
}

Scheduler &AlgorithmPipe::scheduler() noexcept
{
    return scheduler_;
}

ResultFilter &AlgorithmPipe::getFilter()
{
    return filters_.front();
}
