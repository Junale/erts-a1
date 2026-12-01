#include "ActivationQueue.hpp"

#include <stdexcept>
#include <utility>

void ActivationQueue::enqueue(std::unique_ptr<AlgorithmMethodRequest> request)
{
    if (!request) {
        throw std::invalid_argument("Cannot enqueue an empty algorithm request");
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_) {
            throw std::logic_error("Activation queue is closed");
        }
        requests_.push(std::move(request));
    }
    available_.notify_one();
}

std::unique_ptr<AlgorithmMethodRequest> ActivationQueue::dequeue()
{
    std::unique_lock<std::mutex> lock(mutex_);
    available_.wait(lock, [this] { return closed_ || !requests_.empty(); });
    if (requests_.empty()) {
        return nullptr; // A closed, drained queue signals the worker to stop.
    }
    auto request = std::move(requests_.front());
    requests_.pop();
    return request;
}

bool ActivationQueue::isEmpty() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return requests_.empty();
}

void ActivationQueue::close()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
    }
    available_.notify_all();
}
