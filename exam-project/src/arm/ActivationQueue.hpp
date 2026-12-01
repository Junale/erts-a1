#ifndef ERTS_EXAM_ACTIVATION_QUEUE_HPP
#define ERTS_EXAM_ACTIVATION_QUEUE_HPP

#include "AlgorithmMethodRequest.hpp"

#include <memory>
#include <queue>
#include <stdexcept>

class ActivationQueue {
public:
    void enqueue(std::unique_ptr<AlgorithmMethodRequest>)
    {
        throw std::logic_error("ActivationQueue::enqueue is not implemented");
    }

    std::unique_ptr<AlgorithmMethodRequest> dequeue()
    {
        throw std::logic_error("ActivationQueue::dequeue is not implemented");
    }

    bool isEmpty() const
    {
        throw std::logic_error("ActivationQueue::isEmpty is not implemented");
    }

private:
    std::queue<std::unique_ptr<AlgorithmMethodRequest>> requests_;
};

#endif
