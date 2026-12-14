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

namespace
{
    void requestTaskEntry(void *context)
    {
        {
            std::unique_ptr<std::string> request(
                static_cast<std::string *>(context));
            try
            {
                Base64DecoderPipe::instance().handle(*request);
            }
            catch (const std::exception &error)
            {
                ErrorHandler::instance().report(error.what());
            }
            catch (...)
            {
                ErrorHandler::instance().report("Unknown request processing failure");
            }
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
    try
    {
        std::string *request = new std::string(data);
        if (xTaskCreate(requestTaskEntry, "pipeline", configMINIMAL_STACK_SIZE * 4,
                        request, tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
        {
            delete request;
            ErrorHandler::instance().report("Unable to create pipeline task");
        }
    }
    catch (const std::exception &error)
    {
        ErrorHandler::instance().report(error.what());
    }
    catch (...)
    {
        ErrorHandler::instance().report("Unknown communication request failure");
    }
}

void CommunicationHandler::sendResponse(const std::string &data)
{
    // Replace console output with UART transmission when the hardware path is ready.
    static SemaphoreHandle_t responseMutex = xSemaphoreCreateMutex();
    if (responseMutex == nullptr)
    {
        std::cerr << "ERROR: Unable to create response mutex" << std::endl;
        return;
    }
    if (xSemaphoreTake(responseMutex, portMAX_DELAY) != pdTRUE)
    {
        std::cerr << "ERROR: Unable to lock response transport" << std::endl;
        return;
    }
    std::cout << data << std::endl;
    if (xSemaphoreGive(responseMutex) != pdTRUE)
    {
        std::cerr << "ERROR: Unable to unlock response transport" << std::endl;
    }
}
