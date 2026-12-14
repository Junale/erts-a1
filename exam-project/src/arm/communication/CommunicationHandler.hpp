#ifndef ERTS_EXAM_COMMUNICATION_HANDLER_HPP
#define ERTS_EXAM_COMMUNICATION_HANDLER_HPP

#include <string>

class CommunicationHandler
{
public:
    static CommunicationHandler &instance();

    CommunicationHandler(const CommunicationHandler &) = delete;
    CommunicationHandler &operator=(const CommunicationHandler &) = delete;

    // Receive a request from the transport and pass it into the pipeline.
    void receiveRequest(const std::string &data);
    // Send a response produced by the pipeline through the transport.
    void sendResponse(const std::string &data);

private:
    CommunicationHandler();
    ~CommunicationHandler();
};

#endif
