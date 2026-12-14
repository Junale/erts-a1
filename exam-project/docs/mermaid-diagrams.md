```mermaid
---
    title: Domain Model
    config:
        class:
            hideEmptyMembersBox: true
---
classDiagram
class SecretMessage
class SecretCode
class SecretAgent
class PC
class ZYBO

    SecretAgent --> SecretMessage : has a
    SecretAgent --> SecretCode : wants to find a
    SecretAgent --> PC : uses

    PC --> ZYBO : uses

    ZYBO --> SecretMessage : recieves a
    ZYBO --> SecretCode : decodes a

    SecretMessage --> SecretCode : most frequent word

```

```mermaid
---
    title: Use Case Diagram
---
usecase-beta
direction LR
actor SecretAgent("Secret Agent")

systemBoundary System["Secret-code processing system"]
    ExtractSecretCode("Extract SecretCode")
end

SecretAgent --> ExtractSecretCode
```

```mermaid
---
    title: Architecture Structural Component Diagram
    config:
        class:
            hideEmptyMembersBox: true
---
classDiagram
    class CommunicationHandler
    class Base64Decoder
    class SecretAlgorithm
    class ResultPipe
    class ResultFilter
    class ErrorHandler

    CommunicationHandler --> Base64Decoder : sends base64 encoded data to
    Base64Decoder --> SecretAlgorithm : sends decoded data to
    SecretAlgorithm --> ResultPipe : sends algorithm results to
    ResultPipe --> ResultFilter : forwards results to
    ResultFilter --> CommunicationHandler : sends result to
    ErrorHandler --> CommunicationHandler : sends error to

    CommunicationHandler --> ErrorHandler : reports pipeline errors

```

```mermaid
---
    title: Architecture Behavioral Activity Diagram
---
flowchart TB
    A[Receive SecretMessage from CommunicationHandler] --> B[Base64 decode SecretMessage]
    B --> C{Decoding Successful?}
    C -->|No| F[Report Error]
    C -->|Yes| G[Find Most Frequent Word]
    G --> I{Is one word the most frequent?}
    I -->|No| F[Report Error]
    I -->|Yes| J[Report Most Frequent Word]
    J --> K[Send Most Frequent Word from CommunicationHandler]
```

```mermaid
---
    title: Hardware-Accelerated Deployment Diagram
    config:
        flowchart:
            curve: linear
---
flowchart LR
    PC["PC (device)"]

    subgraph ZYBO["ZYBO (device)"]
        direction LR

        subgraph FPGA["FPGA (programmable logic)"]
            direction TB
            SecretAlgorithm["SecretAlgorithm (component)"]
        end

        subgraph ARM["ARM (processor)"]
            direction TB
            CommunicationHandler["CommunicationHandler (component)"]
            Base64Decoder["Base64Decoder (component)"]
            ResultFilter["ResultFilter (component)"]
            ErrorHandler["ErrorHandler (component)"]
            CommunicationHandler ~~~ Base64Decoder ~~~ ResultFilter ~~~ ErrorHandler
        end

        FPGA -->|Memory bus| ARM
    end

    PC ---|Serial USB| ZYBO
```

```mermaid
---
    title: Alternative Deployment Diagram
    config:
        flowchart:
            curve: linear
---
flowchart LR
    PC["PC (device)"]

    subgraph ZYBO["ZYBO (device)"]
        direction LR
        FPGA["FPGA (programmable logic)"]

        subgraph ARM["ARM (processor)"]
            direction TB
            CommunicationHandler["CommunicationHandler (component)"]
            Base64Decoder["Base64Decoder (component)"]
            SecretAlgorithm["SecretAlgorithm (component)"]
            ResultFilter["ResultFilter (component)"]
            ErrorHandler["ErrorHandler (component)"]

            CommunicationHandler ~~~ Base64Decoder ~~~ SecretAlgorithm ~~~ ResultFilter ~~~ ErrorHandler
        end

        FPGA ---|Memory bus| ARM
    end

    PC ---|Serial USB| ZYBO
```

