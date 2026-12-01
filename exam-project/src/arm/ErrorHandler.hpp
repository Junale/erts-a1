#ifndef ERTS_EXAM_ERROR_HANDLER_HPP
#define ERTS_EXAM_ERROR_HANDLER_HPP

#include <stdexcept>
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

    void report(const std::string&)
    {
        throw std::logic_error("ErrorHandler::report is not implemented");
    }

private:
    ErrorHandler() = default;
};

#endif
