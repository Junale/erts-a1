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

    Base64Decoder --> ErrorHandler : sends error to
    ResultFilter --> ErrorHandler : sends error to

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
        + handleResponses(): void
        + sendResponse(data: string): void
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
    Base64DecoderFilter "*" --> "1" ErrorHandler
    ResultFilter "*" --> "1" ErrorHandler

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
        + handleResponses()
        + sendResponse(data: string): void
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
            Base64DecoderFilter->>AlgorithmPipe: handle(data)
            AlgorithmPipe->>ResultFilter: handle(data)
            ResultFilter-->>CommunicationHandler: sendResponse(data)

            alt Error Occurs in Base64DecoderFilter
                Base64DecoderFilter->>ErrorHandler: report(error)
                ErrorHandler-->>CommunicationHandler: sendResponse(error)
            end
            alt Error Occurs in ResultFilter
                ResultFilter->>ErrorHandler: report(error)
                ErrorHandler-->>CommunicationHandler: sendResponse(error)
            end
        end
    and Response worker
        loop
            CommunicationHandler->>CommunicationHandler: dequeue(responseQueue)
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
        + enqueue(request: AlgorithmMethodRequest): void
        + dispatch(): void
    }

    class ActivationQueue {
        - requests: Queue~AlgorithmMethodRequest~
        + enqueue(request: AlgorithmMethodRequest): void
        + dequeue(): AlgorithmMethodRequest
        + isEmpty(): bool
    }


    class AlgorithmMethodRequest {
        - string: data
        - future: Future~List~string~~
        + execute(): void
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
    AlgorithmPipe --> ActivationQueue : submits requests

    Scheduler --> ActivationQueue : retrieves requests
    Scheduler --> AlgorithmMethodRequest : executes requests

    ActivationQueue o-- AlgorithmMethodRequest : stores
```

```mermaid
sequenceDiagram
    participant AlgorithmPipe
    participant Future
    participant ActivationQueue
    participant Scheduler
    participant AlgorithmMethodRequest

    AlgorithmPipe->>+Future: construct()
    Future-->>-AlgorithmPipe: future
    AlgorithmPipe->>+AlgorithmMethodRequest: construct(future, data)
    AlgorithmMethodRequest-->>-AlgorithmPipe: request
    AlgorithmPipe->>+ActivationQueue: enqueue(request)
    ActivationQueue-->>-AlgorithmPipe:
    AlgorithmPipe->>+Future: get()
    Scheduler->>+ActivationQueue: dequeue()
    ActivationQueue-->>-Scheduler: request
    Scheduler->>+AlgorithmMethodRequest: execute()
    AlgorithmMethodRequest->>+Future: setResult(List<string>)
    Future-->>-AlgorithmMethodRequest: 
    AlgorithmMethodRequest-->>-Scheduler: 
    Future-->>-AlgorithmPipe: List<string>    
```
