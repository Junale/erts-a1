#ifndef ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP

#include "../../hls/hls_simple.hpp"
#include "xtime_l.h"

#include <string>

struct AlgorithmBuffers
{
    alignas(64) char text[simpleMaxText];
    alignas(64) char bestWords[simpleMaxWords][simpleWordSize];
    alignas(64) int winnerCount;
    alignas(64) int bestCount;
};

class AlgorithmMethodRequest
{
public:
    AlgorithmMethodRequest(std::string data, int requestId,
                           std::string executionType);

    virtual ~AlgorithmMethodRequest();

    AlgorithmMethodRequest(const AlgorithmMethodRequest &) = delete;
    AlgorithmMethodRequest &operator=(const AlgorithmMethodRequest &) = delete;

    // Called serially by Scheduler after decoder validation.
    void execute();

protected:
    int requestId() const noexcept;
    virtual AlgorithmBuffers *buffers() = 0;
    virtual bool runAlgorithm(AlgorithmBuffers &buffers, int length,
                              XTime &elapsedCounts) = 0;

private:
    std::string data_;
    int requestId_;
    std::string executionType_;
};

#endif
