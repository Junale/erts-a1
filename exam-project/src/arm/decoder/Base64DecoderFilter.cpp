#include "./Base64DecoderFilter.hpp"
#include "../algorithm/AlgorithmPipe.hpp"
#include "../communication/ErrorHandler.hpp"

#include <cppcodec/base64_rfc4648.hpp>

#include <cstring>
#include <string>

void Base64DecoderFilter::handle(const std::string &data, int requestId)
{
    std::string decoded;
    if (!base64Decode(data, decoded, requestId))
    {
        return;
    }
    if (!validate(decoded))
    {
        ErrorHandler::instance().report(
            "Request id \"" + std::to_string(requestId) +
            "\": Invalid decoded message");
        return;
    }
    AlgorithmPipe::instance().handle(decoded, requestId);
}

bool Base64DecoderFilter::base64Decode(const std::string &data,
                                       std::string &decoded,
                                       int requestId)
{
    if (data.size() > maxEncodedLength_)
    {
        ErrorHandler::instance().report(
            "Request id \"" + std::to_string(requestId) +
            "\": Base64 message exceeds " +
            std::to_string(maxEncodedLength_) + " characters");
        return false;
    }
    using Base64 = cppcodec::base64_rfc4648;
    try
    {
        decoded = Base64::decode<std::string>(data);
    }
    catch (const std::exception &)
    {
        ErrorHandler::instance().report(
            "Request id \"" + std::to_string(requestId) +
            "\": Invalid Base64 message");
        return false;
    }
    // Re-encoding also rejects noncanonical padding bits.
    if (Base64::encode(decoded) != data)
    {
        ErrorHandler::instance().report(
            "Request id \"" + std::to_string(requestId) +
            "\": Invalid Base64 message");
        return false;
    }
    return true;
}

bool Base64DecoderFilter::validate(const std::string &decodedData)
{
    if (decodedData.empty() || decodedData.size() > maxTextLength_)
    {
        return false;
    }

    const char *separators = " \n\t\r,.!?;:()\"'";
    std::size_t wordLength = 0;
    bool hasWord = false;
    for (unsigned char c : decodedData)
    {
        if ((c < ' ' || c > '~') && c != '\n' && c != '\t' && c != '\r')
        {
            return false;
        }
        if (std::strchr(separators, static_cast<char>(c)) != nullptr)
        {
            wordLength = 0;
        }
        else
        {
            hasWord = true;
            ++wordLength;
            if (wordLength > maxWordLength_)
            {
                return false;
            }
        }
    }
    return hasWord;
}
