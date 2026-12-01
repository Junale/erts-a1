#ifndef ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP

#include <exception>
#include <future>
#include <list>
#include <string>
#include <utility>

class AlgorithmMethodRequest {
public:
    AlgorithmMethodRequest(std::string data, std::promise<std::list<std::string>> promise)
        : data_(std::move(data)), promise_(std::move(promise))
    {
    }

    virtual ~AlgorithmMethodRequest() = default;

    AlgorithmMethodRequest(const AlgorithmMethodRequest&) = delete;
    AlgorithmMethodRequest& operator=(const AlgorithmMethodRequest&) = delete;

    virtual void execute() = 0;

    void setException(std::exception_ptr error)
    {
        promise_.set_exception(error);
    }

protected:
    std::string data_;
    std::promise<std::list<std::string>> promise_;
};

#endif
