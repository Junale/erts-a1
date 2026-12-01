#include "AlgorithmPipe.hpp"
#include "Base64DecoderPipe.hpp"
#include "HardwareAlgorithmMethodRequest.hpp"
#include "SoftwareAlgorithmMethodRequest.hpp"

#include <iostream>
#include <stdexcept>
#include <utility>

template <typename Operation>
bool rejectsUnimplemented(const char* name, Operation operation)
{
    try {
        operation();
    } catch (const std::logic_error&) {
        return true;
    }

    std::cerr << name << " must not silently succeed before implementation\n";
    return false;
}

int main()
{
    bool passed = true;
    passed &= rejectsUnimplemented("Decoder pipeline", [] {
        Base64DecoderPipe::instance().handle("aGVsbG8=");
    });
    passed &= rejectsUnimplemented("Algorithm pipeline", [] {
        AlgorithmPipe::instance().handle("hello");
    });
    passed &= rejectsUnimplemented("Software submission", [] {
        AlgorithmPipe::instance().executeSoftware("hello");
    });
    passed &= rejectsUnimplemented("Hardware submission", [] {
        AlgorithmPipe::instance().executeHardware("hello");
    });
    passed &= rejectsUnimplemented("Scheduler dispatch", [] {
        AlgorithmPipe::instance().scheduler().dispatch();
    });
    passed &= rejectsUnimplemented("Software execution", [] {
        std::promise<AlgorithmResult> promise;
        SoftwareAlgorithmMethodRequest request("hello", std::move(promise));
        request.execute();
    });
    passed &= rejectsUnimplemented("Hardware execution", [] {
        std::promise<AlgorithmResult> promise;
        HardwareAlgorithmMethodRequest request("hello", std::move(promise));
        request.execute();
    });

    return passed ? 0 : 1;
}
