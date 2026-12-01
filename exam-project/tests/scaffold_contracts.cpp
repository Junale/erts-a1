#include "AlgorithmPipe.hpp"
#include "Base64DecoderFilter.hpp"
#include "Base64DecoderPipe.hpp"
#include "HardwareAlgorithmMethodRequest.hpp"
#include "ResultFilter.hpp"
#include "SoftwareAlgorithmMethodRequest.hpp"

#include <iostream>
#include <list>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename Operation>
bool rejectsUnimplemented(const char* expected, Operation operation)
{
    try {
        operation();
    } catch (const std::logic_error& error) {
        if (std::string(error.what()) == expected) {
            return true;
        }
        std::cerr << "Unexpected failure: " << error.what() << '\n';
        return false;
    }

    std::cerr << "Expected failure: " << expected << '\n';
    return false;
}

bool testDecoderRouting()
{
    const std::vector<std::pair<std::string, std::string>> valid = {
        {"YQ==", "a"},
        {"YWI=", "ab"},
        {"YWJj", "abc"},
        {"aGVsbG8gd29ybGQ=", "hello world"},
        {"SGVsbG8sIFdPUkxEIQ==", "Hello, WORLD!"},
        {"YSAJCg0=", "a \t\n\r"},
        {"IGEg", " a "},
        {"YS1iX2MvMQ==", "a-b_c/1"},
        {"Pz8/YQ==", "???a"},
        {"fn5+", "~~~"},
        {"YWJjZGVmZ2hpamtsbW5vcA==", "abcdefghijklmnop"},
    };

    bool passed = true;
    const auto check = [&passed](bool condition, const char* message) {
        if (!condition) {
            std::cerr << message << '\n';
            passed = false;
        }
    };

    std::vector<std::string> forwarded;
    std::vector<std::string> errors;
    Base64DecoderFilter filter(
        [&forwarded](const std::string& data) { forwarded.push_back(data); },
        [&errors](const std::string& error) { errors.push_back(error); });

    for (const auto& fixture : valid) {
        forwarded.clear();
        errors.clear();
        filter.handle(fixture.first);
        check(forwarded == std::vector<std::string>{fixture.second} && errors.empty(),
              "Valid Base64 must forward the exact decoded text once");
    }

    std::string boundaryEncoded;
    std::string boundaryDecoded;
    for (int i = 0; i < 85; ++i) {
        boundaryEncoded += "YSAh";
        boundaryDecoded += "a !";
    }
    forwarded.clear();
    errors.clear();
    filter.handle(boundaryEncoded + "YQ==");
    check(forwarded == std::vector<std::string>{boundaryDecoded + "a"} && errors.empty(),
          "Exactly 256 decoded bytes must be accepted");

    const std::vector<std::string> invalid = {
        "", "YQ", "YQ=", "YQ==\n", "Y Q=", "-w==", "_w==", "====", "A===",
        "AA=A", "YQ==YQ==", "YR==", "YWJ=", "YQ$=", "YQ=A",
        "YQBi", "fw==", "gA==", "Cw==",
        "IAkKDQ==", "Pz8/",
        cppcodec::base64_rfc4648::encode(std::string(" \n\t\r,.!?;:()\"'")),
        "YWJjZGVmZ2hpamtsbW5vcHE=",
        boundaryEncoded + "YWE=",
        boundaryEncoded + "YWFh",
        boundaryEncoded + "YSAhYQ==",
    };
    for (const auto& encoded : invalid) {
        forwarded.clear();
        errors.clear();
        filter.handle(encoded);
        check(forwarded.empty() && errors.size() == 1 && !errors.front().empty(),
              "Invalid input must report one error and never be forwarded");
    }

    Base64DecoderFilter downstreamFailure(
        [](const std::string&) { throw std::invalid_argument("downstream failure"); },
        [&errors](const std::string& error) { errors.push_back(error); });
    errors.clear();
    passed &= rejectsUnimplemented("downstream failure", [&downstreamFailure] {
        downstreamFailure.handle("YQ==");
    });
    check(errors.empty(), "Downstream failures must not be reclassified as decoding errors");
    return passed;
}

bool testResultRouting()
{
    std::vector<std::string> sent;
    std::vector<std::string> errors;
    ResultFilter filter(
        [&sent](const std::string& word) { sent.push_back(word); },
        [&errors](const std::string& error) { errors.push_back(error); });

    filter.handle({"winner"});
    if (sent != std::vector<std::string>{"winner"} || !errors.empty()) {
        std::cerr << "A sole nonempty winner must be forwarded exactly once\n";
        return false;
    }

    const std::vector<std::list<std::string>> invalid = {{}, {""}, {"a", "b"}, {"a", "a"}};
    for (const auto& result : invalid) {
        sent.clear();
        errors.clear();
        filter.handle(result);
        if (!sent.empty() || errors.size() != 1 || errors.front().empty()) {
            std::cerr << "Invalid results must report once and never reach UART\n";
            return false;
        }
    }
    return true;
}

int main()
{
    bool passed = true;
    passed &= testDecoderRouting();
    passed &= testResultRouting();
    passed &= rejectsUnimplemented("AlgorithmPipe::executeSoftware is not implemented", [] {
        Base64DecoderPipe::instance().handle("aGVsbG8=");
    });
    passed &= rejectsUnimplemented("AlgorithmPipe::executeSoftware is not implemented", [] {
        AlgorithmPipe::instance().handle("hello");
    });
    passed &= rejectsUnimplemented("UART::send is not implemented", [] {
        Base64DecoderPipe::instance().handle("====");
    });
    passed &= rejectsUnimplemented("UART::send is not implemented", [] {
        ResultFilter().handle({"winner"});
    });
    passed &= rejectsUnimplemented("UART::send is not implemented", [] {
        ResultFilter().handle({"a", "b"});
    });
    passed &= rejectsUnimplemented("AlgorithmPipe::executeSoftware is not implemented", [] {
        AlgorithmPipe::instance().executeSoftware("hello");
    });
    passed &= rejectsUnimplemented("AlgorithmPipe::executeHardware is not implemented", [] {
        AlgorithmPipe::instance().executeHardware("hello");
    });
    passed &= rejectsUnimplemented("Scheduler::dispatch is not implemented", [] {
        AlgorithmPipe::instance().scheduler().dispatch();
    });
    passed &= rejectsUnimplemented("SoftwareAlgorithmMethodRequest::execute is not implemented", [] {
        std::promise<std::list<std::string>> promise;
        SoftwareAlgorithmMethodRequest request("hello", std::move(promise));
        request.execute();
    });
    passed &= rejectsUnimplemented("HardwareAlgorithmMethodRequest::execute is not implemented", [] {
        std::promise<std::list<std::string>> promise;
        HardwareAlgorithmMethodRequest request("hello", std::move(promise));
        request.execute();
    });

    return passed ? 0 : 1;
}
