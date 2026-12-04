#include "./Scheduler.hpp"

#include <exception>
#include <new>
#include <stdexcept>
#include <utility>

Scheduler::Scheduler(ActivationQueue& activationQueue)
    : activationQueue_(activationQueue), worker_(nullptr),
      completed_(xSemaphoreCreateBinary())
{
    if (completed_ == nullptr) {
        throw std::bad_alloc();
    }
    if (xTaskCreate(&Scheduler::workerEntry, "algorithm", configMINIMAL_STACK_SIZE * 4,
                    this, tskIDLE_PRIORITY + 1, &worker_) != pdPASS) {
        vSemaphoreDelete(completed_);
        completed_ = nullptr;
        throw std::runtime_error("Unable to create algorithm worker task");
    }
}

Scheduler::~Scheduler() noexcept(false)
{
    shutdown();
}

void Scheduler::shutdown()
{
    if (stopped_) {
        return;
    }
    activationQueue_.close();
    if (xSemaphoreTake(completed_, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to wait for algorithm worker shutdown");
    }
    vSemaphoreDelete(completed_);
    completed_ = nullptr;
    worker_ = nullptr;
    stopped_ = true;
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
        } catch (const std::exception& error) {
            request->setException(error.what());
        } catch (...) {
            request->setException("Unknown algorithm request failure");
        }
    }
}

void Scheduler::workerEntry(void* context)
{
    Scheduler* scheduler = static_cast<Scheduler*>(context);
    scheduler->dispatch();
    xSemaphoreGive(scheduler->completed_);
    vTaskDelete(nullptr);
}
