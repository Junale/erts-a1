#include "CommunicationHandler.hpp"
#include "ResultFilter.hpp"

#include <cppcodec/base64_rfc4648.hpp>

#include <string>
#include <thread>

int main()
{
    auto& communication = CommunicationHandler::instance();
    ResultFilter().handle({"winner"});
    ResultFilter().handle({"one", "two"});
    communication.sendRequest("====");
    communication.sendRequest(cppcodec::base64_rfc4648::encode(std::string("hello")));
    std::thread requests(&CommunicationHandler::handleRequests, &communication);
    std::thread responses(&CommunicationHandler::handleResponses, &communication);
    requests.join();
    responses.join();
}
