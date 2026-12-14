#include "./ResultPipe.hpp"

ResultPipe::ResultPipe()
    : filters_(1)
{
}

ResultPipe& ResultPipe::instance()
{
    static ResultPipe pipe;
    return pipe;
}

void ResultPipe::handle(const std::list<std::string>& hardwareData,
                        double hardwareExecutionTime,
                        const std::list<std::string>& softwareData,
                        double softwareExecutionTime)
{
    getFilter().handle(hardwareData, hardwareExecutionTime,
                       softwareData, softwareExecutionTime);
}

ResultFilter& ResultPipe::getFilter()
{
    return filters_.front();
}
