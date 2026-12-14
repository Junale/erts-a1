#include "../src/arm/communication/CommunicationHandler.hpp"
#include "../src/arm/algorithm/AlgorithmPipe.hpp"
#include "../src/arm/decoder/Base64DecoderFilter.hpp"
#include "../src/arm/result/ResultPipe.hpp"

#include <FreeRTOS.h>
#include <cppcodec/base64_rfc4648.hpp>
#include <semphr.h>
#include <task.h>

#include <cmath>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <new>
#include <streambuf>
#include <string>
#include <vector>

struct TestCase {
    std::string name;
    std::string encoded;
    std::string expectedResponse;
};

class OutputCapture : public std::streambuf {
public:
    OutputCapture()
        : responseReady_(xSemaphoreCreateBinary()),
          bufferMutex_(xSemaphoreCreateMutex()), previous_(nullptr)
    {
        if (responseReady_ == nullptr || bufferMutex_ == nullptr) {
            if (responseReady_ != nullptr) {
                vSemaphoreDelete(responseReady_);
            }
            if (bufferMutex_ != nullptr) {
                vSemaphoreDelete(bufferMutex_);
            }
            throw std::bad_alloc();
        }
        previous_ = std::cout.rdbuf(this);
    }

    ~OutputCapture()
    {
        std::cout.rdbuf(previous_);
        vSemaphoreDelete(responseReady_);
        vSemaphoreDelete(bufferMutex_);
    }

    bool waitForResponse(std::string& response)
    {
        if (xSemaphoreTake(responseReady_, pdMS_TO_TICKS(5000)) != pdTRUE ||
            xSemaphoreTake(bufferMutex_, portMAX_DELAY) != pdTRUE) {
            return false;
        }
        response.swap(buffer_);
        const BaseType_t unlockStatus = xSemaphoreGive(bufferMutex_);
        if (unlockStatus != pdTRUE) {
            return false;
        }
        if (!response.empty() && response.back() == '\n') {
            response.pop_back();
        }
        return true;
    }

private:
    int_type overflow(int_type character) override
    {
        if (traits_type::eq_int_type(character, traits_type::eof())) {
            return traits_type::not_eof(character);
        }
        const char value = traits_type::to_char_type(character);
        return append(&value, 1) ? character : traits_type::eof();
    }

    std::streamsize xsputn(const char* data, std::streamsize size) override
    {
        return append(data, size) ? size : 0;
    }

    int sync() override
    {
        return xSemaphoreGive(responseReady_) == pdTRUE ? 0 : -1;
    }

    bool append(const char* data, std::streamsize size)
    {
        if (xSemaphoreTake(bufferMutex_, portMAX_DELAY) != pdTRUE) {
            return false;
        }
        buffer_.append(data, static_cast<std::size_t>(size));
        return xSemaphoreGive(bufferMutex_) == pdTRUE;
    }

    SemaphoreHandle_t responseReady_;
    SemaphoreHandle_t bufferMutex_;
    std::streambuf* previous_;
    std::string buffer_;
};

bool hasTimedResponse(const std::string& response, const std::string& result)
{
    const std::string prefix =
        "Hardware result: " + result + "\nHardware execution time: ";
    const std::string middle =
        " ms\nSoftware result: " + result + "\nSoftware execution time: ";
    if (response.compare(0, prefix.size(), prefix) != 0) {
        return false;
    }

    const std::size_t middlePosition = response.find(middle, prefix.size());
    if (middlePosition == std::string::npos) {
        return false;
    }
    const std::string hardwareTime =
        response.substr(prefix.size(), middlePosition - prefix.size());
    char* end = nullptr;
    const double hardwareMilliseconds =
        std::strtod(hardwareTime.c_str(), &end);
    if (end == hardwareTime.c_str() || *end != '\0' ||
        !std::isfinite(hardwareMilliseconds) || hardwareMilliseconds < 0.0) {
        return false;
    }

    const std::size_t softwareTimePosition = middlePosition + middle.size();
    const std::string softwareTime = response.substr(softwareTimePosition);
    end = nullptr;
    const double softwareMilliseconds =
        std::strtod(softwareTime.c_str(), &end);
    return end != softwareTime.c_str() && std::isfinite(softwareMilliseconds) &&
           softwareMilliseconds >= 0.0 &&
           std::string(end) == " ms";
}

