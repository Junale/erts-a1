#include "AlgorithmPipe.hpp"
#include "Base64DecoderFilter.hpp"

#include <cppcodec/base64_rfc4648.hpp>

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct TestCase {
    std::string name;
    std::string encoded;
    std::string expectedDecoded;
    std::string expectedError;
};

int main()
{
    using Base64 = cppcodec::base64_rfc4648;
    const std::string malformed = "Invalid Base64 message";
    const std::string invalidText = "Invalid decoded message";
    const std::string oversized = "Base64 message exceeds 344 characters";
    const std::string algorithmStub = "AlgorithmPipe::executeSoftware is not implemented";

    const std::string boundaryText = [] {
        std::string text;
        for (int i = 0; i < 128; ++i) {
            text += "a ";
        }
        return text;
    }();
    const std::string separatedWords =
        std::string(16, 'a') + "\t" + std::string(16, 'b') + "," + std::string(16, 'c');

    const std::vector<TestCase> cases = {
        {"valid standard Base64 alphabet and punctuation", "Pz8/IH5+Pg==", "??? ~~>", ""},
        {"16-character word limit and separators", Base64::encode(separatedWords),
         separatedWords, ""},
        {"17-character word is rejected", Base64::encode(std::string(17, 'a')), "", invalidText},
        {"empty decoded message is rejected", "", "", invalidText},
        {"separators without a word are rejected",
         Base64::encode(std::string(" \t\r\n,.!?;:()\"'")), "", invalidText},
        {"invalid Base64 character is rejected", "YQ$=", "", malformed},
        {"noncanonical Base64 padding is rejected", "YR==", "", malformed},
        {"345 encoded characters are rejected", std::string(345, 'A'), "", oversized},
        {"256 decoded characters are accepted", Base64::encode(boundaryText), boundaryText, ""},
        {"257 decoded characters are rejected", Base64::encode(boundaryText + "a"), "", invalidText},
        {"prohibited control byte is rejected",
         Base64::encode(std::string("a") + static_cast<char>(1) + "b"), "", invalidText},
        {"non-ASCII decoded byte is rejected",
         Base64::encode(std::string("a") + static_cast<char>(0xff) + "b"), "", invalidText},
    };

    bool allPassed = true;
    for (const TestCase& test : cases) {
        std::vector<std::string> errors;
        int algorithmCalls = 0;
        std::string forwarded;
        std::string executionError;
        Base64DecoderFilter filter(
            [&](const std::string& decoded) {
                ++algorithmCalls;
                forwarded = decoded;
                AlgorithmPipe::instance().handle(decoded);
            },
            [&](const std::string& error) { errors.push_back(error); });
        try {
            filter.handle(test.encoded);
        } catch (const std::logic_error& error) {
            executionError = error.what();
        }

        const bool passed = test.expectedError.empty()
            ? algorithmCalls == 1 && forwarded == test.expectedDecoded && errors.empty() &&
                  executionError == algorithmStub
            : algorithmCalls == 0 && forwarded.empty() &&
                  errors == std::vector<std::string>{test.expectedError} && executionError.empty();
        if (passed) {
            std::cout << "[PASS] " << test.name << '\n';
        } else {
            allPassed = false;
            std::cerr << "[FAIL] " << test.name << ": "
                      << (!errors.empty() ? errors.front()
                                          : !executionError.empty() ? executionError
                                                                    : "unexpected pipeline result")
                      << '\n';
        }
    }

    return allPassed ? 0 : 1;
}
