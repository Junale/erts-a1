#include "./ResultFilter.hpp"
#include "../communication/CommunicationHandler.hpp"

#include <stdexcept>

void ResultFilter::handle(const std::list<std::string>& data)
{
    if (!validate(data)) {
        throw std::invalid_argument("Expected exactly one nonempty most frequent word");
    }
    CommunicationHandler::instance().sendResponse(data.front());
}

bool ResultFilter::validate(const std::list<std::string>& data)
{
    return data.size() == 1 && !data.front().empty();
}
