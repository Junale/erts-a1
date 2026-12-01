#ifndef ERTS_EXAM_ERROR_HANDLER_HPP
#define ERTS_EXAM_ERROR_HANDLER_HPP

#include "UART.hpp"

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

    void report(const std::string& error)
    {
        UART::instance().send("ERROR: " + error);
    }

private:
    ErrorHandler() = default;
};

#endif
