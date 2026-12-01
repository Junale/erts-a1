#ifndef ERTS_EXAM_ACTIVATION_QUEUE_HPP
#define ERTS_EXAM_ACTIVATION_QUEUE_HPP

#include "AlgorithmMethodRequest.hpp"

#include <condition_variable>
#include <memory>
#include <mutex>
#include <queue>

class ActivationQueue {
public:
    void enqueue(std::unique_ptr<AlgorithmMethodRequest> request);
    std::unique_ptr<AlgorithmMethodRequest> dequeue();
    bool isEmpty() const;
    void close();

private:
    std::queue<std::unique_ptr<AlgorithmMethodRequest>> requests_;
    mutable std::mutex mutex_;
    std::condition_variable available_;
    bool closed_ = false;
};

#endif
