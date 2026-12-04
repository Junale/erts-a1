#include "../src/arm/communication/CommunicationHandler.hpp"

#include <cppcodec/base64_rfc4648.hpp>

#include <iostream>
#include <string>
#include <vector>

struct TestCase {
    std::string name;
    std::string encoded;
    std::string expectedResponse;
};

int main()
{
    using Base64 = cppcodec::base64_rfc4648;
    const std::string malformed = "ERROR: Invalid Base64 message";
    const std::string invalidText = "ERROR: Invalid decoded message";
    const std::string oversized = "ERROR: Base64 message exceeds 344 characters";
    const std::string tied = "ERROR: Expected exactly one nonempty most frequent word";

    const std::string boundaryText = [] {
        std::string text;
        for (int i = 0; i < 128; ++i) {
            text += "a ";
        }
        return text;
    }();
    const std::string separatedWords =
        std::string(16, 'a') + "\t" + std::string(16, 'b') + "," + std::string(16, 'a');

    const std::vector<TestCase> cases = {
        {"valid standard Base64 alphabet and punctuation", "Pz8/IH5+Pg==", "~~>"},
        {"16-character word limit and separators", Base64::encode(separatedWords),
         std::string(16, 'a')},
        {"17-character word is rejected", Base64::encode(std::string(17, 'a')), invalidText},
        {"empty decoded message is rejected", "", invalidText},
        {"separators without a word are rejected",
         Base64::encode(std::string(" \t\r\n,.!?;:()\"'")), invalidText},
        {"invalid Base64 character is rejected", "YQ$=", malformed},
        {"noncanonical Base64 padding is rejected", "YR==", malformed},
        {"345 encoded characters are rejected", std::string(345, 'A'), oversized},
        {"256 decoded characters are accepted", Base64::encode(boundaryText), "a"},
        {"257 decoded characters are rejected", Base64::encode(boundaryText + "a"), invalidText},
        {"prohibited control byte is rejected",
         Base64::encode(std::string("a") + static_cast<char>(1) + "b"), invalidText},
        {"non-ASCII decoded byte is rejected",
         Base64::encode(std::string("a") + static_cast<char>(0xff) + "b"), invalidText},
        {"case-insensitive counting", Base64::encode(std::string("Hello, WORLD! hello")), "hello"},
        {"last word is counted", Base64::encode(std::string("red blue blue")), "blue"},
        {"tied winners are rejected", Base64::encode(std::string("Beta alpha BETA alpha")), tied},
    };

    bool allPassed = true;
    for (const TestCase& test : cases) {
        auto& communication = CommunicationHandler::instance();
        communication.handleRequest(test.encoded);
        const std::string response = communication.takeResponse();
        const bool passed = response == test.expectedResponse;
        if (passed) {
            std::cout << "[PASS] " << test.name << '\n';
        } else {
            allPassed = false;
            std::cerr << "[FAIL] " << test.name << ": expected " << test.expectedResponse
                      << "; received " << response << '\n';
        }
    }

    return allPassed ? 0 : 1;
}
