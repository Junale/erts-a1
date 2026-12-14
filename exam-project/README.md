# Secret-message project

## Designs

The architecture, class, and behaviour diagrams are in
[docs/mermaid -diagrams.md](docs/mermaid%20-diagrams.md).

ARM headers declare the classes; matching `.cpp` files contain their implementations.
Start at `receiveRequest()` in [CommunicationHandler.cpp](src/arm/communication/CommunicationHandler.cpp)
to follow the pipeline. The handler creates a request task that enters the
decoder pipe, and result/error tasks call it to send responses.

The ARM source is grouped by responsibility, with headers beside their implementations:
- `src/arm/communication`: request/response handling and error reporting.
- `src/arm/decoder`: Base64 decoding and input validation.
- `src/arm/algorithm`: algorithm pipe and software/hardware requests.
- `src/arm/result`: result pipe and result validation/response handling.
- `src/arm/active_object`: scheduler, activation queue, and base request class.

## Build and run

This application targets the Xilinx SDK FreeRTOS BSP; it is not a host-threaded
demo. Build it with the SDK's ARM toolchain and BSP headers/libraries. For CMake
builds, set `ERTS_FREERTOS_INCLUDE_DIRS` and `ERTS_FREERTOS_LIBRARIES` to the
FreeRTOS/BSP paths and link inputs supplied by that BSP. Initial configuration
also downloads cppcodec.

The demo creates a producer task and starts the FreeRTOS scheduler. Each
`receiveRequest()` starts a pipeline task; the result filter starts a separate
task to validate and send the response. The algorithm active object retains the
only work queue and serializes hardware/software execution. Pipeline tasks may
complete in a different order than their requests arrived. The scheduler is
expected to run on the Cortex-A9 target; the host CMake compiler cannot validate
the BSP integration. `sendResponse()` currently writes to standard output;
replace that transport operation with UART transmission when the hardware
communication path is connected.

The CMake test executables also require a running FreeRTOS scheduler and BSP.
They are not runnable as ordinary desktop CTest programs.

```sh
cmake -S exam-project -B exam-project/build \
  -DCMAKE_CXX_COMPILER=<Xilinx-SDK-C++-compiler> \
  -DERTS_FREERTOS_INCLUDE_DIRS="<BSP-and-FreeRTOS-include-paths>" \
  -DERTS_FREERTOS_LIBRARIES="<BSP-and-FreeRTOS-link-libraries>"
cmake --build exam-project/build
```

The demo processes the sample message in `main.cpp` and prints its unique most
frequent word, or an error if words tie. Stop it with Ctrl+C.

## Request validation

The decoder pipe forwards to its filter, which decodes Base64 and validates the
text before calling `AlgorithmPipe`. The algorithm pipe passes completed
results to `ResultPipe`, which forwards them to `ResultFilter`. Decoder
validation, invalid algorithm
results, and algorithm execution failures are reported through `ErrorHandler`;
`CommunicationHandler::receiveRequest()` reports task-creation and unexpected
pipeline failures. Successful results and reported errors go through
`CommunicationHandler::sendResponse()`. Integration tests wait for asynchronous
responses and exercise direct error reporting.

## Algorithm execution

`AlgorithmPipe` submits both hardware and software requests to a 10-entry
FreeRTOS queue. A FreeRTOS scheduler task executes them in FIFO order and
publishes each result and its execution time, or an error, through a binary
semaphore-backed `AlgorithmResult`. Execution times are reported in
milliseconds using the Xilinx high-resolution timer. The hardware interval
covers accelerator start through observed completion, without a tick-sized
polling delay; this is observed completion latency, not an internal accelerator
cycle count. The software interval covers the word-counting algorithm.
Queue-full sends block rather than dropping requests. Scheduler destruction
closes the queue, drains pending requests, and waits for the worker task to exit.
Request failures propagate as error strings and are rethrown as
`std::runtime_error` by `AlgorithmResult::get()`.

The software algorithm counts words without regard to ASCII letter case and
returns every word tied for the highest frequency. `ResultFilter` forwards a
summary containing the hardware and software winner and execution time when
both algorithms have exactly one nonempty winner; otherwise it reports a
validation error through `ErrorHandler`. `ResultPipe` owns and invokes the
result filter.

The original [HLS implementation](src/hls/hls.cpp) is unchanged.
[hls_simple.cpp](src/hls/hls_simple.cpp) is a separate HLS top function,
`word_frequency_simple`: it splits text into words and counts each word by
comparing it with the other words. It returns all tied winners, their number,
and their frequency. Unlike the original, it does not select just the first tie.
Winner order is not significant. The request pipeline now runs both
implementations and reports both results and measured execution times.

The new HLS interface accepts already-validated text (0-256 bytes, words up to
16 bytes). Its output buffer holds 128 null-terminated words of 17 bytes each;
only the first `winner_count` entries are valid. No words yields zero winners
and a frequency of zero. It uses fixed buffers and no dynamic allocation.
The test cases exercise its C++ behaviour; FPGA synthesis and hardware
integration still require the HLS tools and generated IP core.

## Run tests

```powershell
ctest --test-dir .\exam-project\build --output-on-failure
```

To see each validation case:

```powershell
.\exam-project\build\pipeline_validation.exe
```

In VS Code, select **Exam project: run demo** or **Exam project: run tests** in
Run and Debug, then press F5. Both profiles build the project before running.
