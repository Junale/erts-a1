#include "./src/arm/communication/CommunicationHandler.hpp"

#include <FreeRTOS.h>
#include <cppcodec/base64_rfc4648.hpp>
#include <task.h>

#include <iostream>
#include <string>

namespace
{
    void submitSampleRequests(void*)
    {
        const std::string messages[] = {
            "hello world hello",
            "Ohh this? This is just a little something I whipped up.",
            "Can you crack my code, or will my code crack you? I'll let you find out!"};

        CommunicationHandler& communication = CommunicationHandler::instance();
        for (const std::string& message : messages)
        {
            communication.receiveRequest(
                cppcodec::base64_rfc4648::encode(message));
        }
        vTaskDelete(nullptr);
    }
}

int main()
{
    if (xTaskCreate(submitSampleRequests, "samples",
                    configMINIMAL_STACK_SIZE * 4, nullptr,
                    tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        std::cerr << "Unable to create sample request task" << std::endl;
        return 1;
    }

    vTaskStartScheduler();
    std::cerr << "FreeRTOS scheduler returned unexpectedly" << std::endl;
    return 1;
}
