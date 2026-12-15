#include "./SoftwareAlgorithmMethodRequest.hpp"

#include <utility>

SoftwareAlgorithmMethodRequest::SoftwareAlgorithmMethodRequest(
    std::string data, int requestId)
    : AlgorithmMethodRequest(std::move(data), requestId, "software")
{
}

AlgorithmBuffers *SoftwareAlgorithmMethodRequest::buffers()
{
    static AlgorithmBuffers buffer;
    return &buffer;
}

bool SoftwareAlgorithmMethodRequest::runAlgorithm(
    AlgorithmBuffers &buffer, int length, XTime &elapsedCounts)
{
    XTime start;
    XTime_GetTime(&start);
    word_frequency_simple(buffer.text, length, buffer.bestWords,
                          &buffer.winnerCount, &buffer.bestCount);
    XTime end;
    XTime_GetTime(&end);
    elapsedCounts = end - start;
    return true;
}
