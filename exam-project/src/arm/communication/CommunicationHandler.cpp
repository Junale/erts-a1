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

    auto *request = new std::pair<std::string, int>(data, requestId);

    if (xTaskCreate(requestTaskEntry,
                    "pipeline",
                    configMINIMAL_STACK_SIZE * 4,
                    request,
                    tskIDLE_PRIORITY + 1,
                    nullptr) != pdPASS)
    {
        delete request;
    }
}

void CommunicationHandler::requestTaskEntry(void *context)
{
    std::unique_ptr<std::pair<std::string, int>> request(
        static_cast<std::pair<std::string, int> *>(context));

    const std::string &data = request->first;
    const int requestId = request->second;

    Base64DecoderPipe::instance().handle(data, requestId);

    vTaskDelete(nullptr);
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
