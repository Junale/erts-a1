#include "./AlgorithmMethodRequest.hpp"

#include <new>
#include <stdexcept>
#include <utility>

AlgorithmResult::State::State()
    : ready(xSemaphoreCreateBinary()), failed(false), references(1)
{
    if (ready == nullptr) {
        throw std::bad_alloc();
    }
}

AlgorithmResult::State::~State()
{
    vSemaphoreDelete(ready);
}

void AlgorithmResult::State::retain()
{
    taskENTER_CRITICAL();
    ++references;
    taskEXIT_CRITICAL();
}

void AlgorithmResult::State::release()
{
    bool destroy = false;
    taskENTER_CRITICAL();
    destroy = (--references == 0);
    taskEXIT_CRITICAL();
    if (destroy) {
        delete this;
    }
}

AlgorithmResult::AlgorithmResult()
    : state_(new State())
{
}

AlgorithmResult::~AlgorithmResult()
{
    if (state_ != nullptr) {
        state_->release();
    }
}

AlgorithmResult::AlgorithmResult(AlgorithmResult&& other) noexcept
    : state_(other.state_), consumed_(other.consumed_)
{
    other.state_ = nullptr;
    other.consumed_ = true;
}

AlgorithmResult& AlgorithmResult::operator=(AlgorithmResult&& other) noexcept
{
    if (this != &other) {
        if (state_ != nullptr) {
            state_->release();
        }
        state_ = other.state_;
        consumed_ = other.consumed_;
        other.state_ = nullptr;
        other.consumed_ = true;
    }
    return *this;
}

AlgorithmResult::value_type AlgorithmResult::get()
{
    if (state_ == nullptr || consumed_) {
        throw std::logic_error("Algorithm result has already been consumed");
    }
    consumed_ = true;
    if (xSemaphoreTake(state_->ready, portMAX_DELAY) != pdTRUE) {
        throw std::runtime_error("Unable to wait for algorithm result");
    }
    if (state_->failed) {
        throw std::runtime_error(state_->error);
    }
    return std::move(state_->value);
}

AlgorithmMethodRequest::AlgorithmMethodRequest(
    std::string data, const AlgorithmResult& result)
    : data_(std::move(data)), result_(result.state_)
{
    if (result_ == nullptr) {
        throw std::invalid_argument("Cannot attach an empty algorithm result");
    }
    result_->retain();
}

AlgorithmMethodRequest::~AlgorithmMethodRequest()
{
    result_->release();
}

void AlgorithmMethodRequest::setException(const std::string& error)
{
    result_->error = error;
    result_->failed = true;
    if (xSemaphoreGive(result_->ready) != pdTRUE) {
        throw std::runtime_error("Unable to publish algorithm error");
    }
}

void AlgorithmMethodRequest::setValue(AlgorithmResult::value_type value)
{
    result_->value = std::move(value);
    if (xSemaphoreGive(result_->ready) != pdTRUE) {
        throw std::runtime_error("Unable to publish algorithm result");
    }
}
