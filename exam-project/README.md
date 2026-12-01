# Secret-message system scaffold

## Status and design mapping

The portable, header-only C++17 library in [src/arm](src/arm) scaffolds all classes, methods,
inheritance, and ownership from the detailed [design diagrams](mermaid%20-diagrams.md).
Methods are defined inside their classes in `.hpp` files (implicitly inline);
no separate ARM `.cpp` files or compiled library are needed. CMake exposes an
`INTERFACE` target carrying the include path and C++17 requirement.
Base64 decoding uses the header-only, MIT-licensed cppcodec v0.2 dependency,
pinned to a specific commit and fetched by CMake without building upstream tools.
Decoder/result filters, pipe forwarding/filter selection, and error forwarding
are implemented. Active Object execution and UART remain unimplemented.
All unfinished methods throw `std::logic_error` naming the method: there are no
fake decoded strings, successful transmissions, or unfinished futures returned.
This is not yet a working application. Exceptions here are development markers,
not the eventual board error-handling policy.

The architecture is Pipes and Filters around an Active Object:

`UART -> Base64DecoderPipe -> Base64DecoderFilter -> AlgorithmPipe`

`AlgorithmPipe -> ActivationQueue <- Scheduler -> AlgorithmMethodRequest`

`AlgorithmPipe -> ResultFilter -> UART`

Decoder/result failures flow through `ErrorHandler -> UART`.

The domain classes (`SecretAgent`, `PC`, `ZYBO`, `SecretMessage`, `SecretCode`)
describe actors, devices, and concepts, rather than additional software classes
with specified methods. The architecture's `Base64Decoder` is realised by the
decoder pipe/filter; `SecretAlgorithm` by the two concrete method requests.

### C++ interpretations of the diagrams

- Singleton classes expose `instance()` and cannot be copied.
- `List<string>` maps directly to `std::list<std::string>` without an alias, containing
  **every distinct word tied for the maximum frequency**, not all input words.
  An empty result means no words; exactly one nonempty word means success.
- A request owns its input string and a `std::promise<std::list<std::string>>`.
  The caller owns the corresponding `std::future<std::list<std::string>>`.
  Unlike the sequence diagram's custom Future, `std::future` has no `setResult`;
  the request fulfils the promise with `set_value` or `set_exception`.
- The activation queue owns polymorphic requests through `std::unique_ptr`.
  `AlgorithmMethodRequest` is abstract and has a virtual destructor.
- `getFilter()` returns a reference to one pre-created stateless filter, not a
  copied filter. Multiple workers and load balancing are not implemented.
- Filters accept optional next/error callbacks for isolated testing. Defaults
  follow the singleton chain shown above; normal callers only call `handle`.
- `AlgorithmPipe` owns one queue and a scheduler referencing that same queue.
  The added `scheduler()` accessor lets a future OS worker dispatch that queue;
  it avoids accidentally constructing a scheduler with a different queue.
- UART methods were not specified in the diagrams. `receive()` is the future
  framed-input entry point; `send(data)` is the shared result/error output seam.
  Neither chooses a board driver yet.

## Implementation plan

### 1. Input contract and remaining protocol decisions

The implemented decoder accepts canonical standard Base64 (`+` and `/` alphabet),
requires padding when needed, rejects whitespace, misplaced padding and nonzero
padding bits, and bounds encoded input to 344 characters before allocation.
Decoded input must contain 1-256 bytes of printable ASCII or tab/CR/LF, with at
most 16 characters per word. Word separators are exactly
`space, LF, tab, CR, comma, period, !, ?, ;, :, (, ), double quote, single quote`.
Text is forwarded unchanged, including case and separators. At least one word
(a nonempty run of non-separator characters) is required; empty, whitespace-only,
and separator-only messages are rejected before reaching the algorithm.

Still specify UART framing, algorithm case normalisation, final error framing,
overload behaviour, and latency/throughput targets. These are not defined by the
diagrams. Error reporting currently passes `ERROR: ` followed by the error
description to the unchanged UART stub; this is not a serial framing protocol.

Use the existing [HLS kernel](src/hls/hls.cpp) as evidence, not an implicit
requirement: it currently accepts at most 256 input bytes, stores words up to
16 characters, lowercases ASCII, and recognises a particular separator set.
It silently truncates longer words and returns the first maximum on a tie.
Those behaviours must not silently become the system contract.

