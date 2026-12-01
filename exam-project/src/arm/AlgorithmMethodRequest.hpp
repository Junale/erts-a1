#ifndef ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP

#include <future>
#include <string>
#include <utility>
#include <vector>

using AlgorithmResult = std::vector<std::string>;

class AlgorithmMethodRequest {
public:
    AlgorithmMethodRequest(std::string data, std::promise<AlgorithmResult> promise)
        : data_(std::move(data)), promise_(std::move(promise))
    {
    }

    virtual ~AlgorithmMethodRequest() = default;

    AlgorithmMethodRequest(const AlgorithmMethodRequest&) = delete;
    AlgorithmMethodRequest& operator=(const AlgorithmMethodRequest&) = delete;

    virtual void execute() = 0;

protected:
    std::string data_;
    std::promise<AlgorithmResult> promise_;
};

#endif
