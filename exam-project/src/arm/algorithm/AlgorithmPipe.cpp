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
    AlgorithmResult hardwareResult = executeHardware(data);
    AlgorithmResult softwareResult = executeSoftware(data);
    const std::list<std::string> hardwareData = hardwareResult.get();
    const double hardwareExecutionTime = hardwareResult.getExecutionTime();
    const std::list<std::string> softwareData = softwareResult.get();
    const double softwareExecutionTime = softwareResult.getExecutionTime();
    getFilter().handle(hardwareData, hardwareExecutionTime,
                       softwareData, softwareExecutionTime);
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