bool reportsDecoderErrorWithoutThrowing(Base64DecoderFilter& decoder,
                                        OutputCapture& output,
                                        const std::string& input,
                                        const std::string& expectedResponse)
{
    try {
        decoder.handle(input);
    } catch (...) {
        return false;
    }
    std::string response;
    return output.waitForResponse(response) && response == expectedResponse;
}

bool reportsInvalidResultWithoutThrowing(OutputCapture& output)
{
    ResultPipe& pipe = ResultPipe::instance();
    try {
        pipe.handle({}, 0.0, {}, 0.0);
    } catch (...) {
        return false;
    }
    std::string response;
    return output.waitForResponse(response) &&
           response ==
           "ERROR: Expected exactly one nonempty most frequent word";
}

bool runValidation()
{
    using Base64 = cppcodec::base64_rfc4648;
    const std::string malformed = "ERROR: Invalid Base64 message";
    const std::string invalidText = "ERROR: Invalid decoded message";
    const std::string oversized = "ERROR: Base64 message exceeds 344 characters";
    const std::string tied = "ERROR: Expected exactly one nonempty most frequent word";

    OutputCapture output;
    Base64DecoderFilter decoder;
    const bool decoderReportsErrors =
        reportsDecoderErrorWithoutThrowing(decoder, output, "YQ$=", malformed) &&
        reportsDecoderErrorWithoutThrowing(decoder, output, "YR==", malformed) &&
        reportsDecoderErrorWithoutThrowing(decoder, output, std::string(345, 'A'), oversized) &&
        reportsDecoderErrorWithoutThrowing(
            decoder, output, Base64::encode(std::string(17, 'a')), invalidText);
    std::cerr << (decoderReportsErrors ? "[PASS] " : "[FAIL] ")
              << "decoder reports validation errors without throwing\n";

    const bool resultFilterReportsErrors = reportsInvalidResultWithoutThrowing(output);
    std::cerr << (resultFilterReportsErrors ? "[PASS] " : "[FAIL] ")
              << "result filter reports invalid results without throwing\n";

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

    bool allPassed = decoderReportsErrors && resultFilterReportsErrors;
    for (const TestCase& test : cases) {
        auto& communication = CommunicationHandler::instance();
        std::string response;
        communication.receiveRequest(test.encoded);
        const bool received = output.waitForResponse(response);
        const bool passed = test.expectedResponse.compare(0, 6, "ERROR:") == 0
                                ? received && response == test.expectedResponse
                                : received && hasTimedResponse(response, test.expectedResponse);
        if (passed) {
            std::cerr << "[PASS] " << test.name << '\n';
        } else {
            allPassed = false;
            std::cerr << "[FAIL] " << test.name << ": expected " << test.expectedResponse
                      << "; received " << response << '\n';
        }
    }

    vTaskDelay(1);
    return allPassed;
}

namespace
{
    volatile int testExitCode = 1;

    void pipelineValidationTask(void*)
    {
        try {
            testExitCode = runValidation() ? 0 : 1;
            AlgorithmPipe::instance().scheduler().shutdown();
        } catch (const std::exception& error) {
            std::cerr << "[FAIL] pipeline validation: " << error.what() << '\n';
            testExitCode = 1;
        }
        vTaskEndScheduler();
    }
}

int main()
{
    if (xTaskCreate(pipelineValidationTask, "validation",
                    configMINIMAL_STACK_SIZE * 4, nullptr,
                    tskIDLE_PRIORITY + 1, nullptr) != pdPASS) {
        std::cerr << "Unable to create pipeline validation task\n";
        return 1;
    }
    vTaskStartScheduler();
    return testExitCode;
}
