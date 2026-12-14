#include "./ResultFilter.hpp"
#include "../communication/CommunicationHandler.hpp"

#include <stdexcept>
#include <string>

void ResultFilter::handle(const std::list<std::string>& hardwareData,
                          double hardwareExecutionTime,
                          const std::list<std::string>& softwareData,
                          double softwareExecutionTime)
{
    if (!validate(hardwareData) || !validate(softwareData)) {
        throw std::invalid_argument("Expected exactly one nonempty most frequent word");
    }
    const std::string response =
        "Hardware result: " + hardwareData.front() +
        "\nHardware execution time: " + std::to_string(hardwareExecutionTime) +
        " ms\nSoftware result: " + softwareData.front() +
        "\nSoftware execution time: " + std::to_string(softwareExecutionTime) +
        " ms";
    CommunicationHandler::instance().sendResponse(response);
}

bool ResultFilter::validate(const std::list<std::string>& data)
{
    return data.size() == 1 && !data.front().empty();
}
