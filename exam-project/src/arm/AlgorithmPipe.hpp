#ifndef ERTS_EXAM_ALGORITHM_PIPE_HPP
#define ERTS_EXAM_ALGORITHM_PIPE_HPP

#include "ActivationQueue.hpp"
#include "Scheduler.hpp"

#include <future>
#include <list>
#include <stdexcept>
#include <string>
#include <vector>

class ResultFilter;

class AlgorithmPipe {
public:
    static AlgorithmPipe& instance();

    AlgorithmPipe(const AlgorithmPipe&) = delete;
    AlgorithmPipe& operator=(const AlgorithmPipe&) = delete;

    void handle(const std::string& data);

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
    AlgorithmPipe();
    ResultFilter& getFilter();

    std::vector<ResultFilter> filters_;
    ActivationQueue activationQueue_;
    Scheduler scheduler_;
};

#include "ResultFilter.hpp"

inline AlgorithmPipe::AlgorithmPipe()
    : filters_(1), scheduler_(activationQueue_)
{
}

inline AlgorithmPipe& AlgorithmPipe::instance()
{
    static AlgorithmPipe pipe;
    return pipe;
}

inline void AlgorithmPipe::handle(const std::string& data)
{
    std::list<std::string> result = executeSoftware(data).get();
    getFilter().handle(result);
}

inline ResultFilter& AlgorithmPipe::getFilter()
{
    return filters_.front();
}

#endif
