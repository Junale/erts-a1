#include "./Base64DecoderFilter.hpp"
#include "../algorithm/AlgorithmPipe.hpp"
#include "../communication/ErrorHandler.hpp"

#include <cppcodec/base64_rfc4648.hpp>
#include <cppcodec/parse_error.hpp>

#include <cstring>
#include <exception>

void Base64DecoderFilter::handle(const std::string &data)
{
    try
    {
        std::string decoded;
        if (!base64Decode(data, decoded))
        {
            return;
        }
        if (!validate(decoded))
        {
            ErrorHandler::instance().report("Invalid decoded message");
            return;
        }
        AlgorithmPipe::instance().handle(decoded);
    }
    catch (const std::exception &error)
    {
        ErrorHandler::instance().report(error.what());
    }
    catch (...)
    {
        ErrorHandler::instance().report("Unknown decoder processing failure");
    }
}

bool Base64DecoderFilter::base64Decode(const std::string &data, std::string &decoded)
{
    if (data.size() > maxEncodedLength_)
    {
        ErrorHandler::instance().report("Base64 message exceeds " + std::to_string(maxEncodedLength_) + " characters");
        return false;
    }
    using Base64 = cppcodec::base64_rfc4648;
    try
    {
        decoded = Base64::decode<std::string>(data);
    }
    catch (const cppcodec::parse_error &)
    {
        ErrorHandler::instance().report("Invalid Base64 message");
        return false;
    }
    // Re-encoding also rejects noncanonical padding bits.
    if (Base64::encode(decoded) != data)
    {
        ErrorHandler::instance().report("Invalid Base64 message");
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
