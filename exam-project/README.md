# Secret-message system scaffold

## Status and design mapping

The portable, header-only C++17 library in [src/arm](src/arm) scaffolds all classes, methods,
inheritance, and ownership from the detailed [design diagrams](mermaid%20-diagrams.md).
Methods are defined inside their classes in `.hpp` files (implicitly inline);
no separate ARM `.cpp` files or compiled library are needed. CMake exposes an
`INTERFACE` target carrying the include path and C++17 requirement.
Only constructors, singleton access, and scheduler access are implemented.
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
- `List<string>` becomes `AlgorithmResult`, a `std::vector<std::string>` containing
  **every distinct word tied for the maximum frequency**, not all input words.
  An empty result means no words; exactly one nonempty word means success.
- A request owns its input string and a `std::promise<AlgorithmResult>`.
  The caller owns the corresponding `std::future<AlgorithmResult>`.
  Unlike the sequence diagram's custom Future, `std::future` has no `setResult`;
  the request fulfils the promise with `set_value` or `set_exception`.
- The activation queue owns polymorphic requests through `std::unique_ptr`.
  `AlgorithmMethodRequest` is abstract and has a virtual destructor.
- `getFilter()` returns a reference, not a copied filter. Filter collections are
  declared but not populated until their worker/selection policy is implemented.
- `AlgorithmPipe` owns one queue and a scheduler referencing that same queue.
  The added `scheduler()` accessor lets a future OS worker dispatch that queue;
  it avoids accidentally constructing a scheduler with a different queue.
- UART methods were not specified in the diagrams. `receive()` is the future
  framed-input entry point; `send(data)` is the shared result/error output seam.
  Neither chooses a board driver yet.

## Implementation plan

### 1. Agree on the protocol and bounded-input contract

Before method logic, specify UART framing, Base64 alphabet/padding/whitespace
rules, text encoding, empty-input policy, word separators, case normalisation,
message/word limits, error frames, overload behaviour, and latency/throughput
targets. These are not defined by the diagrams.

Use the existing [HLS kernel](src/hls/hls.cpp) as evidence, not an implicit
requirement: it currently accepts at most 256 input bytes, stores words up to
16 characters, lowercases ASCII, and recognises a particular separator set.
It silently truncates longer words and returns the first maximum on a tie.
Those behaviours must not silently become the system contract.

For initial HW/SW parity, propose rejecting messages over 256 decoded bytes and
words over 16 characters, and sharing the kernel's ASCII separator/case rules.
Confirm these limits before implementation; never truncate to make input fit.
Calculate the encoded-frame limit from the agreed decoded limit and framing.

### 2. Implement the synchronous software reference and result validation

| Class/method | Planned logic |
| --- | --- |
| `SoftwareAlgorithmMethodRequest::execute` | Tokenise with the agreed rules, count normalised words, determine the maximum, and collect every tied winner in deterministic order. Set the promise exactly once. Convert execution failures into the promise's exception so callers do not wait indefinitely. |
| `ResultFilter::validate` | Accept exactly one nonempty winning word. Reject zero winners and multiple winners. |
| `ResultFilter::handle` | Validate; on failure call `ErrorHandler::report` and stop; otherwise send the sole winner through `UART::send`. |

Keep the counting routine independent of UART and scheduling so it can be tested
as the software reference for the accelerator. Add that helper when implementing
the algorithm, rather than adding an empty abstraction now.

### 3. Implement decoding and its pipeline

| Class/method | Planned logic |
| --- | --- |
| `Base64DecoderFilter::base64Decode` | Decode only the agreed Base64 form. Detect invalid characters, invalid padding/length, and noncanonical trailing bits; enforce output bounds before writing. Malformed input must be distinguishable from a valid empty decode. |
| `Base64DecoderFilter::validate` | Check decoded length, allowed text bytes, and agreed word-length constraints; do not silently normalise invalid input. |
| `Base64DecoderFilter::handle` | Decode, validate, and forward accepted text to `AlgorithmPipe::handle`; report a specific decoding/validation failure exactly once and do not forward it. Catch only the defined decoding failures, not arbitrary programming errors. |
| `Base64DecoderPipe::getFilter` | Initially return one pre-created stateless decoder filter. Do not equate a vector of filters with parallel execution. |
| `Base64DecoderPipe::handle` | Delegate one complete encoded frame to the selected filter. |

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
| `AlgorithmPipe::handle` | Select the deployment's backend, submit, await completion in the caller task, then pass winners to the result filter. Translate defined execution failures to `ErrorHandler::report` once. |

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
(matching `AlgorithmResult`), or agree on an explicitly revised typed result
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

With a configured C++17 compiler and CMake:

```powershell
cmake -S .\exam-project -B .\exam-project\build
cmake --build .\exam-project\build
ctest --test-dir .\exam-project\build --output-on-failure
```

For multi-configuration generators, add `--config Debug` to the build command
and `-C Debug` to CTest. The library excludes HLS synthesis sources and needs no
board SDK. The temporary scaffold tests verify that unfinished pipeline and
execution entry points fail explicitly, not that the eventual system works.
