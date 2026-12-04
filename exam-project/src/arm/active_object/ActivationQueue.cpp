#include "./ActivationQueue.hpp"

#include <new>
#include <stdexcept>
#include <utility>

namespace {
const UBaseType_t activationQueueLength = 10;

void takeMutex(SemaphoreHandle_t mutex)
{
    if (xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to lock activation queue");
    }
}

void giveMutex(SemaphoreHandle_t mutex)
{
    if (xSemaphoreGive(mutex) != pdTRUE) {
        throw std::runtime_error("Unable to unlock activation queue");
    }
}
}

ActivationQueue::ActivationQueue()
    : requests_(xQueueCreate(activationQueueLength, sizeof(AlgorithmMethodRequest*))),
      mutex_(xSemaphoreCreateMutex())
{
    if (requests_ == nullptr || mutex_ == nullptr) {
        if (requests_ != nullptr) {
            vQueueDelete(requests_);
        }
        if (mutex_ != nullptr) {
            vSemaphoreDelete(mutex_);
        }
        throw std::bad_alloc();
    }
}

ActivationQueue::~ActivationQueue()
{
    AlgorithmMethodRequest* request = nullptr;
    while (xQueueReceive(requests_, &request, 0) == pdPASS) {
        delete request;
    }
    vQueueDelete(requests_);
    vSemaphoreDelete(mutex_);
}

void ActivationQueue::enqueue(std::unique_ptr<AlgorithmMethodRequest> request)
{
    if (!request) {
        throw std::invalid_argument("Cannot enqueue an empty algorithm request");
    }
    takeMutex(mutex_);
    if (closed_) {
        giveMutex(mutex_);
        throw std::logic_error("Activation queue is closed");
    }

    AlgorithmMethodRequest* rawRequest = request.get();
    const BaseType_t status = xQueueSend(requests_, &rawRequest, portMAX_DELAY);
    const BaseType_t unlockStatus = xSemaphoreGive(mutex_);
    if (status != pdPASS) {
        throw std::runtime_error("Unable to enqueue algorithm request");
    }
    request.release();
    if (unlockStatus != pdTRUE) {
        throw std::runtime_error("Unable to unlock activation queue");
    }
}

std::unique_ptr<AlgorithmMethodRequest> ActivationQueue::dequeue()
{
    AlgorithmMethodRequest* request = nullptr;
    if (xQueueReceive(requests_, &request, portMAX_DELAY) != pdPASS) {
        throw std::runtime_error("Unable to dequeue algorithm request");
    }
    if (request == nullptr) {
        return nullptr; // A closed, drained queue signals the worker to stop.
    }
    return std::unique_ptr<AlgorithmMethodRequest>(request);
}

bool ActivationQueue::isEmpty() const
{
    return uxQueueMessagesWaiting(requests_) == 0;
}

void ActivationQueue::close()
{
    takeMutex(mutex_);
    if (closed_) {
        giveMutex(mutex_);
        return;
    }
    closed_ = true;
    AlgorithmMethodRequest* stopSignal = nullptr;
    const BaseType_t status = xQueueSend(requests_, &stopSignal, portMAX_DELAY);
    const BaseType_t unlockStatus = xSemaphoreGive(mutex_);
    if (status != pdPASS) {
        throw std::runtime_error("Unable to stop activation queue");
    }
    if (unlockStatus != pdTRUE) {
        throw std::runtime_error("Unable to unlock activation queue");
    }
}
