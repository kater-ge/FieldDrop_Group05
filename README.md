# FieldDrop — CPSC 3780 Group Project

FieldDrop is a UDP file-transfer application developed for CPSC 3780 project 1.

The project implements a sender, receiver, packet serialization and parsing, CRC-32 error detection, acknowledgments, and retransmission handling.

## 1. Requirements

- Linux environment
- C++17-compatible compiler (`g++`)
- GNU Make
- GoogleTest (for unit tests)
- Kathará (lab testing)

The sender and receiver use POSIX socket interfaces and are intended to run on Linux.

## 2. Building the Project

From the project root directory:

```sh
make
```

This creates:

- `fielddrop-send` — UDP file sender
- `fielddrop-recv` — UDP file receiver

To remove compiled executables:

```sh
make clean
```

The Makefile compiles the sender and receiver together with `source/fielddrop_packet.cpp` using C++17. The Makefile also links zlib, although the packet CRC-32 calculation is implemented directly in `fielddrop_packet.cpp`.

## 3. Running FieldDrop

Open two terminals.

### Terminal 1 — Receiver

Start the receiver first:

```sh
./fielddrop-recv received.bin 9000
```

The receiver listens on UDP port 9000 and writes the completed transfer to `received.bin`.

The destination output file must not already exist.

### Terminal 2 — Sender

Send a file to the receiver:

```sh
./fielddrop-send input.bin 127.0.0.1 9000
```

The sender takes three arguments:

```text
fielddrop-send INPUT_FILE RECEIVER_HOST RECEIVER_PORT
```

The receiver takes two arguments:

```text
fielddrop-recv OUTPUT_FILE LISTEN_PORT
```

The maximum supported input file size is 262,144 bytes.

### Verifying a Transfer

After a successful transfer, compare the original and received files:

```sh
sha256sum input.bin received.bin
```

Both SHA-256 hashes should match.

Alternatively:

```sh
cmp input.bin received.bin
```

A successful `cmp` produces no output and returns exit status 0.

## 4. Protocol Implementation

The packet protocol is implemented in:

- `source/fielddrop_packet.hpp`
- `source/fielddrop_packet.cpp`

The sender and receiver are implemented in:

- `source/sender.cpp`
- `source/receiver.cpp`

### Packet Format

FieldDrop uses a 20-byte header containing:

| Field | Size |
|---|---|
| Magic | 2 bytes |
| Version | 1 byte |
| Type | 1 byte |
| Session ID | 4 bytes |
| Sequence number | 4 bytes |
| Payload length | 2 bytes |
| Reserved | 2 bytes |
| CRC-32 | 4 bytes |

Multibyte values are encoded in network byte order.

The maximum DATA payload is 512 bytes.

### Packet Types

- `HELLO` — Starts a transfer and advertises the file size.
- `DATA` — Carries file data.
- `ACK` — Acknowledges accepted packets.
- `FIN` — Signals that the sender has completed transmission.
- `FIN_ACK` — Acknowledges transfer completion.

### CRC-32

FieldDrop uses CRC-32 to detect packet corruption. The implementation uses the reflected polynomial 0xEDB88320, an initial value of 0xFFFFFFFF, and a final XOR with 0xFFFFFFFF. CRC-32 is calculated directly in source/fielddrop_packet.cpp rather than by calling the zlib CRC function.

Packet encoding computes the checksum over the specified header fields and payload. Packet decoding validates the received checksum before accepting a packet.

Malformed packets, unsupported packet types, incorrect lengths, invalid sequence numbers, and corrupted data are rejected.

### Reliability

The application uses stop-and-wait reliability with packet acknowledgments and retransmissions.

Protocol constants include:

- Sender acknowledgment timeout: 500 milliseconds
- Maximum transmissions per packet: 10
- Receiver inactivity timeout: 15 seconds
- Receiver FIN response period: 6 seconds

The exact behavior under faults is verified using the course testing tools.
### Receiver Implementation
- Handles HELLO, DATA and FIN packets.
- Tracks session ID, endpoint and sequence numbers.
- Prevents duplicate DATA from being written twice.
- Ignores invalid packets and early FIN.
- Protects existing files and removes incomplete transfers.

## 5. Testing

### Packet Unit Tests

Unit tests are provided in:

- `tests/test_packet.cpp`
- `tests/test_crc32.cpp`

Existing test evidence:

- `evidence/packet_gtest_results.txt`
- `evidence/crc32_gtest_results.txt`

Previous test executions recorded:

- 39 packet tests passed
- 12 CRC-32 tests passed

These tests cover packet encoding, decoding, CRC-32 computation, malformed packets, payload boundaries, and protocol validation.

### Published Packet Vectors

The project includes reproducible verification of the five published packet examples.

Files:

- `tests/verify_packet_vectors.cpp`
- `tests/PACKET_VECTOR_REPRODUCTION.md`
- `evidence/packet_vectors_actual.txt`

The verification program checks the serialized packet bytes and decoding round trips.

### Local Transfer Tests

Local tests have demonstrated successful transfers for:

- Empty files
- Three-byte files
- 256-byte binary files
- 8 KiB binary files
- 262,144-byte files

These local results are separate from the official course-tool results.

### Official Course Tests

The final submission will include the required course-tool test evidence, including fault cases and reference-peer interoperability.

Testing evidence is stored under `tests/` and `evidence/`.

Only completed, verified tests will be reported as passing.

#### Receiver Testing
Tested using the official reference sender in Kathará.

| Case | Test | Result |
|------|------|---------|
| 11 | Duplicate DATA | PASS |
| 12 | Wrong session ID | PASS |
| 13 | Wrong endpoint | PASS |
| 14 | Early FIN | PASS |
| 16 | Existing output | PASS |
| 17 | Permanent packet loss | PASS |
| 18 | Invalid version | PASS |
All 7 tests passed. SHA-256 hashes matched for successful transfers.

## 6. Kathará Network Testing

The `kathara/` directory contains the provided two-device laboratory topology and supporting scripts.

The project must be tested between `pc1` and `pc2` in the course Linux environment.

The final evidence will document:

- Network setup and transfer commands
- Sender and receiver results
- SHA-256 verification
- Any observed errors or limitations

The Kathará demonstration must use the same submitted implementation.

## 7. Field Trial

The `field-trial/` directory contains the field-trial records.

The field trial evaluates the implementation under controlled network faults, including measurements before and after an implementation change.

Completed results and observations will be included in the final report.

## 8. Project Directories

```text
source/       Sender, receiver, and packet implementation
tests/        Unit tests, protocol verification, and test results
evidence/     Test output, packet vectors, logs, and traces
field-trial/  Field-trial measurements
kathara/      Provided practice network and scripts
```

Additional project documentation:

- `ACKNOWLEDGMENTS.md` — Outside assistance and resources
- `CONTRIBUTIONS.md` — Individual group member contributions
- `report.pdf` — Final technical report

## 9. Final Submission and Demonstration

The final submission uses the required `FieldDrop_Group05.zip` filename and top-level folder structure with our assigned group number.

The submitted archive includes the required source files, Makefile, documentation, evidence, field-trial records, and final report.

The final ZIP is not larger than 25 MiB.

We have verified that the archive can be extracted, compiled, and used for a successful file transfer on a clean course Linux workstation.

We preserved an identical copy of the submitted ZIP for the live workstation demonstration.

See `kathara/README.md` and `STATION_READINESS.md` in the development repository for workstation preparation instructions.

## 10. Known Limitations and Remaining Verification

The implementation supports a maximum file size of 256 KiB and is designed for the Linux course environment.

