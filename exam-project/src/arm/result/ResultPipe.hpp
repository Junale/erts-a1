#ifndef ERTS_EXAM_RESULT_PIPE_HPP
#define ERTS_EXAM_RESULT_PIPE_HPP

#include "./ResultFilter.hpp"

#include <atomic>
#include <cstddef>
#include <list>
#include <string>
#include <vector>

class ResultPipe
{
public:
    static ResultPipe &instance();

    ResultPipe(const ResultPipe &) = delete;
    ResultPipe &operator=(const ResultPipe &) = delete;

    void handle(const std::list<std::string> &data,
                double executionTime,
                int requestId,
                std::string executionType);

private:
    ResultPipe();
    ResultFilter &getFilter(std::size_t index);
    static void taskEntry(void *context);

    std::vector<ResultFilter> filters_;
    std::atomic<std::size_t> nextFilterIndex_{0};
};

#endif
