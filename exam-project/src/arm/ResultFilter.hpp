#ifndef ERTS_EXAM_RESULT_FILTER_HPP
#define ERTS_EXAM_RESULT_FILTER_HPP

#include <list>
#include <string>

class ResultFilter {
public:
    void handle(const std::list<std::string>& data);

private:
    bool validate(const std::list<std::string>& data);
};

#endif
