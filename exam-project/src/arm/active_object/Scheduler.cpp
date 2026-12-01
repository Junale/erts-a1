#include "Scheduler.hpp"

#include <exception>
#include <utility>

Scheduler::Scheduler(ActivationQueue& activationQueue)
    : activationQueue_(activationQueue), worker_(&Scheduler::dispatch, this)
{
}

Scheduler::~Scheduler()
{
    activationQueue_.close();
    worker_.join();
}

void Scheduler::enqueue(std::unique_ptr<AlgorithmMethodRequest> request)
{
    activationQueue_.enqueue(std::move(request));
}

void Scheduler::dispatch()
{
    for (;;) {
        auto request = activationQueue_.dequeue();
        if (!request) {
            return;
        }
        try {
            request->execute();
        } catch (...) {
            request->setException(std::current_exception());
        }
    }
}
