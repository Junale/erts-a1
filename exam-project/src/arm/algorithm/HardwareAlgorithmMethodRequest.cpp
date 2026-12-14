
#include "./HardwareAlgorithmMethodRequest.hpp"

#include "xparameters.h"
#include "xword_frequency_simple.h"
#include "xil_cache.h"
#include "xil_types.h"
#include "xstatus.h"
#include "xtime_l.h"

#include <cstring>
#include <stdexcept>
#include <string>

#define HW_MAX_TEXT 256
#define HW_MAX_WORDS 128
#define HW_WORD_SIZE 17

namespace
{
    // Buffers must reside in DDR accessible to the HLS accelerator.
    static char inputBuffer[HW_MAX_TEXT]
        __attribute__((aligned(64)));

    static char outputBuffer[HW_MAX_WORDS][HW_WORD_SIZE]
        __attribute__((aligned(64)));

    static int winnerCount
        __attribute__((aligned(64)));

    static int bestCount
        __attribute__((aligned(64)));

    static XWord_frequency_simple accelerator;

    static bool initialized = false;

    static SemaphoreHandle_t hardwareMutex = nullptr;

    void initializeHardware()
    {
        if (hardwareMutex == nullptr)
        {
            hardwareMutex = xSemaphoreCreateMutex();

            if (hardwareMutex == nullptr)
                throw std::runtime_error(
                    "Failed to create hardware mutex");
        }

        if (!initialized)
        {
            XWord_frequency_simple_Config config;

            config.DeviceId =
                XPAR_XWORD_FREQUENCY_SIMPLE_0_DEVICE_ID;

            config.Control_BaseAddress =
                XPAR_XWORD_FREQUENCY_SIMPLE_0_S_AXI_CONTROL_BASEADDR;

            if (XWord_frequency_simple_CfgInitialize(
                    &accelerator, &config) != XST_SUCCESS)
            {
                throw std::runtime_error(
                    "Failed to initialize HLS accelerator");
            }

            initialized = true;
        }
    }
}

void HardwareAlgorithmMethodRequest::execute()
{
    bool mutexTaken = false;

    try
    {
        if (data_.size() > HW_MAX_TEXT)
        {
            throw std::invalid_argument(
                "Input exceeds maximum size of 256 bytes");
        }

        initializeHardware();

        if (xSemaphoreTake(hardwareMutex, portMAX_DELAY) != pdTRUE)
        {
            throw std::runtime_error(
                "Failed to acquire hardware mutex");
        }

        mutexTaken = true;

        // Prepare input and output buffers.
        std::memset(inputBuffer, 0, sizeof(inputBuffer));
        std::memset(outputBuffer, 0, sizeof(outputBuffer));

        winnerCount = 0;
        bestCount = 0;

        std::memcpy(
            inputBuffer,
            data_.data(),
            data_.size());

        // Ensure all CPU changes reach DDR before accelerator access.
        Xil_DCacheFlushRange(
            (INTPTR)inputBuffer,
            sizeof(inputBuffer));

        Xil_DCacheFlushRange(
            (INTPTR)outputBuffer,
            sizeof(outputBuffer));

        Xil_DCacheFlushRange(
            (INTPTR)&winnerCount,
            sizeof(winnerCount));

        Xil_DCacheFlushRange(
            (INTPTR)&bestCount,
            sizeof(bestCount));

        // Configure accelerator input.
        XWord_frequency_simple_Set_text_r(
            &accelerator,
            (u32)(UINTPTR)inputBuffer);

        XWord_frequency_simple_Set_length_r(
            &accelerator,
            (u32)data_.size());

        // Configure output buffers.
        XWord_frequency_simple_Set_best_words(
            &accelerator,
            (u32)(UINTPTR)outputBuffer);

        XWord_frequency_simple_Set_winner_count(
            &accelerator,
            (u32)(UINTPTR)&winnerCount);

        XWord_frequency_simple_Set_best_count(
            &accelerator,
            (u32)(UINTPTR)&bestCount);

        // Poll without a tick delay so completion latency is not tick-quantized.
        XTime start;
        XTime_GetTime(&start);
        XWord_frequency_simple_Start(&accelerator);

        // Wait for completion, with a five-second timeout.
        const XTime timeout = static_cast<XTime>(COUNTS_PER_SECOND) * 5;
        while (!XWord_frequency_simple_IsDone(&accelerator))
        {
            XTime now;
            XTime_GetTime(&now);
            if (now - start > timeout)
            {
                throw std::runtime_error(
                    "HLS accelerator timed out");
            }
        }
        XTime end;
        XTime_GetTime(&end);
        const XTime elapsedCounts = end - start;
        if (elapsedCounts > timeout)
        {
            throw std::runtime_error("HLS accelerator timed out");
        }
        setExecutionTime(
            static_cast<double>(elapsedCounts) * 1000.0 / COUNTS_PER_SECOND);

        // Discard stale CPU cache lines before reading PL output.
        Xil_DCacheInvalidateRange(
            (INTPTR)outputBuffer,
            sizeof(outputBuffer));

        Xil_DCacheInvalidateRange(
            (INTPTR)&winnerCount,
            sizeof(winnerCount));

        Xil_DCacheInvalidateRange(
            (INTPTR)&bestCount,
            sizeof(bestCount));

        if (winnerCount < 0 || winnerCount > HW_MAX_WORDS)
        {
            throw std::runtime_error(
                "Invalid winner_count from accelerator");
        }

        if (bestCount < 0)
        {
            throw std::runtime_error(
                "Invalid best_count from accelerator");
        }

        // Convert winning words to the application's result type.
        AlgorithmResult::value_type words;

        for (int i = 0; i < winnerCount; ++i)
        {
            int length = 0;

            while (length < HW_WORD_SIZE &&
                   outputBuffer[i][length] != '\0')
            {
                ++length;
            }

            words.push_back(
                std::string(outputBuffer[i], length));
        }

        xSemaphoreGive(hardwareMutex);
        mutexTaken = false;

        // Publish result to the caller waiting in AlgorithmResult::get().
        setValue(std::move(words));
    }
    catch (const std::exception &e)
    {
        if (mutexTaken)
            xSemaphoreGive(hardwareMutex);

        setException(e.what());
    }
}
