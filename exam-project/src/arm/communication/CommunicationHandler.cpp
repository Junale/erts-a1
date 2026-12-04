#include "./CommunicationHandler.hpp"
#include "../algorithm/AlgorithmPipe.hpp"
#include "../decoder/Base64DecoderPipe.hpp"
#include "./ErrorHandler.hpp"

#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

namespace {
const UBaseType_t communicationQueueLength = 10;
}

CommunicationHandler::CommunicationHandler()
    : requestQueue_(xQueueCreate(communicationQueueLength, sizeof(std::string*))),
      responseQueue_(xQueueCreate(communicationQueueLength, sizeof(std::string*))),
      lifecycleMutex_(xSemaphoreCreateMutex()),
      requestTaskDone_(xSemaphoreCreateBinary()),
      responseTaskDone_(xSemaphoreCreateBinary()),
      requestTask_(nullptr), responseTask_(nullptr)
{
    if (requestQueue_ == nullptr || responseQueue_ == nullptr ||
        lifecycleMutex_ == nullptr || requestTaskDone_ == nullptr ||
        responseTaskDone_ == nullptr) {
        if (requestQueue_ != nullptr) {
            vQueueDelete(requestQueue_);
        }
        if (responseQueue_ != nullptr) {
            vQueueDelete(responseQueue_);
        }
        if (lifecycleMutex_ != nullptr) {
            vSemaphoreDelete(lifecycleMutex_);
        }
        if (requestTaskDone_ != nullptr) {
            vSemaphoreDelete(requestTaskDone_);
        }
        if (responseTaskDone_ != nullptr) {
            vSemaphoreDelete(responseTaskDone_);
        }
        throw std::bad_alloc();
    }
}

CommunicationHandler::~CommunicationHandler()
{
    std::string* message = nullptr;
    while (xQueueReceive(requestQueue_, &message, 0) == pdPASS) {
        delete message;
    }
    while (xQueueReceive(responseQueue_, &message, 0) == pdPASS) {
        delete message;
    }
    vQueueDelete(requestQueue_);
    vQueueDelete(responseQueue_);
    vSemaphoreDelete(lifecycleMutex_);
    vSemaphoreDelete(requestTaskDone_);
    vSemaphoreDelete(responseTaskDone_);
}

CommunicationHandler& CommunicationHandler::instance()
{
    static CommunicationHandler handler;
    return handler;
}

