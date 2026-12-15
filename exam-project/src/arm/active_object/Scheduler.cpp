#include "./Scheduler.hpp"

#include "../communication/ErrorHandler.hpp"

#include <utility>

Scheduler::Scheduler(ActivationQueue &activationQueue)
    : activationQueue_(activationQueue), worker_(nullptr),
      completed_(xSemaphoreCreateBinary())
{
    if (completed_ == nullptr)
    {
        return;
    }
    if (xTaskCreate(&Scheduler::workerEntry, "algorithm", configMINIMAL_STACK_SIZE * 8,
                    this, tskIDLE_PRIORITY + 1, &worker_) != pdPASS)
    {
        vSemaphoreDelete(completed_);
        completed_ = nullptr;
    }
}

Scheduler::~Scheduler()
{
    if (stopped_)
    {
        return;
    }

    if (worker_ != nullptr)
    {
        if (activationQueue_.close())
        {
            if (completed_ != nullptr &&
                xSemaphoreTake(completed_, portMAX_DELAY) != pdTRUE)
            {
                vTaskDelete(worker_);
            }
        }
        else
        {
            vTaskDelete(worker_);
        }
    }

    if (completed_ != nullptr)
    {
        vSemaphoreDelete(completed_);
    }
    completed_ = nullptr;
    worker_ = nullptr;
    stopped_ = true;
}

void Scheduler::enqueue(std::unique_ptr<AlgorithmMethodRequest> request)
{
    if (worker_ == nullptr)
    {
        return;
    }
    activationQueue_.enqueue(std::move(request));
}

void Scheduler::dispatch()
{
    for (;;)
    {
        auto request = activationQueue_.dequeue();
        if (!request)
        {
            return;
        }
        request->execute();
    }
}

void Scheduler::workerEntry(void *context)
{
    Scheduler *scheduler = static_cast<Scheduler *>(context);
    scheduler->dispatch();
    vTaskDelete(nullptr);
}
