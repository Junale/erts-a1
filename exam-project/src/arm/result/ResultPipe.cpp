#include "./ResultPipe.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <memory>
#include <string>
#include <tuple>
#include <utility>

namespace
{
    using ResultTaskContext =
        std::tuple<std::list<std::string>, double, int, std::string,
                   std::size_t>;
}

ResultPipe::ResultPipe()
    : filters_(3)
{
}

ResultPipe &ResultPipe::instance()
{
    static ResultPipe pipe;
    return pipe;
}

void ResultPipe::handle(const std::list<std::string> &data,
                        double executionTime,
                        int requestId,
                        std::string executionType)
{
    const std::size_t filterIndex =
        nextFilterIndex_.fetch_add(1) % filters_.size();
    ResultTaskContext *context =
        new ResultTaskContext(data, executionTime, requestId,
                              std::move(executionType), filterIndex);
    if (xTaskCreate(taskEntry, "results", configMINIMAL_STACK_SIZE * 4,
                    context, tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        delete context;
    }
}

ResultFilter &ResultPipe::getFilter(std::size_t index)
{
    return filters_[index];
}

void ResultPipe::taskEntry(void *context)
{
    {
        std::unique_ptr<ResultTaskContext> result(
            static_cast<ResultTaskContext *>(context));
        const int requestId = std::get<2>(*result);
        const std::string &executionType = std::get<3>(*result);
        ResultPipe::instance().getFilter(std::get<4>(*result)).handle(
            std::get<0>(*result), std::get<1>(*result), requestId,
            executionType);
    }
    vTaskDelete(nullptr);
}
