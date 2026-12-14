#include "./CommunicationHandler.hpp"
#include "../decoder/Base64DecoderPipe.hpp"
#include "./ErrorHandler.hpp"

#include <exception>
#include <iostream>

CommunicationHandler::CommunicationHandler() = default;

CommunicationHandler::~CommunicationHandler() = default;

CommunicationHandler &CommunicationHandler::instance()
{
    static CommunicationHandler handler;
    return handler;
}

void CommunicationHandler::receiveRequest(const std::string &data)
{
    try
    {
        Base64DecoderPipe::instance().handle(data);
    }
    catch (const std::exception &error)
    {
        ErrorHandler::instance().report(error.what());
    }
}

void CommunicationHandler::sendResponse(const std::string &data)
{
    // Replace console output with UART transmission when the hardware path is ready.
    std::cout << data << std::endl;
}
