#ifndef ERTS_EXAM_ALGORITHM_PIPE_HPP
#define ERTS_EXAM_ALGORITHM_PIPE_HPP

#include "ActivationQueue.hpp"
#include "ResultFilter.hpp"
#include "Scheduler.hpp"

#include <future>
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

    void handle(const std::string&)
    {
        throw std::logic_error("AlgorithmPipe::handle is not implemented");
    }

    std::future<AlgorithmResult> executeHardware(const std::string&)
    {
        throw std::logic_error("AlgorithmPipe::executeHardware is not implemented");
    }

    std::future<AlgorithmResult> executeSoftware(const std::string&)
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
        throw std::logic_error("AlgorithmPipe::getFilter is not implemented");
    }

    std::vector<ResultFilter> filters_;
    ActivationQueue activationQueue_;
    Scheduler scheduler_;
};

#endif
