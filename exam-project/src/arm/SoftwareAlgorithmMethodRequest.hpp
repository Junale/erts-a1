#ifndef ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "AlgorithmMethodRequest.hpp"

#include <stdexcept>

class SoftwareAlgorithmMethodRequest : public AlgorithmMethodRequest {
public:
    using AlgorithmMethodRequest::AlgorithmMethodRequest;

    void execute() override
    {
        throw std::logic_error("SoftwareAlgorithmMethodRequest::execute is not implemented");
    }
};

#endif
