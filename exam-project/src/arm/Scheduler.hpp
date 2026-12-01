#ifndef ERTS_EXAM_SCHEDULER_HPP
#define ERTS_EXAM_SCHEDULER_HPP

#include "ActivationQueue.hpp"

#include <memory>
#include <stdexcept>

class Scheduler {
public:
    explicit Scheduler(ActivationQueue& activationQueue)
        : activationQueue_(activationQueue)
    {
    }

    void enqueue(std::unique_ptr<AlgorithmMethodRequest>)
    {
        throw std::logic_error("Scheduler::enqueue is not implemented");
    }

    void dispatch()
    {
        throw std::logic_error("Scheduler::dispatch is not implemented");
    }

private:
    ActivationQueue& activationQueue_;
};

#endif
