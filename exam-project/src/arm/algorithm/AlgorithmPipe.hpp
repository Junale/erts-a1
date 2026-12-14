#ifndef ERTS_EXAM_ALGORITHM_PIPE_HPP
#define ERTS_EXAM_ALGORITHM_PIPE_HPP

#include "../active_object/ActivationQueue.hpp"
#include "../active_object/Scheduler.hpp"

#include <string>

class AlgorithmPipe
{
public:
    static AlgorithmPipe &instance();

    AlgorithmPipe(const AlgorithmPipe &) = delete;
    AlgorithmPipe &operator=(const AlgorithmPipe &) = delete;

    void handle(const std::string &data, int requestId);

    void executeHardware(const std::string &data, int requestId);
    void executeSoftware(const std::string &data, int requestId);
    Scheduler &scheduler() noexcept;

private:
    AlgorithmPipe();

    ActivationQueue activationQueue_;
    Scheduler scheduler_;
};

#endif
