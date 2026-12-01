#include "CommunicationHandler.hpp"
#include "decoder/Base64DecoderPipe.hpp"
#include "ErrorHandler.hpp"

#include <exception>
#include <iostream>
#include <thread>
#include <utility>

CommunicationHandler& CommunicationHandler::instance()
{
    static CommunicationHandler handler;
    return handler;
}

void CommunicationHandler::run()
{
    std::thread requests(&CommunicationHandler::handleRequests, this);
    std::thread responses(&CommunicationHandler::handleResponses, this);
    requests.join();
    responses.join();
}

void CommunicationHandler::sendRequest(const std::string& data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    requestQueue_.push(data);
    available_.notify_all();
}

void CommunicationHandler::handleRequests()
{
    for (;;) {
        // Replace queue input with a complete-message UART read when the hardware path is ready.
        handleRequest(dequeue(requestQueue_));
    }
}

void CommunicationHandler::handleRequest(const std::string& data)
{
    try {
        Base64DecoderPipe::instance().handle(data);
    } catch (const std::exception& error) {
        ErrorHandler::instance().report(error.what());
    }
}

void CommunicationHandler::sendResponse(const std::string& data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    responseQueue_.push(data);
    available_.notify_all();
}

void CommunicationHandler::handleResponses()
{
    for (;;) {
        // Replace console output with UART transmission when the hardware path is ready.
        std::cout << takeResponse() << std::endl;
    }
}

std::string CommunicationHandler::takeResponse()
{
    return dequeue(responseQueue_);
}

std::string CommunicationHandler::dequeue(std::queue<std::string>& queue)
{
    std::unique_lock<std::mutex> lock(mutex_);
    available_.wait(lock, [&queue] { return !queue.empty(); });
    std::string data = std::move(queue.front());
    queue.pop();
    return data;
}
