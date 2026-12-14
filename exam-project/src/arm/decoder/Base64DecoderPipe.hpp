#ifndef ERTS_EXAM_BASE64_DECODER_PIPE_HPP
#define ERTS_EXAM_BASE64_DECODER_PIPE_HPP

#include "./Base64DecoderFilter.hpp"

#include <atomic>
#include <cstddef>
#include <string>
#include <vector>

class Base64DecoderPipe
{
public:
    static Base64DecoderPipe &instance();

    Base64DecoderPipe(const Base64DecoderPipe &) = delete;
    Base64DecoderPipe &operator=(const Base64DecoderPipe &) = delete;

    void handle(const std::string &data, int requestId);

private:
    Base64DecoderPipe();
    Base64DecoderFilter &getFilter(std::size_t index);
    static void taskEntry(void *context);

    std::vector<Base64DecoderFilter> filters_;
    std::atomic<std::size_t> nextFilterIndex_{0};
};

#endif
