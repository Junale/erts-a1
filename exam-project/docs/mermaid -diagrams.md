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
    title: Architecture Structural Component Diagram
    config:
        class:
            hideEmptyMembersBox: true
---
classDiagram
    class CommunicationHandler
    class Base64Decoder
    class SecretAlgorithm
    class ResultFilter
    class ErrorHandler

    CommunicationHandler --> Base64Decoder : sends base64 encoded data to
    Base64Decoder --> SecretAlgorithm : sends decoded data to
    SecretAlgorithm --> ResultFilter : sends most frequent word(s) to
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
        - responseQueue: Queue~String~
        + handleRequests(): void
        + handleRequest(data: string): void
        + handleResponses(): void
        + sendResponse(data: string): void
        + takeResponse(): string
    }
    class ErrorHandler {
        <<singleton>>
        + report(error: string): void
    }
    class Base64DecoderFilter{
        - base64Decode(data: string): string
        - validate(decodedData: string): bool
        + handle(data: string): void
    }
    class ResultFilter{
        - validate(data: list~string~): bool
        + handle(data: list~string~): void
    }

    ErrorHandler --> CommunicationHandler
    CommunicationHandler --> ErrorHandler : reports request exceptions
    Base64DecoderFilter ..> CommunicationHandler : validation exception through pipeline
    ResultFilter ..> CommunicationHandler : validation exception through pipeline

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
        - responseQueue: Queue~String~
        + handleRequests()
        + handleRequest(data: string): void
        + handleResponses()
        + sendResponse(data: string): void
        + takeResponse(): string
    }
    class Base64DecoderPipe{
        <<singleton>>
        - filters: Base64DecoderFilter[]
        + handle(data: string): void
        - getFilter(): Base64DecoderFilter
    }
    class Base64DecoderFilter{
        - base64Decode(data: string): string
        - validate(decodedData: string): bool
        + handle(data: string): void
    }

    class AlgorithmPipe{
        <<singleton>>
        - filters: ResultFilter[]
        - getFilter(): ResultFilter
        - activationQueue: ActivationQueue
        + handle(data: string): void
        + executeHardware(data: string): Future~List~string~~
        + executeSoftware(data: string): Future~List~string~~
    }

    class ResultFilter{
        - validate(data: list~string~): bool
        + handle(data: list~string~): void
    }

    CommunicationHandler --> Base64DecoderPipe
    Base64DecoderPipe "1" --> "*" Base64DecoderFilter
    Base64DecoderFilter "*" --> "1" AlgorithmPipe
    AlgorithmPipe "1" --> "*" ResultFilter
    ResultFilter --> CommunicationHandler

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
    participant ResultFilter
    participant ErrorHandler

    Main->>CommunicationHandler: run()
    Note over CommunicationHandler: Starts request and response workers

    par Request worker
        loop
            CommunicationHandler->>Base64DecoderPipe: handle(data)
            Base64DecoderPipe->>Base64DecoderFilter: handle(data)
            alt Invalid encoded or decoded message
                Base64DecoderFilter-->>Base64DecoderPipe: throw validation error
                Base64DecoderPipe-->>CommunicationHandler: propagate validation error
                CommunicationHandler->>ErrorHandler: report(error)
                ErrorHandler-->>CommunicationHandler: sendResponse(error)
            else Valid message
                Base64DecoderFilter->>AlgorithmPipe: handle(data)
                AlgorithmPipe->>ResultFilter: handle(data)
                alt Exactly one nonempty winner
                    ResultFilter-->>CommunicationHandler: sendResponse(word)
                else Invalid result
                    ResultFilter-->>AlgorithmPipe: throw validation error
                    AlgorithmPipe-->>Base64DecoderFilter: propagate validation error
                    Base64DecoderFilter-->>Base64DecoderPipe: propagate validation error
                    Base64DecoderPipe-->>CommunicationHandler: propagate validation error
                    CommunicationHandler->>ErrorHandler: report(error)
                    ErrorHandler-->>CommunicationHandler: sendResponse(error)
                end
            end
        end
    and Response worker
        loop
            CommunicationHandler->>CommunicationHandler: takeResponse()
            CommunicationHandler->>CommunicationHandler: output response
        end
    end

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
        - filters: ResultFilter[]
        - getFilter(): ResultFilter
        - activationQueue: ActivationQueue
        + handle(data: string): void
        + executeHardware(data: string): Future~List~string~~
        + executeSoftware(data: string): Future~List~string~~
    }

    class Scheduler {
        - activationQueue: ActivationQueue
        - worker: Thread
        + enqueue(request: AlgorithmMethodRequest): void
        + dispatch(): void
    }

    class ActivationQueue {
        - requests: Queue~AlgorithmMethodRequest~
        + enqueue(request: AlgorithmMethodRequest): void
        + dequeue(): AlgorithmMethodRequest
        + isEmpty(): bool
        + close(): void
    }


    class AlgorithmMethodRequest {
        - string: data
        - promise: Promise~List~string~~
        + execute(): void
        + setException(error): void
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
    Scheduler --> ActivationQueue : enqueues requests

    Scheduler --> ActivationQueue : retrieves requests
    Scheduler --> AlgorithmMethodRequest : executes requests

    ActivationQueue o-- AlgorithmMethodRequest : stores
```

```mermaid
sequenceDiagram
    participant AlgorithmPipe
    participant Future
    participant Promise
    participant ActivationQueue
    participant Scheduler
    participant AlgorithmMethodRequest

    AlgorithmPipe->>Promise: construct()
    AlgorithmPipe->>Promise: get_future()
    Promise-->>AlgorithmPipe: future
    AlgorithmPipe->>+AlgorithmMethodRequest: construct(data, move(promise))
    AlgorithmMethodRequest-->>-AlgorithmPipe: request
    AlgorithmPipe->>Scheduler: enqueue(request)
    Scheduler->>ActivationQueue: enqueue(request)
    Note over Scheduler: dispatch() runs on its worker thread
    AlgorithmPipe->>+Future: get()
    Scheduler->>+ActivationQueue: dequeue()
    ActivationQueue-->>-Scheduler: request
    Scheduler->>+AlgorithmMethodRequest: execute()
    AlgorithmMethodRequest->>Promise: set_value(List<string>)
    Note over Scheduler,Promise: Execution exceptions fulfil the promise with set_exception()
    AlgorithmMethodRequest-->>-Scheduler: 
    Future-->>-AlgorithmPipe: List<string>    
```
