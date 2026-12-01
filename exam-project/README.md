# Secret-message project

## Designs

The architecture, class, and behaviour diagrams are in
[docs/mermaid -diagrams.md](docs/mermaid%20-diagrams.md).

ARM headers declare the classes; matching `.cpp` files contain their implementations.
Start at `handleRequest()` in [CommunicationHandler.cpp](src/arm/communication/CommunicationHandler.cpp)
to follow the pipeline. Stages call the next stage directly, without callbacks.

The ARM source is grouped by responsibility, with headers beside their implementations:
- `src/arm/communication`: request/response handling and error reporting.
- `src/arm/decoder`: Base64 decoding and input validation.
- `src/arm/algorithm`: algorithm pipe, software/hardware requests, and result validation.
- `src/arm/active_object`: scheduler, activation queue, and base request class.

## Build and run

Run these commands from the repository root with CMake, Git, and a C++17 compiler
installed. Initial configuration downloads cppcodec.

```powershell
cmake -S .\exam-project -B .\exam-project\build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build .\exam-project\build
.\exam-project\build\secret_message_demo.exe
```

The demo processes the sample message in `main.cpp` and prints its unique most
frequent word, or an error if words tie. Stop it with Ctrl+C.

## Request validation

The decoder pipe forwards to its filter, which decodes Base64, validates the
text, and calls `AlgorithmPipe` directly. Decoder and result validation failures
throw exceptions. `CommunicationHandler::handleRequest()` reports pipeline
exceptions once through `ErrorHandler`. Integration tests use this same request
path and read the response queue, without replacing pipeline stages with callbacks.

## Algorithm execution

`AlgorithmPipe` submits software requests to a thread-safe activation queue.
One scheduler worker executes them in FIFO order and fulfils their promises;
the pipeline waits on each future before passing the result to `ResultFilter`.
Scheduler destruction closes the queue, finishes pending requests, and joins
the worker. Request failures propagate through their futures.

The software algorithm counts words without regard to ASCII letter case and
returns every word tied for the highest frequency. `ResultFilter` forwards a
single nonempty winner to the response queue; otherwise it throws a validation error.

The original [HLS implementation](src/hls/hls.cpp) is unchanged.
[hls_simple.cpp](src/hls/hls_simple.cpp) is a separate HLS top function,
`word_frequency_simple`: it splits text into words and counts each word by
comparing it with the other words. It returns all tied winners, their number,
and their frequency. Unlike the original, it does not select just the first tie.
Winner order is not significant.

The new HLS interface accepts already-validated text (0-256 bytes, words up to
16 bytes). Its output buffer holds 128 null-terminated words of 17 bytes each;
only the first `winner_count` entries are valid. No words yields zero winners
and a frequency of zero. It uses fixed buffers and no dynamic allocation.
The host tests exercise its C++ behaviour; FPGA synthesis and hardware
integration still need the HLS tools and IP core. `executeHardware()` remains
explicitly unimplemented.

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
