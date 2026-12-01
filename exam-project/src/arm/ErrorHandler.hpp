#ifndef ERTS_EXAM_ERROR_HANDLER_HPP
#define ERTS_EXAM_ERROR_HANDLER_HPP

#include <string>

class ErrorHandler {
public:
    static ErrorHandler& instance()
    {
        static ErrorHandler handler;
        return handler;
    }

    ErrorHandler(const ErrorHandler&) = delete;
    ErrorHandler& operator=(const ErrorHandler&) = delete;

    void report(const std::string& error);

private:
    ErrorHandler() = default;
};

#include "CommunicationHandler.hpp"

inline void ErrorHandler::report(const std::string& error)
{
    CommunicationHandler::instance().sendResponse("ERROR: " + error);
}

#endif
