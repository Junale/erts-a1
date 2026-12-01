#include "CommunicationHandler.hpp"

#include <cppcodec/base64_rfc4648.hpp>

#include <string>
#include <thread>

int main()
{
    const std::string message = "hello world hello";
    auto& communication = CommunicationHandler::instance();
    communication.sendRequest(cppcodec::base64_rfc4648::encode(message));
    std::thread requests(&CommunicationHandler::handleRequests, &communication);
    std::thread responses(&CommunicationHandler::handleResponses, &communication);
    requests.join();
    responses.join();
}
