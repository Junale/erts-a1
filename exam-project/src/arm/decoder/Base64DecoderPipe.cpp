#include "./Base64DecoderPipe.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <memory>
#include <string>
#include <tuple>

namespace
{
    using DecoderTaskContext = std::tuple<std::string, int, std::size_t>;
}

Base64DecoderPipe::Base64DecoderPipe()
    : filters_(3)
{
}

Base64DecoderPipe &Base64DecoderPipe::instance()
{
    static Base64DecoderPipe pipe;
    return pipe;
}

void Base64DecoderPipe::handle(const std::string &data, int requestId)
{
    const std::size_t filterIndex =
        nextFilterIndex_.fetch_add(1) % filters_.size();
    DecoderTaskContext *context =
        new DecoderTaskContext(data, requestId, filterIndex);
    if (xTaskCreate(taskEntry, "decoder", configMINIMAL_STACK_SIZE * 4,
                    context, tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        delete context;
    }
}

Base64DecoderFilter& Base64DecoderPipe::getFilter(std::size_t index)
{
    return filters_[index];
}

void Base64DecoderPipe::taskEntry(void *context)
{
    {
        std::unique_ptr<DecoderTaskContext> request(
            static_cast<DecoderTaskContext *>(context));
        Base64DecoderPipe::instance()
            .getFilter(std::get<2>(*request))
            .handle(std::get<0>(*request), std::get<1>(*request));
    }
    vTaskDelete(nullptr);
}
