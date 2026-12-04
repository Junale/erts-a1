#ifndef ERTS_EXAM_COMMUNICATION_HANDLER_HPP
#define ERTS_EXAM_COMMUNICATION_HANDLER_HPP

#include <FreeRTOS.h>
#include <queue.h>
#include <semphr.h>
#include <task.h>

#include <string>

class CommunicationHandler {
public:
    static CommunicationHandler& instance();

    CommunicationHandler(const CommunicationHandler&) = delete;
    CommunicationHandler& operator=(const CommunicationHandler&) = delete;

    // Temporary input in place of reading a complete message from UART.
    void sendRequest(const std::string& data);
    void run();
    void shutdown();
    void handleRequests();
    void handleRequest(const std::string& data);
    void sendResponse(const std::string& data);
    void handleResponses();
    std::string takeResponse();

private:
    CommunicationHandler();
    ~CommunicationHandler();

    static void requestTaskEntry(void* context);
    static void responseTaskEntry(void* context);
    std::string* dequeue(QueueHandle_t queue);

    QueueHandle_t requestQueue_;
    QueueHandle_t responseQueue_;
    SemaphoreHandle_t lifecycleMutex_;
    SemaphoreHandle_t requestTaskDone_;
    SemaphoreHandle_t responseTaskDone_;
    TaskHandle_t requestTask_;
    TaskHandle_t responseTask_;
    bool started_ = false;
    bool stopping_ = false;
    bool stopped_ = false;
    bool algorithmPipeUsed_ = false;
};

#endif
