#ifndef ERTS_EXAM_HARDWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_HARDWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "AlgorithmMethodRequest.hpp"

#include <stdexcept>

class HardwareAlgorithmMethodRequest : public AlgorithmMethodRequest {
public:
    using AlgorithmMethodRequest::AlgorithmMethodRequest;

    void execute() override
    {
        throw std::logic_error("HardwareAlgorithmMethodRequest::execute is not implemented");
    }
};

#endif
