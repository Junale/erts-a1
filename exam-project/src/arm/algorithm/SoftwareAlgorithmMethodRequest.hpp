#ifndef ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_SOFTWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "../active_object/AlgorithmMethodRequest.hpp"

class SoftwareAlgorithmMethodRequest : public AlgorithmMethodRequest {
public:
    using AlgorithmMethodRequest::AlgorithmMethodRequest;

    void execute() override;
};

#endif