void CommunicationHandler::run()
{
    if (xSemaphoreTake(lifecycleMutex_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to lock communication handler");
    }
    if (started_ || stopped_) {
        xSemaphoreGive(lifecycleMutex_);
        throw std::logic_error("Communication handler cannot be started");
    }
    started_ = true;
    if (xSemaphoreGive(lifecycleMutex_) != pdTRUE) {
        throw std::runtime_error("Unable to unlock communication handler");
    }

    if (xTaskCreate(&CommunicationHandler::requestTaskEntry, "requests",
                    configMINIMAL_STACK_SIZE * 4, this, tskIDLE_PRIORITY + 1,
                    &requestTask_) != pdPASS) {
        started_ = false;
        throw std::runtime_error("Unable to create request handler task");
    }
    if (xTaskCreate(&CommunicationHandler::responseTaskEntry, "responses",
                    configMINIMAL_STACK_SIZE * 4, this, tskIDLE_PRIORITY + 1,
                    &responseTask_) != pdPASS) {
        vTaskDelete(requestTask_);
        requestTask_ = nullptr;
        started_ = false;
        throw std::runtime_error("Unable to create response handler task");
    }
    vTaskStartScheduler();
    vTaskDelete(requestTask_);
    vTaskDelete(responseTask_);
    requestTask_ = nullptr;
    responseTask_ = nullptr;
    started_ = false;
    throw std::runtime_error("FreeRTOS scheduler failed to start");
}

void CommunicationHandler::sendRequest(const std::string& data)
{
    std::unique_ptr<std::string> request(new std::string(data));
    if (xSemaphoreTake(lifecycleMutex_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to lock communication handler");
    }
    if (stopping_) {
        xSemaphoreGive(lifecycleMutex_);
        throw std::logic_error("Communication handler is stopping");
    }
    std::string* rawRequest = request.get();
    const BaseType_t status = xQueueSend(requestQueue_, &rawRequest, portMAX_DELAY);
    if (status == pdPASS) {
        request.release();
    }
    const BaseType_t unlockStatus = xSemaphoreGive(lifecycleMutex_);
    if (status != pdPASS) {
        throw std::runtime_error("Unable to enqueue communication request");
    }
    if (unlockStatus != pdTRUE) {
        throw std::runtime_error("Unable to unlock communication handler");
    }
}

void CommunicationHandler::shutdown()
{
    if (xTaskGetCurrentTaskHandle() == requestTask_ ||
        xTaskGetCurrentTaskHandle() == responseTask_) {
        throw std::logic_error("Communication tasks cannot shut themselves down");
    }
    if (xSemaphoreTake(lifecycleMutex_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to lock communication handler");
    }
    if (!started_ || stopping_) {
        xSemaphoreGive(lifecycleMutex_);
        throw std::logic_error("Communication handler is not available to stop");
    }
    stopping_ = true;
    if (xSemaphoreGive(lifecycleMutex_) != pdTRUE) {
        throw std::runtime_error("Unable to unlock communication handler");
    }

    std::string* stopSignal = nullptr;
    if (xQueueSend(requestQueue_, &stopSignal, portMAX_DELAY) != pdPASS ||
        xSemaphoreTake(requestTaskDone_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to stop request handler task");
    }
    if (algorithmPipeUsed_) {
        AlgorithmPipe::instance().scheduler().shutdown();
    }
    if (xQueueSend(responseQueue_, &stopSignal, portMAX_DELAY) != pdPASS ||
        xSemaphoreTake(responseTaskDone_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to stop response handler task");
    }

    requestTask_ = nullptr;
    responseTask_ = nullptr;
    if (xSemaphoreTake(lifecycleMutex_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to lock communication handler");
    }
    stopped_ = true;
    if (xSemaphoreGive(lifecycleMutex_) != pdTRUE) {
        throw std::runtime_error("Unable to unlock communication handler");
    }
}

void CommunicationHandler::handleRequests()
{
    for (;;) {
        // Replace queue input with a complete-message UART read when the hardware path is ready.
        std::unique_ptr<std::string> request(dequeue(requestQueue_));
        if (!request) {
            return;
        }
        handleRequest(*request);
    }
}

void CommunicationHandler::handleRequest(const std::string& data)
{
    algorithmPipeUsed_ = true;
    try {
        Base64DecoderPipe::instance().handle(data);
    } catch (const std::exception& error) {
        ErrorHandler::instance().report(error.what());
    }
}

void CommunicationHandler::sendResponse(const std::string& data)
{
    std::unique_ptr<std::string> response(new std::string(data));
    std::string* rawResponse = response.get();
    if (xQueueSend(responseQueue_, &rawResponse, portMAX_DELAY) != pdPASS) {
        throw std::runtime_error("Unable to enqueue communication response");
    }
    response.release();
}

void CommunicationHandler::handleResponses()
{
    for (;;) {
        // Replace console output with UART transmission when the hardware path is ready.
        std::unique_ptr<std::string> response(dequeue(responseQueue_));
        if (!response) {
            return;
        }
        std::cout << *response << std::endl;
    }
}

std::string CommunicationHandler::takeResponse()
{
    std::unique_ptr<std::string> response(dequeue(responseQueue_));
    if (!response) {
        throw std::runtime_error("Communication response queue is closed");
    }
    return std::move(*response);
}

std::string* CommunicationHandler::dequeue(QueueHandle_t queue)
{
    std::string* message = nullptr;
    if (xQueueReceive(queue, &message, portMAX_DELAY) != pdPASS) {
        throw std::runtime_error("Unable to receive communication message");
    }
    return message;
}

void CommunicationHandler::requestTaskEntry(void* context)
{
    CommunicationHandler* handler = static_cast<CommunicationHandler*>(context);
    handler->handleRequests();
    xSemaphoreGive(handler->requestTaskDone_);
    vTaskDelete(nullptr);
}

void CommunicationHandler::responseTaskEntry(void* context)
{
    CommunicationHandler* handler = static_cast<CommunicationHandler*>(context);
    handler->handleResponses();
    xSemaphoreGive(handler->responseTaskDone_);
    vTaskDelete(nullptr);
}
