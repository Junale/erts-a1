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
        + receiveRequest(data: string): void
        + sendResponse(data: string): void
    }
    class ErrorHandler {
        <<singleton>>
        + report(error: string): void
    }
    class Base64DecoderPipe
    class Base64DecoderFilter{
        - base64Decode(data: string, decodedData: string): bool
        - validate(decodedData: string): bool
        + handle(data: string): void
    }
    class ResultFilter{
        + handle(hardwareData: list~string~, hardwareExecutionTime: double, softwareData: list~string~, softwareExecutionTime: double): void
    }
    class ResultPipe

    class AlgorithmPipe
    CommunicationHandler ..> Base64DecoderPipe : starts request task
    Base64DecoderPipe --> Base64DecoderFilter
    ResultPipe --> ResultFilter : forwards algorithm results
    AlgorithmPipe --> ResultPipe : sends completed results
    CommunicationHandler --> ErrorHandler : reports pipeline exceptions
    Base64DecoderFilter --> ErrorHandler : reports decode/pipeline errors
    ResultFilter --> ErrorHandler : reports invalid results
    ErrorHandler --> CommunicationHandler : sends error response
    ResultFilter ..> CommunicationHandler : result task sends response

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
        + receiveRequest(data: string): void
        + sendResponse(data: string): void
    }
    class Base64DecoderPipe{
        <<singleton>>
        - filters: Base64DecoderFilter[]
        + handle(data: string): void
        - getFilter(): Base64DecoderFilter
    }
    class Base64DecoderFilter{
        - base64Decode(data: string, decodedData: string): bool
        - validate(decodedData: string): bool
        + handle(data: string): void
    }

    class AlgorithmPipe{
        <<singleton>>
        - activationQueue: ActivationQueue
        + handle(data: string): void
        + executeHardware(data: string): AlgorithmResult
        + executeSoftware(data: string): AlgorithmResult
    }

    class ResultPipe{
        <<singleton>>
        - filters: ResultFilter[]
        + handle(hardwareData: list~string~, hardwareExecutionTime: double, softwareData: list~string~, softwareExecutionTime: double): void
        - getFilter(): ResultFilter
    }

    class ResultFilter{
        + handle(hardwareData: list~string~, hardwareExecutionTime: double, softwareData: list~string~, softwareExecutionTime: double): void
    }

    class Scheduler{
        + enqueue(request: AlgorithmMethodRequest): void
        + dispatch(): void
    }

    CommunicationHandler ..> Base64DecoderPipe : starts a pipeline task
    Base64DecoderPipe "1" --> "*" Base64DecoderFilter
    Base64DecoderFilter "*" --> "1" AlgorithmPipe
    AlgorithmPipe --> ResultPipe : passes completed results
    ResultPipe "1" --> "*" ResultFilter
    AlgorithmPipe --> Scheduler : enqueues work and waits for results
    ResultFilter ..> CommunicationHandler : result task sends response

```

```mermaid
---
    title: Asynchronous Design Sequence Diagram
---
sequenceDiagram
    participant Main
    participant ProducerTask
    participant CommunicationHandler
    participant Transport
    participant PipelineTask
    participant Base64DecoderPipe
    participant Base64DecoderFilter
    participant AlgorithmPipe
    participant Scheduler
    participant ResultPipe
    participant ResultFilter
    participant ResultTask
    participant ErrorHandler

    Main->>Main: create producer task and start FreeRTOS scheduler
    ProducerTask->>CommunicationHandler: receiveRequest(data)
    CommunicationHandler->>PipelineTask: create task with request
    CommunicationHandler-->>ProducerTask: return immediately
    PipelineTask->>Base64DecoderPipe: handle(data)
    Base64DecoderPipe->>Base64DecoderFilter: handle(data)
    alt Invalid encoded or decoded message
        Base64DecoderFilter->>ErrorHandler: report(error)
        ErrorHandler->>CommunicationHandler: sendResponse(error)
    else Valid message
        Base64DecoderFilter->>AlgorithmPipe: handle(decoded)
        AlgorithmPipe->>Scheduler: enqueue hardware and software requests
        Note over Scheduler: Active object executes queued work serially
        Scheduler-->>AlgorithmPipe: publish results
        Note over AlgorithmPipe: Waits for both results before continuing
        AlgorithmPipe->>ResultPipe: handle(results)
        ResultPipe->>ResultFilter: handle(results)
        ResultFilter->>ResultTask: create task with copied results
        alt Exactly one nonempty winner
            ResultTask->>CommunicationHandler: sendResponse(result)
        else Invalid result
            ResultTask->>ErrorHandler: report(error)
            ErrorHandler->>CommunicationHandler: sendResponse(error)
        end
    end
    CommunicationHandler->>Transport: write response
    Note over ResultTask,Transport: Responses may complete out of request order

