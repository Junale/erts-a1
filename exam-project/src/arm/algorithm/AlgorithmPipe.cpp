#include "./AlgorithmPipe.hpp"
#include "./SoftwareAlgorithmMethodRequest.hpp"
#include "./HardwareAlgorithmMethodRequest.hpp"
#include "../communication/ErrorHandler.hpp"

#include <memory>
#include <utility>

AlgorithmPipe::AlgorithmPipe()
    : scheduler_(activationQueue_)
{
}

AlgorithmPipe &AlgorithmPipe::instance()
{
    static AlgorithmPipe pipe;
    return pipe;
}

void AlgorithmPipe::handle(const std::string &data, int requestId)
{
    executeHardware(data, requestId);
    executeSoftware(data, requestId);
}

void AlgorithmPipe::executeSoftware(const std::string &data, int requestId)
{
    std::unique_ptr<SoftwareAlgorithmMethodRequest> request(
        new SoftwareAlgorithmMethodRequest(data, requestId));
    scheduler_.enqueue(std::move(request));
}

void AlgorithmPipe::executeHardware(const std::string &data, int requestId)
{
    std::unique_ptr<HardwareAlgorithmMethodRequest> request(
        new HardwareAlgorithmMethodRequest(data, requestId));
    scheduler_.enqueue(std::move(request));
}

Scheduler &AlgorithmPipe::scheduler() noexcept
{
    return scheduler_;
}
