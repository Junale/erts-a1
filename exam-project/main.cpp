#include "./src/arm/communication/CommunicationHandler.hpp"

#include <cppcodec/base64_rfc4648.hpp>

#include <string>

int main()
{
    const std::string message = "hello world hello";
    auto& communication = CommunicationHandler::instance();
    communication.sendRequest(cppcodec::base64_rfc4648::encode(message));
    communication.run();
}
