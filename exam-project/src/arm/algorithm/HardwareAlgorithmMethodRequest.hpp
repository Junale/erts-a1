#ifndef ERTS_EXAM_HARDWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_HARDWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "../active_object/AlgorithmMethodRequest.hpp"

class HardwareAlgorithmMethodRequest : public AlgorithmMethodRequest
{
public:
    HardwareAlgorithmMethodRequest(std::string data, int requestId);

private:
    AlgorithmBuffers *buffers() override;
    bool runAlgorithm(AlgorithmBuffers &buffers, int length,
                      XTime &elapsedCounts) override;
};

#endif
