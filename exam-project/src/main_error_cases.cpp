#include "communication/CommunicationHandler.hpp"

#include <FreeRTOS.h>
#include <cppcodec/base64_rfc4648.hpp>
#include <task.h>

#include <iostream>
#include <string>

int main()
{
    if (xTaskCreate(
            [](void *)
            {
                const std::string message1 =
                    "This will not be base64 encoded";

                const std::string message2 = "one one two two";

                const std::string message3 = "";

                CommunicationHandler &communication =
                    CommunicationHandler::instance();

                communication.receiveRequest(message1);

                communication.receiveRequest(
                    cppcodec::base64_rfc4648::encode(message2));

                communication.receiveRequest(
                    cppcodec::base64_rfc4648::encode(message3));

                vTaskDelete(nullptr);
            },
            "samples", configMINIMAL_STACK_SIZE * 4, nullptr,
            tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        return 1;
    }

    vTaskStartScheduler();
    return 1;
}