```mermaid
---
    title: Error Handling Class Diagram
    config:
        class:
            hideEmptyMembersBox: true
---
classDiagram
    direction BT
    class CommunicationHandler {
        <<singleton>>
        - requestId_: atomic~int~
        - CommunicationHandler()
        - ~CommunicationHandler()
        - getRequestId() int
        - requestTaskEntry(context: void*) void$
        + instance() CommunicationHandler$
        + receiveRequest(data: string): void
        + sendResponse(data: string): void
    }
    class ErrorHandler {
        <<singleton>>
        - ErrorHandler()
        + instance() ErrorHandler$
        + report(error: string): void
    }
    class Base64DecoderPipe {
        <<singleton>>
        - filters_: vector~Base64DecoderFilter~
        - nextFilterIndex_: atomic~size_t~
        - Base64DecoderPipe()
        - getFilter(index: size_t) Base64DecoderFilter
        - taskEntry(context: void*) void$
        + instance() Base64DecoderPipe$
        + handle(data: string, requestId: int): void
    }
    class Base64DecoderFilter {
        - maxTextLength_: size_t$
        - maxWordLength_: size_t$
        - maxEncodedLength_: size_t$
        - base64Decode(data: string, decoded: string, requestId: int) bool
        - validate(decodedData: string) bool
        + handle(data: string, requestId: int): void
    }
    class ResultPipe {
        <<singleton>>
        - filters_: vector~ResultFilter~
        - nextFilterIndex_: atomic~size_t~
        - ResultPipe()
        - getFilter(index: size_t) ResultFilter
        - taskEntry(context: void*) void$
        + instance() ResultPipe$
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }
    class ResultFilter {
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }
    class AlgorithmMethodRequest {
        - data_: string
        - requestId_: int
        - executionType_: string
        - executionTime_: double
        # data() string
        # requestId() int
        # executionType() string
        # executionTime() double
        # setExecutionTime(executionTime: double) void
        # getResultPipe() ResultPipe
        + AlgorithmMethodRequest(data: string, requestId: int, executionType: string)
        + ~AlgorithmMethodRequest()
        + execute() void*
    }
    class HardwareAlgorithmMethodRequest {
        + HardwareAlgorithmMethodRequest(data: string, requestId: int)
        + execute() void
    }
    class SoftwareAlgorithmMethodRequest {
        + SoftwareAlgorithmMethodRequest(data: string, requestId: int)
        + execute() void
    }
    class AlgorithmPipe {
        <<singleton>>
        - activationQueue_: ActivationQueue
        - scheduler_: Scheduler
        - AlgorithmPipe()
        + instance() AlgorithmPipe$
        + handle(data: string, requestId: int) void
        + executeHardware(data: string, requestId: int) void
        + executeSoftware(data: string, requestId: int) void
        + scheduler() Scheduler
    }
    class Scheduler {
        - activationQueue_: ActivationQueue
        - worker_: TaskHandle_t
        - completed_: SemaphoreHandle_t
        - stopped_: bool
        - workerEntry(context: void*) void$
        + Scheduler(activationQueue: ActivationQueue&)
        + ~Scheduler()
        + enqueue(request: unique_ptr~AlgorithmMethodRequest~) void
        + dispatch() void
    }
    class ActivationQueue {
        - requests_: QueueHandle_t
        - mutex_: SemaphoreHandle_t
        - closed_: bool
        - stopSignalSent_: bool
        + ActivationQueue()
        + ~ActivationQueue()
        + enqueue(request: unique_ptr~AlgorithmMethodRequest~) void
        + dequeue() unique_ptr~AlgorithmMethodRequest~
        + isEmpty() bool
        + close() bool
    }

    AlgorithmMethodRequest <|-- HardwareAlgorithmMethodRequest
    AlgorithmMethodRequest <|-- SoftwareAlgorithmMethodRequest
    CommunicationHandler ..> Base64DecoderPipe : forwards request with ID
    Base64DecoderPipe "1" --> "3" Base64DecoderFilter
    Base64DecoderFilter --> AlgorithmPipe : forwards valid decoded data
    AlgorithmPipe --> Scheduler : enqueues requests
    Scheduler --> ActivationQueue : enqueues and retrieves requests
    ActivationQueue *-- AlgorithmMethodRequest : stores requests
    AlgorithmMethodRequest --> ResultPipe : submits completed results
    ResultPipe "1" --> "3" ResultFilter : forwards algorithm results
    ActivationQueue --> ErrorHandler : reports queue errors
    Base64DecoderFilter --> ErrorHandler : reports decoding errors
    ResultFilter --> ErrorHandler : reports invalid results
    HardwareAlgorithmMethodRequest --> ErrorHandler : reports execution errors
    SoftwareAlgorithmMethodRequest --> ErrorHandler : reports execution errors
    ErrorHandler --> CommunicationHandler : sends error response
    ResultFilter ..> CommunicationHandler : sends response

```

