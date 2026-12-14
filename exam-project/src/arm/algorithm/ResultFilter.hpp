#ifndef ERTS_EXAM_RESULT_FILTER_HPP
#define ERTS_EXAM_RESULT_FILTER_HPP

#include <list>
#include <string>

class ResultFilter {
public:
    void handle(const std::list<std::string>& hardwareData,
                double hardwareExecutionTime,
                const std::list<std::string>& softwareData,
                double softwareExecutionTime);

private:
    bool validate(const std::list<std::string>& data);
};

#endif
