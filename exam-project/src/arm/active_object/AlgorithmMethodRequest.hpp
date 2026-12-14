#ifndef ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP
#define ERTS_EXAM_ALGORITHM_METHOD_REQUEST_HPP

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>

#include <list>
#include <string>

class AlgorithmMethodRequest;

class AlgorithmResult
{
public:
    typedef std::list<std::string> value_type;

    AlgorithmResult();
    ~AlgorithmResult();
    AlgorithmResult(const AlgorithmResult &) = delete;
    AlgorithmResult &operator=(const AlgorithmResult &) = delete;
    AlgorithmResult(AlgorithmResult &&other) noexcept;
    AlgorithmResult &operator=(AlgorithmResult &&other) noexcept;

    value_type get();
    double getExecutionTime() const;

private:
    struct State
    {
        State();
        ~State();
        void retain();
        void release();

        SemaphoreHandle_t ready;
        value_type value;
        std::string error;
        double executionTime;
        bool failed;
        UBaseType_t references;
    };

    State *state_;
    bool consumed_ = false;

    friend class AlgorithmMethodRequest;
};

class AlgorithmMethodRequest
{
public:
    AlgorithmMethodRequest(std::string data, const AlgorithmResult &result);

    virtual ~AlgorithmMethodRequest();

    AlgorithmMethodRequest(const AlgorithmMethodRequest &) = delete;
    AlgorithmMethodRequest &operator=(const AlgorithmMethodRequest &) = delete;

    virtual void execute() = 0;

    void setException(const std::string &error);

protected:
    void setValue(AlgorithmResult::value_type value);

    void setExecutionTime(double executionTime);

    std::string data_;

    double executionTime_;

private:
    AlgorithmResult::State *result_;
};

#endif
