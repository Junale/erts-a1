#ifndef ERTS_EXAM_ALGORITHM_PIPE_HPP
#define ERTS_EXAM_ALGORITHM_PIPE_HPP

#include "ActivationQueue.hpp"
#include "ResultFilter.hpp"
#include "Scheduler.hpp"

#include <future>
#include <list>
#include <stdexcept>
#include <string>
#include <vector>

class AlgorithmPipe {
public:
    static AlgorithmPipe& instance()
    {
        static AlgorithmPipe pipe;
        return pipe;
    }

    AlgorithmPipe(const AlgorithmPipe&) = delete;
    AlgorithmPipe& operator=(const AlgorithmPipe&) = delete;

    void handle(const std::string& data)
    {
        std::list<std::string> result = executeSoftware(data).get();
        getFilter().handle(result);
    }

    std::future<std::list<std::string>> executeHardware(const std::string&)
    {
        throw std::logic_error("AlgorithmPipe::executeHardware is not implemented");
    }

    std::future<std::list<std::string>> executeSoftware(const std::string&)
    {
        throw std::logic_error("AlgorithmPipe::executeSoftware is not implemented");
    }

    Scheduler& scheduler() noexcept
    {
        return scheduler_;
    }

private:
    AlgorithmPipe()
        : scheduler_(activationQueue_)
    {
    }

    ResultFilter& getFilter()
    {
        return filters_.front();
    }

    std::vector<ResultFilter> filters_{1};
    ActivationQueue activationQueue_;
    Scheduler scheduler_;
};

#endif
