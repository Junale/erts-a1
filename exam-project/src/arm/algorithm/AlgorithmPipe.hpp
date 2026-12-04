#ifndef ERTS_EXAM_ALGORITHM_PIPE_HPP
#define ERTS_EXAM_ALGORITHM_PIPE_HPP

#include "../active_object/ActivationQueue.hpp"
#include "../active_object/Scheduler.hpp"
#include "./ResultFilter.hpp"

#include <list>
#include <string>
#include <vector>

class AlgorithmPipe {
public:
    static AlgorithmPipe& instance();

    AlgorithmPipe(const AlgorithmPipe&) = delete;
    AlgorithmPipe& operator=(const AlgorithmPipe&) = delete;

    void handle(const std::string& data);

    AlgorithmResult executeHardware(const std::string& data);
    AlgorithmResult executeSoftware(const std::string& data);
    Scheduler& scheduler() noexcept;

private:
    AlgorithmPipe();
    ResultFilter& getFilter();

    std::vector<ResultFilter> filters_;
    ActivationQueue activationQueue_;
    Scheduler scheduler_;
};

#endif
