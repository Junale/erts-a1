#ifndef ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP

#include <string>

class ResultPipe;

class AlgorithmMethodRequest
{
public:
    AlgorithmMethodRequest(std::string data, int requestId,
                           std::string executionType);

    virtual ~AlgorithmMethodRequest();

    AlgorithmMethodRequest(const AlgorithmMethodRequest &) = delete;
    AlgorithmMethodRequest &operator=(const AlgorithmMethodRequest &) = delete;

    virtual void execute() = 0;

protected:
    const std::string &data() const noexcept;
    int requestId() const noexcept;
    const std::string &executionType() const noexcept;
    double executionTime() const noexcept;
    void setExecutionTime(double executionTime);
    ResultPipe &getResultPipe() const;

private:
    std::string data_;
    int requestId_;
    std::string executionType_;
    double executionTime_;
};

#endif
