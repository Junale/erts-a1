#ifndef ERTS_EXAM_BASE64_DECODER_PIPE_HPP
#define ERTS_EXAM_BASE64_DECODER_PIPE_HPP

#include <string>
#include <vector>

class Base64DecoderFilter;

class Base64DecoderPipe {
public:
    static Base64DecoderPipe& instance();

    Base64DecoderPipe(const Base64DecoderPipe&) = delete;
    Base64DecoderPipe& operator=(const Base64DecoderPipe&) = delete;

    void handle(const std::string& data);

private:
    Base64DecoderPipe();
    Base64DecoderFilter& getFilter();

    std::vector<Base64DecoderFilter> filters_;
};

#include "Base64DecoderFilter.hpp"

inline Base64DecoderPipe::Base64DecoderPipe()
    : filters_(1)
{
}

inline Base64DecoderPipe& Base64DecoderPipe::instance()
{
    static Base64DecoderPipe pipe;
    return pipe;
}

inline void Base64DecoderPipe::handle(const std::string& data)
{
    getFilter().handle(data);
}

inline Base64DecoderFilter& Base64DecoderPipe::getFilter()
{
    return filters_.front();
}

#endif
