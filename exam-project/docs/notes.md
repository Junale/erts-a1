TODO:
Drafts
Concept
Methodology
Write Report Structure
Report introduction draft
Requirement Specification
Architecture
Design
Implementation of HLS ip core with testbench
Implementation of system using Software
Implementation of system using HLS ip core
Test / comparison
Write Report
Results
Discussion
Conclusion

The Enigma 2.0: Secret message decoding
Concept
The PC reads a text file, encodes its contents as Base64, and sends the encoded data to a ZYBO board over UART.
The board receives and decodes the text, then processes the same decoded input using two word-counting implementations:
A software MapReduce implementation running on the Zynq XC7Z010 processor.
A hardware-accelerated MapReduce implementation running on a synthesized IP core.
Each implementation counts the words and determines the most frequent word and its count.
The board measures the MapReduce processing time for each implementation, excluding UART transfer and Base64 decoding so the two computation times can be compared fairly.
The board sends each result to the PC over UART, including the implementation name, most frequent word, its count, and elapsed processing time.
The processing follows a pipe-and-filter structure: receive data, decode it, perform MapReduce, select the most frequent word, format the result, and transmit it. The MapReduce stage has software and hardware alternatives.
The project will compare the implementations' performance.
Methodology
Project phases:
Intro (pre methodology section)(Do not include in actual methodology section in report)
Methodology specification (Do not include in actual methodology section in report)
Project specification
Requirement specification
Architecture
Design
Implementation
Discussion
tool: mermaid
modeling language: UML
Problem specification:
domain model
requirement:
use case diagram
architecture:
software: component, activity
hardware: Deployment diagram, Deployment (alternate architecture)
design:
structural: class diagram
interaction: sequence diagram for class interface
behavioral: flowchart for complex and important functions/methods

For the algorith, draw inspo from https://www.geeksforgeeks.org/dsa/frequent-word-array-strings/ and it should not necessarily be mapreduce
Report structure
Introduction
Project specification
Requirement specification
Methodology
Process
Architecture (And alternate architecture)
Design
Implementation
HLS IP core
System using only software
System using HLS IP core
Test
Results
Performance results using only software
Performance results using HLS IP core
Comparison
Discussion
Strengths and weaknesses
Future work
Conclusion
What was the purpose?
How did we do it?
What did we find?
Introduction
Description:
In a fictional but violent conflict between two countries, a spy network exchanges Base64-encoded text messages. Each message contains a SecretCode hidden in plain sight: the most frequently occurring word in the decoded text. Recovering the SecretCode requires Base64 decoding the message and finding the most frequent word.

Project specification:

The challenge is to recover the SecretCode quickly and correctly. This project investigates whether a hardware-accelerated MapReduce implementation on a ZYBO board can reduce word-count processing time compared with a software implementation on the same board. A PC sends encoded messages to the ZYBO board, which returns the SecretCode.

Domain model:

Requirement Specification
Actors:
Secret Agent

Functional
UC1: Extract SecretCode
Non-functional
HW/SW co-design: The system shall include processor-based software and a hardware-accelerated MapReduce IP core on the ZYBO board.
Performance: The hardware-accelerated implementation shall achieve lower processing time than the software implementation on an agreed benchmark collection of text.
Correctness: Both implementations shall produce the expected SecretCode and occurrence count for the same input.
Consistent word handling: Both implementations shall use identical rules for case, punctuation, word boundaries, and ties.
Comparable measurements: Timing shall exclude UART transfer and Base64 decoding. Hardware timing shall include the data transfers needed to use the accelerator.

UC1: Extract SecretCode

Goal
Find the SecretCode in a Base64-encoded message and compare software and hardware-accelerated processing times.
Initialization
The Secret Agent requests processing of a secret message from the PC.
Actors
Secret Agent
Concurrent activations
Single; one message is processed at a time.
Precondition
The system is started, the ZYBO board is connected to the PC over UART and a secret message exists on the PC.
State after success
The PC has received the SecretCode, its occurrence count, and processing time for each implementation.
State after error
The user is informed of the failure. No incomplete or invalid result is presented as successful, and the system is ready for another request.
Main scenario
The user enters a secret message (Base64-encoded).
The PC sends the message to the ZYBO board over UART.
The board receives the message and decodes it into text.
The board runs the software MapReduce implementation, identifies the most frequent word and its count, and measures processing time.
The board processes the same decoded text using the hardware-accelerated implementation and records the corresponding result and processing time.
The board returns both results to the PC over UART.
The PC displays the SecretCode, occurrence count, and processing time for each implementation.
Alternative scenarios
2a. File cannot be read: The PC reports the error and does not send a message.

2a/6a. Communication fails: The PC reports the transfer failure.

3a. Message is invalid Base64: The board rejects the message and returns an error.

3b. Decoded text contains no words: The board returns an error indicating that no SecretCode can be determined.

Implementation:

Vivado:
First the hls was made along with the test bench and both were added to a hls project in vivado hls and the synthesis was run resulting in the following:
Afterwards the ip core was exported and imported in a vivdao project. Here it was connected to the processor and the out put rerouted into the processor again. this results in the following block diagram design:

Then a HDL Wrapper was created to wrap the block diagram and the bitstream was generated.
Then the hardware was exported and the project was setup in the sdk and connected to the zybo using a serial connection. This allowed to run the program with a couple of different strings to see if it was working as expected:

TODO:

- [ ] Write the discussion around actual findings, limitations and trade-offs.
      Critical

- [ ] Add a requirements assessment showing met, partially met and unverified requirements.
      Critical

- [ ] Add academic references for methodology and architectural design.
      Critical

- [ ] Explain HLS simulation and verification, including the actual test cases and results.
      Critical

- [ ] Discuss why measured hardware execution is slower and qualify the clock-normalized estimates.
      Critical

- [ ] Clarify the Two-Part Architecture Model and abstract OS package requirements.
      Important

- [ ] Proofread language, terminology, figures and table references.
      Final polish