```

```mermaid
---
    title: Synchronous Design Class Diagram
    config:
        class:
            hideEmptyMembersBox: true
---

classDiagram
    direction TB
    class AlgorithmPipe{
        <<singleton>>
        - resultPipe: ResultPipe
        - activationQueue: ActivationQueue
        + handle(data: string): void
        + executeHardware(data: string): AlgorithmResult
        + executeSoftware(data: string): AlgorithmResult
    }

    class ResultPipe{
        <<singleton>>
        - filters: ResultFilter[]
        + handle(hardwareData: list~string~, hardwareExecutionTime: double, softwareData: list~string~, softwareExecutionTime: double): void
        - getFilter(): ResultFilter
    }

    class ResultFilter{
        + handle(hardwareData: list~string~, hardwareExecutionTime: double, softwareData: list~string~, softwareExecutionTime: double): void
    }

    class Scheduler {
        - activationQueue: ActivationQueue
        - worker: TaskHandle
        - completed: Semaphore
        + enqueue(request: AlgorithmMethodRequest): void
        + shutdown(): void
        + dispatch(): void
    }

    class ActivationQueue {
        - requests: FreeRTOS Queue
        - mutex: FreeRTOS Mutex
        + enqueue(request: AlgorithmMethodRequest): void
        + dequeue(): AlgorithmMethodRequest
        + isEmpty(): bool
        + close(): void
    }


    class AlgorithmMethodRequest {
        - string: data
        - result: AlgorithmResult State
        + execute(): void
        + setException(error): void
    }

    class AlgorithmResult {
        - ready: Binary Semaphore
        - value: List~string~
        - error: string
        + get(): List~string~
    }

    class SoftwareAlgorithmMethodRequest {
        +execute(): void
    }

    class HardwareAlgorithmMethodRequest {
        +execute(): void
    }
 
    AlgorithmMethodRequest <|-- SoftwareAlgorithmMethodRequest
    AlgorithmMethodRequest <|-- HardwareAlgorithmMethodRequest

    AlgorithmPipe --> AlgorithmMethodRequest : creates requests
    AlgorithmPipe --> Scheduler : submits requests
    AlgorithmPipe --> ResultPipe : passes completed results
    ResultPipe --> ResultFilter : invokes
    Scheduler --> ActivationQueue : enqueues requests

    Scheduler --> ActivationQueue : retrieves requests
    Scheduler --> AlgorithmMethodRequest : executes requests

    ActivationQueue o-- AlgorithmMethodRequest : stores
```

```mermaid
sequenceDiagram
    participant AlgorithmPipe
    participant AlgorithmResult
    participant ActivationQueue
    participant Scheduler
    participant AlgorithmMethodRequest

    AlgorithmPipe->>AlgorithmResult: construct()
    AlgorithmPipe->>+AlgorithmMethodRequest: construct(data, result)
    AlgorithmMethodRequest-->>-AlgorithmPipe: request
    AlgorithmPipe->>Scheduler: enqueue(request)
    Scheduler->>ActivationQueue: enqueue(request)
    Note over Scheduler: dispatch() runs in a FreeRTOS task
    AlgorithmPipe->>+AlgorithmResult: get()
    Scheduler->>+ActivationQueue: dequeue()
    ActivationQueue-->>-Scheduler: request
    Scheduler->>+AlgorithmMethodRequest: execute()
    AlgorithmMethodRequest->>AlgorithmResult: publish value or error
    Note over Scheduler,AlgorithmResult: Binary semaphore releases the waiting caller
    AlgorithmMethodRequest-->>-Scheduler: 
    AlgorithmResult-->>-AlgorithmPipe: List<string> or error
```