```mermaid
---
    title: Asynchronous Design Class Diagram
    config:
        class:
            hideEmptyMembersBox: true
---
classDiagram
    class CommunicationHandler{
        <<singleton>>
        - requestId_: atomic~int~
        - CommunicationHandler()
        - ~CommunicationHandler()
        - getRequestId() int
        - requestTaskEntry(context: void*) void$
        + instance() CommunicationHandler$
        + receiveRequest(data: string): void
        + sendResponse(data: string): void
    }
    class Base64DecoderPipe{
        <<singleton>>
        - filters_: vector~Base64DecoderFilter~
        - nextFilterIndex_: atomic~size_t~
        - Base64DecoderPipe()
        - getFilter(index: size_t) Base64DecoderFilter
        - taskEntry(context: void*) void$
        + instance() Base64DecoderPipe$
        + handle(data: string, requestId: int): void
    }
    class Base64DecoderFilter{
        - maxTextLength_: size_t$
        - maxWordLength_: size_t$
        - maxEncodedLength_: size_t$
        - base64Decode(data: string, decoded: string, requestId: int): bool
        - validate(decodedData: string): bool
        + handle(data: string, requestId: int): void
    }

    class AlgorithmPipe{
        <<singleton>>
        - activationQueue_: ActivationQueue
        - scheduler_: Scheduler
        - AlgorithmPipe()
        + instance() AlgorithmPipe$
        + handle(data: string, requestId: int): void
        + executeHardware(data: string, requestId: int): void
        + executeSoftware(data: string, requestId: int): void
        + scheduler() Scheduler
    }

    class ResultPipe{
        <<singleton>>
        - filters_: vector~ResultFilter~
        - nextFilterIndex_: atomic~size_t~
        - ResultPipe()
        - getFilter(index: size_t) ResultFilter
        - taskEntry(context: void*) void$
        + instance() ResultPipe$
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }

    class ResultFilter{
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }
    class ErrorHandler{
        <<singleton>>
        - ErrorHandler()
        + instance() ErrorHandler$
        + report(error: string): void
    }

    class Scheduler{
        - activationQueue_: ActivationQueue
        - worker_: TaskHandle_t
        - completed_: SemaphoreHandle_t
        - stopped_: bool
        - workerEntry(context: void*) void$
        + Scheduler(activationQueue: ActivationQueue&)
        + ~Scheduler()
        + enqueue(request: unique_ptr~AlgorithmMethodRequest~): void
        + dispatch(): void
    }
    class ActivationQueue{
        - requests_: QueueHandle_t
        - mutex_: SemaphoreHandle_t
        - closed_: bool
        - stopSignalSent_: bool
        + ActivationQueue()
        + ~ActivationQueue()
        + enqueue(request: unique_ptr~AlgorithmMethodRequest~): void
        + dequeue() unique_ptr~AlgorithmMethodRequest~
        + isEmpty() bool
        + close() bool
    }
    class AlgorithmMethodRequest{
        - data_: string
        - requestId_: int
        - executionType_: string
        - executionTime_: double
        # data() string
        # requestId() int
        # executionType() string
        # executionTime() double
        # setExecutionTime(executionTime: double) void
        # getResultPipe() ResultPipe
        + AlgorithmMethodRequest(data: string, requestId: int, executionType: string)
        + ~AlgorithmMethodRequest()
        + execute() void*
    }
    class HardwareAlgorithmMethodRequest{
        + HardwareAlgorithmMethodRequest(data: string, requestId: int)
        + execute() void
    }
    class SoftwareAlgorithmMethodRequest{
        + SoftwareAlgorithmMethodRequest(data: string, requestId: int)
        + execute() void
    }
    AlgorithmMethodRequest <|-- HardwareAlgorithmMethodRequest
    AlgorithmMethodRequest <|-- SoftwareAlgorithmMethodRequest
    CommunicationHandler --> Base64DecoderPipe : forwards request with ID
    Base64DecoderPipe "1" --> "3" Base64DecoderFilter
    Base64DecoderFilter --> AlgorithmPipe : forwards valid decoded data
    AlgorithmPipe *-- ActivationQueue
    AlgorithmPipe *-- Scheduler : owns scheduler and enqueues work
    Scheduler --> ActivationQueue : enqueues and retrieves requests
    ActivationQueue *-- AlgorithmMethodRequest : stores requests
    Scheduler --> AlgorithmMethodRequest : executes requests
    AlgorithmMethodRequest --> ResultPipe : submits completed results
    ResultPipe "1" --> "3" ResultFilter
    ActivationQueue --> ErrorHandler : reports queue errors
    Base64DecoderFilter --> ErrorHandler : reports decoding errors
    ResultFilter --> ErrorHandler : reports invalid results
    HardwareAlgorithmMethodRequest --> ErrorHandler : reports execution errors
    SoftwareAlgorithmMethodRequest --> ErrorHandler : reports execution errors
    ErrorHandler --> CommunicationHandler : sends error response
    ResultFilter ..> CommunicationHandler : sends response

```

