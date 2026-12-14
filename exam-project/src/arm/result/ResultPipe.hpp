#ifndef ERTS_EXAM_RESULT_PIPE_HPP
#define ERTS_EXAM_RESULT_PIPE_HPP

#include "./ResultFilter.hpp"

#include <list>
#include <string>
#include <vector>

class ResultPipe {
public:
    static ResultPipe& instance();

    ResultPipe(const ResultPipe&) = delete;
    ResultPipe& operator=(const ResultPipe&) = delete;

    void handle(const std::list<std::string>& hardwareData,
                double hardwareExecutionTime,
                const std::list<std::string>& softwareData,
                double softwareExecutionTime);

private:
    ResultPipe();
    ResultFilter& getFilter();

    std::vector<ResultFilter> filters_;
};

#endif
