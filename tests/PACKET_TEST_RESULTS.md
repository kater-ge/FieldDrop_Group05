# FieldDrop — Packet Protocol Test Results

## 1. Components Tested

- `calculateCRC32()`
- `encodePacket()`
- `decodePacket()`
- `validatePacket()`

Source: `source/fielddrop_packet.cpp`

## 2. Test Commands

Packet tests:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic tests/test_packet.cpp source/fielddrop_packet.cpp -o test_packet.exe -lgtest_main -lgtest -pthread
./test_packet.exe
```

CRC-32 tests:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic tests/test_crc32.cpp source/fielddrop_packet.cpp -o test_crc32.exe -lgtest_main -lgtest -pthread
./test_crc32.exe
```

Environment: Windows, MSYS2 UCRT64, GCC 16.2.0, GoogleTest 1.18.0.

## 3. Test Results

| Test category | Expected | Observed |
|---|---|---|
| Published packet vectors | 10/10 PASS | 10/10 PASS |
| Payload size limits | 2/2 PASS | 2/2 PASS |
| Packet validation | 4/4 PASS | 4/4 PASS |
| Malformed packets | 18/18 PASS | 18/18 PASS |
| Protocol edge cases | 4/4 PASS | 4/4 PASS |
| CRC-32 in packet suite | 1/1 PASS | 1/1 PASS |
| Separate CRC-32 suite | 12/12 PASS | 12/12 PASS |
| **Total** | **51 PASS** | **51 PASS** |

Both test executables completed successfully with zero failures.

## 4. Packet-Vector Comparison

All five published packet vectors (HELLO, DATA, ACK, FIN, FIN_ACK) matched the expected encoded bytes and CRC-32 values.

The actual DATA bytes were also captured from the original encoder test.

Full comparison: `evidence/packet_vectors.txt`

## 5. Supporting Evidence

- `evidence/packet_gtest_results.txt`
- `evidence/crc32_gtest_results.txt`
- `evidence/packet_vectors.txt`

## 6. Conclusion

**PASS — 51/51 GoogleTest executions successful.**

The tested packet encoding, decoding, CRC-32 calculations, and structural validation rules behaved as expected.

End-to-end UDP transfers, file integrity, and course-tool interoperability are tested separately by the group.