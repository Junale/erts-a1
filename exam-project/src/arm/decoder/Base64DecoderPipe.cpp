#include "./Base64DecoderPipe.hpp"

Base64DecoderPipe::Base64DecoderPipe()
    : filters_(1)
{
}

Base64DecoderPipe& Base64DecoderPipe::instance()
{
    static Base64DecoderPipe pipe;
    return pipe;
}

void Base64DecoderPipe::handle(const std::string& data)
{
    getFilter().handle(data);
}

Base64DecoderFilter& Base64DecoderPipe::getFilter()
{
    return filters_.front();
}