The decoder now enforces the agreed 256-byte/16-character limits and separator
rules without truncation. These constraints also need enforcement at any future
entry point that bypasses the decoder. Framing overhead is not part of the
344-character Base64 payload limit.

### 2. Implement the synchronous software reference and result validation

| Class/method | Planned logic |
| --- | --- |
| `SoftwareAlgorithmMethodRequest::execute` | Tokenise with the agreed rules, count normalised words, determine the maximum, and collect every tied winner in deterministic order. Set the promise exactly once. Convert execution failures into the promise's exception so callers do not wait indefinitely. |
| `ResultFilter::validate` | Accept exactly one nonempty winning word. Reject zero winners and multiple winners. |
| `ResultFilter::handle` | Validate; on failure call `ErrorHandler::report` and stop; otherwise send the sole winner through `UART::send`. |

Result-filter methods are implemented. The software request remains stubbed.

Keep the counting routine independent of UART and scheduling so it can be tested
as the software reference for the accelerator. Add that helper when implementing
the algorithm, rather than adding an empty abstraction now.

### 3. Implement decoding and its pipeline

| Class/method | Planned logic |
| --- | --- |
| `Base64DecoderFilter::base64Decode` | Bound encoded input before decoding with cppcodec. Compare re-encoded output with the input to enforce canonical Base64, including zero padding bits. Translate library parse errors into the filter's decoding error. |
| `Base64DecoderFilter::validate` | Check decoded length, allowed text bytes, word-length constraints, and presence of at least one word; do not silently normalise invalid input. |
| `Base64DecoderFilter::handle` | Decode, validate, and forward accepted text to `AlgorithmPipe::handle`; report a specific decoding/validation failure exactly once and do not forward it. Catch only the defined decoding failures, not arbitrary programming errors. |
| `Base64DecoderPipe::getFilter` | Initially return one pre-created stateless decoder filter. Do not equate a vector of filters with parallel execution. |
| `Base64DecoderPipe::handle` | Delegate one complete encoded frame to the selected filter. |

All methods in this section are implemented. Invalid decoding reports the
specific decoding error; failed decoded-text validation reports
`Invalid decoded message`. Both stop processing. Only decoding exceptions from
the decode operation itself are caught; downstream failures propagate.

### 4. Implement the Active Object and completion flow

| Class/method | Planned logic |
| --- | --- |
| `ActivationQueue::enqueue` | Reject null requests; transfer ownership into a bounded FIFO under the OS synchronisation primitive. Wake the scheduler; report saturation according to the agreed overload policy. |
| `ActivationQueue::dequeue` | Wait for work or explicit shutdown under the same synchronisation primitive, then remove and return one owned request. Define a documented shutdown outcome; never dereference an empty queue. |
| `ActivationQueue::isEmpty` | Return a synchronised snapshot, for observation only. Do not use a separate empty-check followed by dequeue for correctness. |
| `Scheduler::enqueue` | Forward ownership to its referenced queue. |
| `Scheduler::dispatch` | Run the worker loop, dequeue requests, and invoke `execute()` outside the queue lock. Exit according to the explicit shutdown policy. Each accepted request must reach a terminal promise state. |
| `AlgorithmPipe::executeSoftware` | Construct promise, obtain future once, create the software request, enqueue it through the scheduler, and return the future without waiting. Submission failures must be explicit. |
| `AlgorithmPipe::executeHardware` | Use the same submission path, but construct a hardware request. Never silently fall back to software. |
| `AlgorithmPipe::getFilter` | Initially return one pre-created stateless result filter. |
| `AlgorithmPipe::handle` | Currently submit to the software execution entry point, await completion in the caller task, then pass winners to the result filter. Backend selection and handling of defined execution failures belong to the later Active Object implementation. |

`AlgorithmPipe::getFilter` and `handle` are wired. All Active Object methods
remain stubbed: valid decoder input currently reaches
`AlgorithmPipe::executeSoftware` and throws its explicit not-implemented error.
No temporary synchronous algorithm bypass or dummy result has been added.

The diagram labelled "Synchronous Design" actually describes the Active Object
internals. The sequence's `future.get()` blocks its caller: the scheduler **must**
run in another OS task before this call, or the system deadlocks. Begin with one
UART/pipeline task and one scheduler task, processing one message at a time.
Receiving subsequent frames concurrently needs a separately designed bounded
completion/response-ordering policy; futures alone do not provide this.

