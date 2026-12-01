#ifndef ERTS_EXAM_RESULT_FILTER_HPP
#define ERTS_EXAM_RESULT_FILTER_HPP

#include <functional>
#include <list>
#include <string>
#include <utility>

class ResultFilter {
public:
    using Handler = std::function<void(const std::string&)>;

    ResultFilter();

    explicit ResultFilter(Handler next, Handler reportError)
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

#include "CommunicationHandler.hpp"
#include "ErrorHandler.hpp"

inline ResultFilter::ResultFilter()
    : ResultFilter(
          [](const std::string& word) {
              CommunicationHandler::instance().sendResponse(word);
          },
          [](const std::string& error) { ErrorHandler::instance().report(error); })
{
}

#endif
