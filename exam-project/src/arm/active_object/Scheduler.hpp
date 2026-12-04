#ifndef ERTS_EXAM_SCHEDULER_HPP
#define ERTS_EXAM_SCHEDULER_HPP

#include "./ActivationQueue.hpp"

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>

#include <memory>

class Scheduler {
public:
    explicit Scheduler(ActivationQueue& activationQueue);
    ~Scheduler() noexcept(false);

    void enqueue(std::unique_ptr<AlgorithmMethodRequest> request);
    void shutdown();
    void dispatch();

private:
    static void workerEntry(void* context);

    ActivationQueue& activationQueue_;
    TaskHandle_t worker_;
    SemaphoreHandle_t completed_;
    bool stopped_ = false;
};

#endif
