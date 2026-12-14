#include "./ResultFilter.hpp"
#include "../communication/CommunicationHandler.hpp"
#include "../communication/ErrorHandler.hpp"

#include <FreeRTOS.h>
#include <task.h>

#include <exception>
#include <memory>
#include <new>
#include <string>

namespace
{
    struct ResultTaskData
    {
        std::list<std::string> hardwareData;
        double hardwareExecutionTime;
        std::list<std::string> softwareData;
        double softwareExecutionTime;

        ResultTaskData(const std::list<std::string>& hardware,
                       double hardwareTime,
                       const std::list<std::string>& software,
                       double softwareTime)
            : hardwareData(hardware), hardwareExecutionTime(hardwareTime),
              softwareData(software), softwareExecutionTime(softwareTime)
        {
        }
    };

    bool hasSingleWinner(const std::list<std::string>& data)
    {
        return data.size() == 1 && !data.front().empty();
    }

    void resultTaskEntry(void* context)
    {
        {
            std::unique_ptr<ResultTaskData> result(
                static_cast<ResultTaskData*>(context));
            try
            {
                if (!hasSingleWinner(result->hardwareData) ||
                    !hasSingleWinner(result->softwareData))
                {
                    ErrorHandler::instance().report(
                        "Expected exactly one nonempty most frequent word");
                }
                else
                {
                    const std::string response =
                        "Hardware result: " + result->hardwareData.front() +
                        "\nHardware execution time: " +
                        std::to_string(result->hardwareExecutionTime) +
                        " ms\nSoftware result: " +
                        result->softwareData.front() +
                        "\nSoftware execution time: " +
                        std::to_string(result->softwareExecutionTime) + " ms";
                    CommunicationHandler::instance().sendResponse(response);
                }
            }
            catch (const std::exception& error)
            {
                ErrorHandler::instance().report(error.what());
            }
            catch (...)
            {
                ErrorHandler::instance().report("Unknown result processing failure");
            }
        }
        vTaskDelete(nullptr);
    }
}

void ResultFilter::handle(const std::list<std::string>& hardwareData,
                          double hardwareExecutionTime,
                          const std::list<std::string>& softwareData,
                          double softwareExecutionTime)
{
    ResultTaskData* result = nullptr;
    try
    {
        result = new ResultTaskData(hardwareData, hardwareExecutionTime,
                                    softwareData, softwareExecutionTime);
    }
    catch (const std::exception& error)
    {
        ErrorHandler::instance().report(error.what());
        return;
    }
    catch (...)
    {
        ErrorHandler::instance().report("Unknown result task allocation failure");
        return;
    }

    if (xTaskCreate(taskEntry, "results", configMINIMAL_STACK_SIZE * 4,
                    result, tskIDLE_PRIORITY + 1, nullptr) != pdPASS)
    {
        delete result;
        ErrorHandler::instance().report("Unable to create result filter task");
    }
}

void ResultFilter::taskEntry(void* context)
{
    resultTaskEntry(context);
}
