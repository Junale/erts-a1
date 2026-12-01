#ifndef ERTS_EXAM_ERROR_HANDLER_HPP
#define ERTS_EXAM_ERROR_HANDLER_HPP

#include <string>

class ErrorHandler {
public:
    static ErrorHandler& instance();

    ErrorHandler(const ErrorHandler&) = delete;
    ErrorHandler& operator=(const ErrorHandler&) = delete;

    void report(const std::string& error);

private:
    ErrorHandler() = default;
};

#endif
