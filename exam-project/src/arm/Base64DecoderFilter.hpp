#ifndef ERTS_EXAM_BASE64_DECODER_FILTER_HPP
#define ERTS_EXAM_BASE64_DECODER_FILTER_HPP

#include <stdexcept>
#include <string>

class Base64DecoderFilter {
public:
    void handle(const std::string&)
    {
        throw std::logic_error("Base64DecoderFilter::handle is not implemented");
    }

private:
    std::string base64Decode(const std::string&)
    {
        throw std::logic_error("Base64DecoderFilter::base64Decode is not implemented");
    }

    bool validate(const std::string&)
    {
        throw std::logic_error("Base64DecoderFilter::validate is not implemented");
    }
};

#endif
