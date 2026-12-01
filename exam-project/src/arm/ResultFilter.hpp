#ifndef ERTS_EXAM_RESULT_FILTER_HPP
#define ERTS_EXAM_RESULT_FILTER_HPP

#include "AlgorithmMethodRequest.hpp"

#include <stdexcept>

class ResultFilter {
public:
    void handle(const AlgorithmResult&)
    {
        throw std::logic_error("ResultFilter::handle is not implemented");
    }

private:
    bool validate(const AlgorithmResult&)
    {
        throw std::logic_error("ResultFilter::validate is not implemented");
    }
};

#endif
