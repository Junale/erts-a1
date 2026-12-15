#include "./HardwareAlgorithmMethodRequest.hpp"

#include "../communication/ErrorHandler.hpp"

#include "xparameters.h"
#include "xword_frequency_simple.h"
#include "xil_cache.h"
#include "xil_types.h"
#include "xstatus.h"

#include <string>
#include <utility>

namespace
{
    XWord_frequency_simple accelerator;
    bool initialized = false;
    bool timedOut = false;
}

HardwareAlgorithmMethodRequest::HardwareAlgorithmMethodRequest(
    std::string data, int requestId)
    : AlgorithmMethodRequest(std::move(data), requestId, "hardware")
{
}

AlgorithmBuffers *HardwareAlgorithmMethodRequest::buffers()
{
    if (timedOut)
    {
        ErrorHandler::instance().report(
            "Request id \"" + std::to_string(requestId()) +
            "\": Hardware accelerator unavailable after timeout");
        return nullptr;
    }

    // Keep these buffers separate from software if the accelerator times out.
    static AlgorithmBuffers buffer;
    return &buffer;
}

bool HardwareAlgorithmMethodRequest::runAlgorithm(
    AlgorithmBuffers &buffer, int length, XTime &elapsedCounts)
{
    if (!initialized)
    {
        XWord_frequency_simple_Config config = {};
        config.DeviceId = XPAR_XWORD_FREQUENCY_SIMPLE_0_DEVICE_ID;
        config.Control_BaseAddress =
            XPAR_XWORD_FREQUENCY_SIMPLE_0_S_AXI_CONTROL_BASEADDR;
        if (XWord_frequency_simple_CfgInitialize(&accelerator, &config) != XST_SUCCESS)
        {
            ErrorHandler::instance().report(
                "Request id \"" + std::to_string(requestId()) +
                "\": Hardware accelerator initialization failed");
            return false;
        }
        initialized = true;
    }

    Xil_DCacheFlushRange((INTPTR)buffer.text, sizeof(buffer.text));
    Xil_DCacheFlushRange((INTPTR)buffer.bestWords, sizeof(buffer.bestWords));
    Xil_DCacheFlushRange((INTPTR)&buffer.winnerCount, sizeof(buffer.winnerCount));
    Xil_DCacheFlushRange((INTPTR)&buffer.bestCount, sizeof(buffer.bestCount));

    XWord_frequency_simple_Set_text_r(&accelerator, (u32)(UINTPTR)buffer.text);
    XWord_frequency_simple_Set_length_r(&accelerator, (u32)length);
    XWord_frequency_simple_Set_best_words(&accelerator, (u32)(UINTPTR)buffer.bestWords);
    XWord_frequency_simple_Set_winner_count(&accelerator, (u32)(UINTPTR)&buffer.winnerCount);
    XWord_frequency_simple_Set_best_count(&accelerator, (u32)(UINTPTR)&buffer.bestCount);

    XTime start;
    XTime_GetTime(&start);
    XWord_frequency_simple_Start(&accelerator);
    const XTime timeout = static_cast<XTime>(COUNTS_PER_SECOND) * 5;
    while (!XWord_frequency_simple_IsDone(&accelerator))
    {
        XTime now;
        XTime_GetTime(&now);
        if (now - start > timeout)
        {
            timedOut = true;
            ErrorHandler::instance().report(
                "Request id \"" + std::to_string(requestId()) +
                "\": Hardware accelerator timed out (after 5 seconds)");
            return false;
        }
    }
    XTime end;
    XTime_GetTime(&end);
    elapsedCounts = end - start;

    Xil_DCacheInvalidateRange((INTPTR)buffer.bestWords, sizeof(buffer.bestWords));
    Xil_DCacheInvalidateRange((INTPTR)&buffer.winnerCount, sizeof(buffer.winnerCount));
    Xil_DCacheInvalidateRange((INTPTR)&buffer.bestCount, sizeof(buffer.bestCount));
    return true;
}
