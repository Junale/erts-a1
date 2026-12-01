#ifndef ERTS_EXAM_BASE64_DECODER_FILTER_HPP
#define ERTS_EXAM_BASE64_DECODER_FILTER_HPP

#include <cppcodec/base64_rfc4648.hpp>
#include <cppcodec/parse_error.hpp>

#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

class Base64DecoderFilter {
public:
    using Handler = std::function<void(const std::string&)>;

    Base64DecoderFilter();

    explicit Base64DecoderFilter(Handler next, Handler reportError)
        : next_(std::move(next)), reportError_(std::move(reportError))
    {
    }

    void handle(const std::string& data)
    {
        std::string decoded;
        try {
            decoded = base64Decode(data);
        } catch (const std::invalid_argument& error) {
            reportError_(error.what());
            return;
        }

        if (!validate(decoded)) {
            reportError_("Invalid decoded message");
            return;
        }

        next_(decoded);
    }

private:
    std::string base64Decode(const std::string& data)
    {
        if (data.size() > ((maxTextLength_ + 2) / 3) * 4) {
            throw std::invalid_argument("Base64 message exceeds 344 characters");
        }
        using Base64 = cppcodec::base64_rfc4648;
        try {
            std::string decoded = Base64::decode<std::string>(data);
            // Re-encoding also rejects noncanonical padding bits.
            if (Base64::encode(decoded) != data) {
                throw std::invalid_argument("Invalid Base64 message");
            }
            return decoded;
        } catch (const cppcodec::parse_error&) {
            throw std::invalid_argument("Invalid Base64 message");
        }
    }

    bool validate(const std::string& decodedData)
    {
        if (decodedData.empty() || decodedData.size() > maxTextLength_) {
            return false;
        }

        constexpr std::string_view separators = " \n\t\r,.!?;:()\"'";
        std::size_t wordLength = 0;
        for (unsigned char c : decodedData) {
            if ((c < ' ' || c > '~') && c != '\n' && c != '\t' && c != '\r') {
                return false;
            }

            if (separators.find(static_cast<char>(c)) != std::string_view::npos) {
                wordLength = 0;
            } else if (++wordLength > maxWordLength_) {
                return false;
            }
        }
        return decodedData.find_first_not_of(separators) != std::string::npos;
    }

    static constexpr std::size_t maxTextLength_ = 256;
    static constexpr std::size_t maxWordLength_ = 16;
    Handler next_;
    Handler reportError_;
};

#include "AlgorithmPipe.hpp"
#include "ErrorHandler.hpp"

inline Base64DecoderFilter::Base64DecoderFilter()
    : Base64DecoderFilter(
          [](const std::string& data) { AlgorithmPipe::instance().handle(data); },
          [](const std::string& error) { ErrorHandler::instance().report(error); })
{
}

#endif
