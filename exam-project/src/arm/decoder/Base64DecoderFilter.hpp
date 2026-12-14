#ifndef ERTS_EXAM_BASE64_DECODER_FILTER_HPP
#define ERTS_EXAM_BASE64_DECODER_FILTER_HPP

#include <string>

class Base64DecoderFilter
{
public:
    void handle(const std::string &data, int requestId);

private:
    bool base64Decode(const std::string &data, std::string &decoded,
                      int requestId);
    bool validate(const std::string &decodedData);

    static constexpr std::size_t maxTextLength_ = 256;
    static constexpr std::size_t maxWordLength_ = 16;
    static constexpr std::size_t maxEncodedLength_ = ((maxTextLength_ + 2) / 3) * 4;
};

#endif
