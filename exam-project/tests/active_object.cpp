#include "algorithm/AlgorithmPipe.hpp"
#include "active_object/Scheduler.hpp"
#include "hls_simple.hpp"

#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

class TestRequest : public AlgorithmMethodRequest {
public:
    TestRequest(int id, std::vector<int>& order, std::promise<std::list<std::string>> promise)
        : AlgorithmMethodRequest("", std::move(promise)), id_(id), order_(order)
    {
    }

    void execute() override
    {
        if (id_ < 0) {
            throw std::runtime_error("request failed");
        }
        order_.push_back(id_);
        promise_.set_value({std::to_string(id_)});
    }

private:
    int id_;
    std::vector<int>& order_;
};

int main()
{
    bool allPassed = true;
    const auto check = [&](bool passed, const std::string& name) {
        std::cout << (passed ? "[PASS] " : "[FAIL] ") << name
                  << (passed ? "" : ": unexpected result") << '\n';
        allPassed &= passed;
    };

    try {
        ActivationQueue queue;
        std::vector<int> order;
        std::vector<std::future<std::list<std::string>>> futures;
        for (int id : {1, -1, 2}) {
            std::promise<std::list<std::string>> promise;
            futures.push_back(promise.get_future());
            std::unique_ptr<TestRequest> request(
                new TestRequest(id, order, std::move(promise)));
            queue.enqueue(std::move(request));
        }
        {
            Scheduler scheduler(queue);
        }
        check(order == std::vector<int>{1, 2} && queue.isEmpty() &&
                  futures[0].get() == std::list<std::string>{"1"} &&
                  futures[2].get() == std::list<std::string>{"2"},
              "shutdown drains requests in FIFO order and joins the worker");
        bool propagated = false;
        try {
            futures[1].get();
        } catch (const std::runtime_error& error) {
            propagated = std::string(error.what()) == "request failed";
        }
        check(propagated, "request failure reaches its future without stopping the worker");

        bool rejected = false;
        try {
            std::unique_ptr<TestRequest> request(
                new TestRequest(3, order, std::promise<std::list<std::string>>{}));
            queue.enqueue(std::move(request));
        } catch (const std::logic_error& error) {
            rejected = std::string(error.what()) == "Activation queue is closed";
        }
        check(rejected, "closed queue rejects new requests");
        {
            ActivationQueue emptyQueue;
            Scheduler scheduler(emptyQueue);
        }
        check(true, "idle scheduler shuts down");

        struct TestCase {
            std::string text;
            std::list<std::string> winners;
            int count;
        };
        std::string boundaryText;
        for (int i = 0; i < 128; ++i) {
            boundaryText += "a ";
        }
        const std::vector<TestCase> cases = {
            {"Hello,\tWORLD! hello", {"hello"}, 2},
            {"beta alpha BETA alpha gamma", {"alpha", "beta"}, 2},
            {"z b a", {"a", "b", "z"}, 1},
            {" \r\n,.!", {}, 0},
            {std::string(16, 'a'), {std::string(16, 'a')}, 1},
            {boundaryText, {"a"}, 128},
        };
        std::vector<std::future<std::list<std::string>>> results;
        for (const auto& test : cases) {
            results.push_back(AlgorithmPipe::instance().executeSoftware(test.text));
        }
        for (std::size_t i = 0; i < cases.size(); ++i) {
            char text[simpleMaxText] = {};
            std::copy(cases[i].text.begin(), cases[i].text.end(), text);
            char words[simpleMaxWords][simpleWordSize] = {};
            int winnerCount = 0;
            int bestCount = 0;
            word_frequency_simple(text, static_cast<int>(cases[i].text.size()),
                                  words, &winnerCount, &bestCount);
            if (winnerCount < 0 || winnerCount > simpleMaxWords) {
                throw std::runtime_error("HLS returned an invalid winner count");
            }
            std::list<std::string> hardware;
            for (int j = 0; j < winnerCount; ++j) {
                hardware.emplace_back(words[j]);
            }
            hardware.sort();
            check(results[i].get() == cases[i].winners && hardware == cases[i].winners &&
                      bestCount == cases[i].count,
                  "queued software and HLS results, case " + std::to_string(i + 1));
        }
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] active object: " << error.what() << '\n';
        return 1;
    }
    return allPassed ? 0 : 1;
}
