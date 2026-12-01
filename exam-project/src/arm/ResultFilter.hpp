#ifndef ERTS_EXAM_RESULT_FILTER_HPP
#define ERTS_EXAM_RESULT_FILTER_HPP

#include "ErrorHandler.hpp"
#include "UART.hpp"

#include <functional>
#include <list>
#include <string>
#include <utility>

class ResultFilter {
public:
    using Handler = std::function<void(const std::string&)>;

    explicit ResultFilter(
        Handler next = [](const std::string& word) { UART::instance().send(word); },
        Handler reportError = [](const std::string& error) {
            ErrorHandler::instance().report(error);
        })
        : next_(std::move(next)), reportError_(std::move(reportError))
    {
    }

    void handle(const std::list<std::string>& data)
    {
        if (!validate(data)) {
            reportError_("Expected exactly one nonempty most frequent word");
            return;
        }

        next_(data.front());
    }

private:
    bool validate(const std::list<std::string>& data)
    {
        return data.size() == 1 && !data.front().empty();
    }

    Handler next_;
    Handler reportError_;
};

#endif
