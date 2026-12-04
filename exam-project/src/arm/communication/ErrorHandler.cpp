#include "./ErrorHandler.hpp"
#include "./CommunicationHandler.hpp"

ErrorHandler& ErrorHandler::instance()
{
    static ErrorHandler handler;
    return handler;
}

void ErrorHandler::report(const std::string& error)
{
    CommunicationHandler::instance().sendResponse("ERROR: " + error);
}
