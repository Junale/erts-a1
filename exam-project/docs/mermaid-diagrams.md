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
        + handle(data: string, requestId: int): void
    }
    class ResultFilter{
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }
    class ResultPipe

    class AlgorithmMethodRequest{
        # requestId: int
        # executionType: string
        # getResultPipe(): ResultPipe
    }
    CommunicationHandler ..> Base64DecoderPipe : forwards request with ID
    Base64DecoderPipe --> Base64DecoderFilter
    ResultPipe --> ResultFilter : forwards algorithm results
    AlgorithmMethodRequest --> ResultPipe : sends completed results
    CommunicationHandler --> ErrorHandler : reports pipeline exceptions
    Base64DecoderFilter --> ErrorHandler : reports decode/pipeline errors
    ResultFilter --> ErrorHandler : reports invalid results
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
        + receiveRequest(data: string): void
        + sendResponse(data: string): void
    }
    class Base64DecoderPipe{
        <<singleton>>
        - filters: Base64DecoderFilter[]
        + handle(data: string, requestId: int): void
        - getFilter(): Base64DecoderFilter
    }
    class Base64DecoderFilter{
        - base64Decode(data: string, decodedData: string): bool
        - validate(decodedData: string): bool
        + handle(data: string, requestId: int): void
    }

    class AlgorithmPipe{
        <<singleton>>
        - activationQueue: ActivationQueue
        + handle(data: string, requestId: int): void
        + executeHardware(data: string, requestId: int): void
        + executeSoftware(data: string, requestId: int): void
    }

    class ResultPipe{
        <<singleton>>
        - filters: ResultFilter[]
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
        - getFilter(): ResultFilter
    }

    class ResultFilter{
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
    }

    class Scheduler{
        + enqueue(request: AlgorithmMethodRequest): void
        + dispatch(): void
    }
    class AlgorithmMethodRequest{
        # requestId: int
        # executionType: string
        # getResultPipe(): ResultPipe
        + execute(): void
    }

    CommunicationHandler --> Base64DecoderPipe : forwards request with ID
    Base64DecoderPipe "1" --> "*" Base64DecoderFilter
    Base64DecoderFilter "*" --> "1" AlgorithmPipe
    AlgorithmPipe --> Scheduler : enqueues work and returns
    AlgorithmMethodRequest --> ResultPipe : submits completed result
    ResultPipe "1" --> "*" ResultFilter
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
        - activationQueue: ActivationQueue
        + handle(data: string, requestId: int): void
        + executeHardware(data: string, requestId: int): void
        + executeSoftware(data: string, requestId: int): void
    }

    class ResultPipe{
        <<singleton>>
        - filters: ResultFilter[]
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
        - getFilter(): ResultFilter
    }

    class ResultFilter{
        + handle(data: list~string~, executionTime: double, requestId: int, executionType: string): void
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
        + close(): bool
    }


    class AlgorithmMethodRequest {
        - string: data
        - requestId: int
        - executionType: string
        - executionTime: double
        + execute(): void
        + getResultPipe(): ResultPipe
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
    AlgorithmPipe --> Scheduler : returns without awaiting results
    AlgorithmMethodRequest --> ResultPipe : sends each completion
    ResultPipe --> ResultFilter : invokes
    Scheduler --> ActivationQueue : enqueues requests

    Scheduler --> ActivationQueue : retrieves requests
    Scheduler --> AlgorithmMethodRequest : executes requests

    ActivationQueue o-- AlgorithmMethodRequest : stores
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