```mermaid
---
    title: Asynchronous Design Sequence Diagram
---
sequenceDiagram
    participant Main
    participant CommunicationHandler
    participant Base64DecoderPipe
    participant Base64DecoderFilter
    participant AlgorithmPipe
    participant Scheduler
    participant AlgorithmMethodRequest
    participant ResultPipe
    participant ResultFilter
    participant ErrorHandler

    Main->>Main: start FreeRTOS scheduler
    Main->>CommunicationHandler: receiveRequest(data)
    CommunicationHandler->>CommunicationHandler: assign request ID
    CommunicationHandler->>Base64DecoderPipe: handle(data, requestId)
    Base64DecoderPipe->>Base64DecoderFilter: handle(data, requestId)
    alt Invalid encoded or decoded message
        Base64DecoderFilter->>ErrorHandler: report(error)
        ErrorHandler->>CommunicationHandler: sendResponse(error)
    else Valid message
        Base64DecoderFilter->>AlgorithmPipe: handle(decoded, requestId)
        AlgorithmPipe->>Scheduler: enqueue hardware request(id)
        AlgorithmPipe->>Scheduler: enqueue software request(id)
        Note over Scheduler: One worker executes queued requests serially
        loop Once per hardware/software request
            Scheduler->>AlgorithmMethodRequest: execute()
            alt Execution failed
                AlgorithmMethodRequest->>ErrorHandler: report(id, execution type, error)
                ErrorHandler->>CommunicationHandler: sendResponse(error)
            else Execution succeeded
                AlgorithmMethodRequest->>ResultPipe: handle(result, time, id, type)
                ResultPipe->>ResultFilter: handle(result, time, id, type)
                alt Exactly one nonempty winner
                    ResultFilter->>CommunicationHandler: sendResponse(result)
                else Invalid result
                    ResultFilter->>ErrorHandler: report(id, execution type, error)
                    ErrorHandler->>CommunicationHandler: sendResponse(error)
                end
            end
        end
    end
    Note over ResultFilter,CommunicationHandler: Responses may complete out of request order

```

