#ifndef ERTS_EXAM_SCHEDULER_HPP
#define ERTS_EXAM_SCHEDULER_HPP

#include "ActivationQueue.hpp"

#include <exception>
#include <memory>
#include <thread>
#include <utility>

class Scheduler {
public:
    explicit Scheduler(ActivationQueue& activationQueue)
        : activationQueue_(activationQueue), worker_(&Scheduler::dispatch, this)
    {
    }

    ~Scheduler()
    {
        activationQueue_.close();
        worker_.join();
    }

    void enqueue(std::unique_ptr<AlgorithmMethodRequest> request)
    {
        activationQueue_.enqueue(std::move(request));
    }

    void dispatch()
    {
        while (auto request = activationQueue_.dequeue()) {
            try {
                request->execute();
            } catch (...) {
                request->setException(std::current_exception());
            }
        }
    }

private:
    ActivationQueue& activationQueue_;
    std::thread worker_;
};

#endif
