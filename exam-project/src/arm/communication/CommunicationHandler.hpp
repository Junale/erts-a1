#ifndef ERTS_EXAM_COMMUNICATION_HANDLER_HPP
#define ERTS_EXAM_COMMUNICATION_HANDLER_HPP

#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>

class CommunicationHandler {
public:
    static CommunicationHandler& instance();

    CommunicationHandler(const CommunicationHandler&) = delete;
    CommunicationHandler& operator=(const CommunicationHandler&) = delete;

    // Temporary input in place of reading a complete message from UART.
    void sendRequest(const std::string& data);
    void run();
    void handleRequests();
    void handleRequest(const std::string& data);
    void sendResponse(const std::string& data);
    void handleResponses();
    std::string takeResponse();

private:
    CommunicationHandler() = default;

    std::string dequeue(std::queue<std::string>& queue);

    std::queue<std::string> requestQueue_;
    std::queue<std::string> responseQueue_;
    std::mutex mutex_;
    std::condition_variable available_;
};

#endif
