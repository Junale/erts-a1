#ifndef ERTS_EXAM_BASE64_DECODER_PIPE_HPP
#define ERTS_EXAM_BASE64_DECODER_PIPE_HPP

#include "./Base64DecoderFilter.hpp"

#include <string>
#include <vector>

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

#endif
