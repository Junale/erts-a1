#ifndef ERTS_EXAM_COMMUNICATION_HANDLER_HPP
#define ERTS_EXAM_COMMUNICATION_HANDLER_HPP

#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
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
    void handleRequest(const std::string& data);

    void run()
    {
        std::thread requests(&CommunicationHandler::handleRequests, this);
        std::thread responses(&CommunicationHandler::handleResponses, this);
        requests.join();
        responses.join();
    }

    void sendResponse(const std::string& data)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        responseQueue_.push(data);
        available_.notify_all();
    }

    void handleResponses()
    {
        for (;;) {
            // Replace console output with UART transmission when the hardware path is ready.
            std::cout << takeResponse() << std::endl;
        }
    }

    std::string takeResponse()
    {
        return dequeue(responseQueue_);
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
        // Replace queue input with a complete-message UART read when the hardware path is ready.
        handleRequest(dequeue(requestQueue_));
    }
}

inline void CommunicationHandler::handleRequest(const std::string& data)
{
    try {
        Base64DecoderPipe::instance().handle(data);
    } catch (const std::logic_error& error) {
        ErrorHandler::instance().report(error.what());
    }
}

#endif
