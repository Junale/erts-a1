#include "./CommunicationHandler.hpp"
#include "../decoder/Base64DecoderPipe.hpp"
#include "./ErrorHandler.hpp"

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>

#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <utility>

namespace
{
    void requestTaskEntry(void *context)
    {
        {

            std::unique_ptr<std::pair<std::string, int>> request(
                static_cast<std::pair<std::string, int> *>(context));
            const std::list<std::string> &data = std::get<0>(*request);
            const int requestId = std::get<1>(*request);

            Base64DecoderPipe::instance().handle(data, requestId);
        }
        vTaskDelete(nullptr);
    }
}

CommunicationHandler::CommunicationHandler() = default;

CommunicationHandler::~CommunicationHandler() = default;

CommunicationHandler &CommunicationHandler::instance()
{
    static CommunicationHandler handler;
    return handler;
}

void CommunicationHandler::receiveRequest(const std::string &data)
{
    const int requestId = getRequestId();

    std::pair<std::string, int> *request =
        new std::pair<std::string, int>(data, requestId);
    if (xTaskCreate(requestTaskEntry, "pipeline", configMINIMAL_STACK_SIZE * 4,
                    request, tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        delete request;
    }
}

int CommunicationHandler::getRequestId()
{
    return requestId_.fetch_add(1) + 1;
}

void CommunicationHandler::sendResponse(const std::string &data)
{
    static SemaphoreHandle_t responseMutex = xSemaphoreCreateMutex();
    xSemaphoreTake(responseMutex, portMAX_DELAY);
    std::cout << data << std::endl;
    xSemaphoreGive(responseMutex);
}