```mermaid
---
    title: Active Object Class Diagram
    config:
        class:
            hideEmptyMembersBox: true
---

classDiagram
    direction TB
    class AlgorithmPipe{
        <<singleton>>
        - activationQueue_: ActivationQueue
        - scheduler_: Scheduler
        - AlgorithmPipe()
        + instance() AlgorithmPipe$
        + handle(data: string, requestId: int): void
        + executeHardware(data: string, requestId: int): void
        + executeSoftware(data: string, requestId: int): void
        + scheduler() Scheduler
    }

    class ResultPipe{
        <<singleton>>
        - filters_: vector~ResultFilter~
        - nextFilterIndex_: atomic~size_t~
        - ResultPipe()
        - getFilter(index: size_t) ResultFilter
        - taskEntry(context: void*) void$
        + instance() ResultPipe$
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }

    class ResultFilter{
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }

    class Scheduler {
        - activationQueue_: ActivationQueue
        - worker_: TaskHandle_t
        - completed_: SemaphoreHandle_t
        - stopped_: bool
        - workerEntry(context: void*) void$
        + Scheduler(activationQueue: ActivationQueue&)
        + ~Scheduler()
        + enqueue(request: unique_ptr~AlgorithmMethodRequest~): void
        + dispatch(): void
    }

    class ActivationQueue {
        - requests_: QueueHandle_t
        - mutex_: SemaphoreHandle_t
        - closed_: bool
        - stopSignalSent_: bool
        + ActivationQueue()
        + ~ActivationQueue()
        + enqueue(request: unique_ptr~AlgorithmMethodRequest~): void
        + dequeue() unique_ptr~AlgorithmMethodRequest~
        + isEmpty() bool
        + close() bool
    }


    class AlgorithmMethodRequest {
        - data_: string
        - requestId_: int
        - executionType_: string
        - executionTime_: double
        # data() string
        # requestId() int
        # executionType() string
        # executionTime() double
        # setExecutionTime(executionTime: double) void
        # getResultPipe() ResultPipe
        + AlgorithmMethodRequest(data: string, requestId: int, executionType: string)
        + ~AlgorithmMethodRequest()
        + execute() void*
    }

    class SoftwareAlgorithmMethodRequest {
        + SoftwareAlgorithmMethodRequest(data: string, requestId: int)
        + execute() void
    }

    class HardwareAlgorithmMethodRequest {
        + HardwareAlgorithmMethodRequest(data: string, requestId: int)
        + execute() void
    }

    AlgorithmMethodRequest <|-- SoftwareAlgorithmMethodRequest
    AlgorithmMethodRequest <|-- HardwareAlgorithmMethodRequest

    AlgorithmPipe --> AlgorithmMethodRequest : creates requests
    AlgorithmPipe *-- ActivationQueue
    AlgorithmPipe *-- Scheduler
    AlgorithmMethodRequest --> ResultPipe : sends each completion
    ResultPipe "1" --> "3" ResultFilter : invokes
    Scheduler --> ActivationQueue : enqueues and retrieves requests
    Scheduler --> AlgorithmMethodRequest : executes requests
    ActivationQueue *-- AlgorithmMethodRequest : stores
```

```mermaid
sequenceDiagram
    participant AlgorithmPipe
    participant ActivationQueue
    participant Scheduler
    participant AlgorithmMethodRequest
    participant ResultPipe
    participant ResultFilter
    participant CommunicationHandler

    AlgorithmPipe->>Scheduler: enqueue hardware and software requests with ID
    AlgorithmPipe-->>AlgorithmPipe: return without waiting
    Note over Scheduler: Worker task drains the activation queue serially
    Scheduler->>ActivationQueue: dequeue next request
    ActivationQueue-->>Scheduler: request
    Scheduler->>AlgorithmMethodRequest: execute()
    AlgorithmMethodRequest->>ResultPipe: handle(result, time, request ID, type)
    ResultPipe->>ResultFilter: handle(result, time, request ID, type)
    ResultFilter->>CommunicationHandler: send formatted response
```
