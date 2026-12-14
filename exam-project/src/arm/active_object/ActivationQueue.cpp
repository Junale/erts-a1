#include "./ActivationQueue.hpp"

#include "../communication/ErrorHandler.hpp"

#include <utility>

namespace {
const UBaseType_t activationQueueLength = 10;

void reportError(const char *error)
{
    ErrorHandler::instance().report(error);
}

bool takeMutex(SemaphoreHandle_t mutex)
{
    if (mutex == nullptr || xSemaphoreTake(mutex, portMAX_DELAY) != pdTRUE) {
        reportError("Unable to lock activation queue");
        return false;
    }
    return true;
}

void giveMutex(SemaphoreHandle_t mutex)
{
    if (mutex == nullptr || xSemaphoreGive(mutex) != pdTRUE) {
        reportError("Unable to unlock activation queue");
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
        requests_ = nullptr;
        mutex_ = nullptr;
        reportError("Unable to create activation queue resources");
    }
}

ActivationQueue::~ActivationQueue()
{
    if (requests_ == nullptr) {
        if (mutex_ != nullptr) {
            vSemaphoreDelete(mutex_);
        }
        return;
    }

    AlgorithmMethodRequest* request = nullptr;
    while (xQueueReceive(requests_, &request, 0) == pdPASS) {
        delete request;
    }
    vQueueDelete(requests_);
    if (mutex_ != nullptr) {
        vSemaphoreDelete(mutex_);
    }
}

void ActivationQueue::enqueue(std::unique_ptr<AlgorithmMethodRequest> request)
{
    if (!request) {
        reportError("Cannot enqueue an empty algorithm request");
        return;
    }
    if (requests_ == nullptr || mutex_ == nullptr) {
        reportError("Cannot enqueue request: activation queue is unavailable");
        return;
    }
    if (!takeMutex(mutex_)) {
        return;
    }

    if (closed_) {
        giveMutex(mutex_);
        reportError("Cannot enqueue request: activation queue is closed");
        return;
    }

    AlgorithmMethodRequest* rawRequest = request.get();
    const BaseType_t status = xQueueSend(requests_, &rawRequest, portMAX_DELAY);
    giveMutex(mutex_);
    if (status != pdPASS) {
        reportError("Unable to enqueue algorithm request");
        return;
    }
    request.release();
}

std::unique_ptr<AlgorithmMethodRequest> ActivationQueue::dequeue()
{
    if (requests_ == nullptr) {
        reportError("Unable to dequeue from unavailable activation queue");
        return nullptr;
    }

    AlgorithmMethodRequest* request = nullptr;
    if (xQueueReceive(requests_, &request, portMAX_DELAY) != pdPASS) {
        reportError("Unable to dequeue algorithm request");
        return nullptr;
    }
    if (request == nullptr) {
        return nullptr; // A closed, drained queue signals the worker to stop.
    }
    return std::unique_ptr<AlgorithmMethodRequest>(request);
}

bool ActivationQueue::isEmpty() const
{
    if (requests_ == nullptr) {
        reportError("Unable to inspect unavailable activation queue");
        return true;
    }
    return uxQueueMessagesWaiting(requests_) == 0;
}

bool ActivationQueue::close()
{
    if (requests_ == nullptr || mutex_ == nullptr) {
        reportError("Unable to close unavailable activation queue");
        return false;
    }
    if (!takeMutex(mutex_)) {
        return false;
    }

    if (stopSignalSent_) {
        giveMutex(mutex_);
        return true;
    }

    closed_ = true;
    AlgorithmMethodRequest* stopSignal = nullptr;
    const BaseType_t status = xQueueSend(requests_, &stopSignal, portMAX_DELAY);
    giveMutex(mutex_);
    if (status != pdPASS) {
        reportError("Unable to stop activation queue");
        return false;
    }
    stopSignalSent_ = true;
    return true;
}