At the board-binding stage add queue capacity, synchronisation, stop/wakeup and
worker lifecycle operations using the required ZYBO abstract OS package. Its API
is not available in this repository, so the scaffold deliberately has no
`std::thread` worker or guessed board API. The portable STL containers currently
allocate dynamically; bound/preallocate storage if real-time requirements demand
it. Do not claim deterministic timing from this scaffold.

### 5. Implement transport and error reporting

| Class/method | Planned logic |
| --- | --- |
| `UART::receive` | Read through the board transport binding, accumulate one bounded frame, handle partial reads/overflow/disconnect, and submit only complete frames to the decoder pipe. Define recovery to the next frame after malformed input. |
| `UART::send` | Encode the agreed response framing, handle partial writes, and serialise complete writes so results/errors cannot interleave. |
| `ErrorHandler::report` | Format a protocol error response and send it through UART. A UART failure must propagate to the top-level runtime fault path, not recursively call the same reporter. |

Error forwarding is implemented using the prefix described above. UART is
unchanged, so result/error output currently throws `UART::send is not implemented`.
Errors from UART are not swallowed or recursively reported.

Add a board composition/startup entry point only once the runtime is available:
initialise UART and bounded pools, start the scheduler worker, process input,
then stop accepting work, complete/cancel pending promises, wake/join the worker,
and release resources before singleton destruction.

### 6. Integrate and verify the hardware alternative

`HardwareAlgorithmMethodRequest::execute` must validate transfer bounds, prepare
buffers, perform the board-required cache maintenance, program the generated
AXI driver, start the IP, wait with a bounded timeout, validate completion/output,
and fulfil its promise or store the defined failure.

**Required HLS contract change:** the current kernel returns only `best_word`
and `best_count`, losing tie information required by `ResultFilter`. Extend the
kernel and its testbench to return all tied winners with a bounded count/buffer
(matching `std::list<std::string>`), or agree on an explicitly revised typed result
contract carrying uniqueness status across both backends and update the
diagrams/interfaces together. A single word/count cannot establish uniqueness.
The existing HLS files are unchanged by this scaffold.

After C simulation passes, regenerate the IP/driver and connect AXI memory/control
interfaces. Do not call the host C function and label that hardware execution.
Measure end-to-end latency including decode, queue wait, transfers, processing,
and UART, and compare HW/SW against the agreed requirements.

## Verification milestones

1. Replace scaffold checks as methods are implemented. Add reference-algorithm
   cases: unique winner, two-way tie, all words unique, empty/separator-only text,
   mixed case, punctuation, and the agreed exact/one-over input and word limits.
2. Decoder: valid padded/unpadded forms as agreed, malformed characters/padding,
   trailing bits, prohibited decoded bytes, and encoded/decoded boundary sizes.
3. Queue/future: FIFO ownership, queue saturation, concurrent submission,
   exception delivery, shutdown while idle/busy, and no indefinitely pending
   accepted requests.
4. Pipeline with a test transport: one correctly framed result or error per input;
   no algorithm invocation after decode failure; no successful tie response;
   partial reads/writes and recovery after an oversized frame.
5. HLS C simulation: compare the full winner set against the reference on the same
   boundary/tie cases; then test driver timeouts and actual board HW/SW parity.

## Build the scaffold

With a configured C++17 compiler, Git, and CMake:

```powershell
cmake -S .\exam-project -B .\exam-project\build
cmake --build .\exam-project\build
ctest --test-dir .\exam-project\build --output-on-failure
```

For multi-configuration generators, add `--config Debug` to the build command
and `-C Debug` to CTest. Initial configuration needs network access to fetch
cppcodec. For an offline build, supply an existing checkout of the pinned commit
using `-DFETCHCONTENT_SOURCE_DIR_CPPCODEC="C:\path\to\cppcodec"` when configuring.
The library excludes HLS synthesis sources and needs no
board SDK. Tests verify exact decoded output, validation limits, malformed
Base64 rejection, exclusive success/error routing, and the unchanged execution
and UART boundaries. Active Object scaffold checks remain until implementation;
this is not yet a working end-to-end board application.
