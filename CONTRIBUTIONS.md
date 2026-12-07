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

**Design and implementation**
- Implemented the UDP sender in `source/sender.cpp`.
- Developed sender-side packet transmission, acknowledgment processing, and retransmission handling.

**Testing and documentation**
- [Add verified sender tests, reference-peer testing, and debugging performed.]
- [Add sender state diagram and final report contributions.]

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
