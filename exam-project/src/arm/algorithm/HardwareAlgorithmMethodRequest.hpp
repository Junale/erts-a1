#ifndef ERTS_EXAM_HARDWARE_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_HARDWARE_ALGORITHM_METHOD_REQUEST_HPP

#include "../active_object/AlgorithmMethodRequest.hpp"

class HardwareAlgorithmMethodRequest : public AlgorithmMethodRequest {
public:
    using AlgorithmMethodRequest::AlgorithmMethodRequest;

    void execute() override;
};

#endif
