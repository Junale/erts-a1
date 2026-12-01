#include "Base64DecoderFilter.hpp"
#include "algorithm/AlgorithmPipe.hpp"

#include <cppcodec/base64_rfc4648.hpp>
#include <cppcodec/parse_error.hpp>

#include <stdexcept>
#include <string_view>

void Base64DecoderFilter::handle(const std::string& data)
{
    const std::string decoded = base64Decode(data);
    if (!validate(decoded)) {
        throw std::invalid_argument("Invalid decoded message");
    }
    AlgorithmPipe::instance().handle(decoded);
}

std::string Base64DecoderFilter::base64Decode(const std::string& data)
{
    if (data.size() > maxEncodedLength_) {
        throw std::invalid_argument("Base64 message exceeds 344 characters");
    }
    using Base64 = cppcodec::base64_rfc4648;
    std::string decoded;
    try {
        decoded = Base64::decode<std::string>(data);
    } catch (const cppcodec::parse_error&) {
        throw std::invalid_argument("Invalid Base64 message");
    }
    // Re-encoding also rejects noncanonical padding bits.
    if (Base64::encode(decoded) != data) {
        throw std::invalid_argument("Invalid Base64 message");
    }
    return decoded;
}

bool Base64DecoderFilter::validate(const std::string& decodedData)
{
    if (decodedData.empty() || decodedData.size() > maxTextLength_) {
        return false;
    }

    constexpr std::string_view separators = " \n\t\r,.!?;:()\"'";
    std::size_t wordLength = 0;
    bool hasWord = false;
    for (unsigned char c : decodedData) {
        if ((c < ' ' || c > '~') && c != '\n' && c != '\t' && c != '\r') {
            return false;
        }
        if (separators.find(static_cast<char>(c)) != std::string_view::npos) {
            wordLength = 0;
        } else {
            hasWord = true;
            ++wordLength;
            if (wordLength > maxWordLength_) {
                return false;
            }
        }
    }
    return hasWord;
}
