# Contributions

## Kater Ge — Packet Protocol, CRC-32, and Integration

**Design and implementation**
- Designed and implemented packet serialization and parsing in `source/fielddrop_packet.hpp` and `source/fielddrop_packet.cpp`.
- Implemented CRC-32 checksum generation and verification using zlib.
- Implemented packet validation, including header fields, payload lengths, sequence numbers, session-related fields, and packet-type constraints.
- Integrated the shared packet implementation into the sender and receiver build through the Makefile.

**Testing and verification**
- Developed and ran 39 packet-protocol GoogleTests and 12 CRC-32 GoogleTests.
- Created reproducible checks for the five published packet vectors.
- Recorded packet-test results, CRC-32 results, and encoded-byte evidence.
- Assisted with debugging and integration of the packet protocol.

**Documentation**
- Updated `README.md` with build instructions, protocol details, testing information, and submission requirements.
- Prepared packet-protocol evidence and verification documentation.
- Contributing to the final technical report and submission preparation.

## Parth Patel — Sender Implementation

**Design and Implementation**
- Implemented the UDP sender in `source/sender.cpp`, including command-line input validation, file loading, session ID generation, and HELLO/DATA/FIN transmission.
- Implemented stop-and-wait reliability with sequence-number tracking, acknowledgment validation, retransmissions, and a maximum of ten transmission attempts.
- Improved acknowledgment timeout handling by implementing a fixed 500 ms deadline using `std::chrono::steady_clock` and `poll()`.
- Implemented checks for acknowledgment packet type, session ID, sequence number, source IP address, and UDP port.

**Testing and Verification**
- Completed eight assigned sender test cases using the instructor-provided course tools.
- Completed two interoperability tests against the instructor's reference receiver.
- Verified maximum-size file transfers, packet-loss recovery, corrupted-packet handling, oversized input rejection, and permanent-loss termination.
- Verified successful file transfers using SHA-256 comparisons and recorded supporting test logs.
- The updated sender implementation subsequently passed all 18 official course-tool tests.

**Documentation**
- Prepared the sender implementation explanation, design rationale, and sender state diagrams.
- Documented sender testing results in `tests/sender-test-results.md` and collected supporting evidence in `evidence/sender-tests/`.

## Abdullahi Mohamud Abdulle — Receiver Implementation

**Design and implementation**
- Implemented the UDP receiver in `source/receiver.cpp`.
- Developed receiver-side packet processing, file writing, acknowledgment generation, and transfer completion.

**Testing and documentation**
- Tested the receiver locally and in Kathará.
- Passed official cases 11–14 and 16–18 using the reference sender.
- Verified SHA-256 hashes and saved test evidence.
- Updated README.md with receiver implementation and test results.

## Shared Group Work
