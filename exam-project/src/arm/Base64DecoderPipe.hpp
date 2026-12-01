#ifndef ERTS_EXAM_BASE64_DECODER_PIPE_HPP
#define ERTS_EXAM_BASE64_DECODER_PIPE_HPP

#include "Base64DecoderFilter.hpp"

#include <stdexcept>
#include <string>
#include <vector>

class Base64DecoderPipe {
public:
    static Base64DecoderPipe& instance()
    {
        static Base64DecoderPipe pipe;
        return pipe;
    }

    Base64DecoderPipe(const Base64DecoderPipe&) = delete;
    Base64DecoderPipe& operator=(const Base64DecoderPipe&) = delete;

    void handle(const std::string&)
    {
        throw std::logic_error("Base64DecoderPipe::handle is not implemented");
    }

private:
    Base64DecoderPipe() = default;
    Base64DecoderFilter& getFilter()
    {
        throw std::logic_error("Base64DecoderPipe::getFilter is not implemented");
    }

    std::vector<Base64DecoderFilter> filters_;
};

#endif
