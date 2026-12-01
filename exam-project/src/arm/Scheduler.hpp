#ifndef ERTS_EXAM_SCHEDULER_HPP
#define ERTS_EXAM_SCHEDULER_HPP

#include "ActivationQueue.hpp"

#include <memory>
#include <thread>

class Scheduler {
public:
    explicit Scheduler(ActivationQueue& activationQueue);
    ~Scheduler();

    void enqueue(std::unique_ptr<AlgorithmMethodRequest> request);
    void dispatch();

private:
    ActivationQueue& activationQueue_;
    std::thread worker_;
};

#endif
