#ifndef ERTS_EXAM_ALGORITHM_PIPE_HPP
#define ERTS_EXAM_ALGORITHM_PIPE_HPP

#include "ActivationQueue.hpp"
#include "Scheduler.hpp"
#include "SoftwareAlgorithmMethodRequest.hpp"

#include <future>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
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

    std::future<std::list<std::string>> executeSoftware(const std::string& data)
    {
        std::promise<std::list<std::string>> promise;
        auto future = promise.get_future();
        scheduler_.enqueue(
            std::make_unique<SoftwareAlgorithmMethodRequest>(data, std::move(promise)));
        return future;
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
