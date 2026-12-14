#ifndef ERTS_EXAM_ACTIVATION_QUEUE_HPP
#define ERTS_EXAM_ACTIVATION_QUEUE_HPP

#include "./AlgorithmMethodRequest.hpp"

#include <FreeRTOS.h>
#include <queue.h>
#include <semphr.h>

#include <memory>

class ActivationQueue {
public:
    ActivationQueue();
    ~ActivationQueue();

    ActivationQueue(const ActivationQueue&) = delete;
    ActivationQueue& operator=(const ActivationQueue&) = delete;

    void enqueue(std::unique_ptr<AlgorithmMethodRequest> request);
    std::unique_ptr<AlgorithmMethodRequest> dequeue();
    bool isEmpty() const;
    bool close();

private:
    QueueHandle_t requests_;
    SemaphoreHandle_t mutex_;
    bool closed_ = false;
    bool stopSignalSent_ = false;
};

#endif
