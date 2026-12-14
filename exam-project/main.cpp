#include "./src/arm/communication/CommunicationHandler.hpp"

#include <FreeRTOS.h>
#include <cppcodec/base64_rfc4648.hpp>
#include <task.h>

#include <iostream>
#include <string>

namespace
{
    void processRequest(void *)
    {
        const std::string message = "hello world hello";
        CommunicationHandler::instance().receiveRequest(
            cppcodec::base64_rfc4648::encode(message));
        vTaskDelete(nullptr);
    }
}

int main()
{
    if (xTaskCreate(processRequest, "request", configMINIMAL_STACK_SIZE * 4,
                    nullptr, tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        std::cerr << "Unable to create request task" << std::endl;
        return 1;
    }

    vTaskStartScheduler();
    std::cerr << "FreeRTOS scheduler returned unexpectedly" << std::endl;
    return 1;
}
