#ifndef ERTS_EXAM_COMMUNICATION_HANDLER_HPP
#define ERTS_EXAM_COMMUNICATION_HANDLER_HPP

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>

class CommunicationHandler {
public:
    static CommunicationHandler& instance()
    {
        static CommunicationHandler handler;
        return handler;
    }

    CommunicationHandler(const CommunicationHandler&) = delete;
    CommunicationHandler& operator=(const CommunicationHandler&) = delete;

    // Temporary input in place of reading a complete message from UART.
    void sendRequest(const std::string& data)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        requestQueue_.push(data);
        available_.notify_all();
    }

    void handleRequests();

    void sendResponse(const std::string& data)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        responseQueue_.push(data);
        available_.notify_all();
    }

    void handleResponses()
    {
        for (;;) {
            std::cout << dequeue(responseQueue_) << std::endl;
        }
    }

private:
    CommunicationHandler() = default;

    std::string dequeue(std::queue<std::string>& queue)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        available_.wait(lock, [&queue] { return !queue.empty(); });
        std::string data = std::move(queue.front());
        queue.pop();
        return data;
    }

    std::queue<std::string> requestQueue_;
    std::queue<std::string> responseQueue_;
    std::mutex mutex_;
    std::condition_variable available_;
};

#include "Base64DecoderPipe.hpp"
#include "ErrorHandler.hpp"

inline void CommunicationHandler::handleRequests()
{
    for (;;) {
        const std::string data = dequeue(requestQueue_);
        try {
            Base64DecoderPipe::instance().handle(data);
        } catch (const std::logic_error& error) {
            ErrorHandler::instance().report(error.what());
        }
    }
}

#endif
