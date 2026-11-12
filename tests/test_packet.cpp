
#include "../source/fielddrop_packet.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace fielddrop;

int passed = 0;
int failed = 0;

// Report whether a test passed or failed.
void check(const std::string& name, bool condition) {
    if (condition) {
        std::cout << "[PASS] " << name << '\n';
        ++passed;
    } else {
        std::cout << "[FAIL] " << name << '\n';
        ++failed;
    }
}

// Print packet bytes in hexadecimal for debugging.
void printHex(const std::vector<std::uint8_t>& bytes) {
    for (std::uint8_t byte : bytes) {
        std::cout << std::hex << std::uppercase
                  << std::setw(2) << std::setfill('0')
                  << static_cast<unsigned>(byte) << ' ';
    }
    std::cout << std::dec << '\n';
}

// Compare two Packet objects.
bool samePacket(const Packet& a, const Packet& b) {
    return a.type == b.type &&
           a.session_id == b.session_id &&
           a.sequence == b.sequence &&
           a.payload == b.payload;
}

// Test encoding against an exact published packet vector,
// then verify that decoding reconstructs the original Packet.
void testVector(
    const std::string& name,
    const Packet& original,
    const std::vector<std::uint8_t>& expected
) {
    auto encoded = encodePacket(original);

    bool encodingCorrect = (encoded == expected);

    check(name + " encoding", encodingCorrect);

    if (!encodingCorrect) {
        std::cout << "  Expected: ";
        printHex(expected);
        std::cout << "  Actual:   ";
        printHex(encoded);
    }

    Packet decoded{};

    bool decodingCorrect =
        decodePacket(expected.data(), expected.size(), decoded) &&
        samePacket(original, decoded);

    check(name + " decoding", decodingCorrect);
}

// Recalculate and replace the CRC after modifying packet fields.
// This lets us test structural validation independently of CRC.
void repairCRC(std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < kHeaderBytes) {
        return;
    }

    std::vector<std::uint8_t> crcData;

    crcData.insert(
        crcData.end(),
        bytes.begin(),
        bytes.begin() + 16
    );

    crcData.insert(
        crcData.end(),
        bytes.begin() + kHeaderBytes,
        bytes.end()
    );

    std::uint32_t crc =
        calculateCRC32(crcData.data(), crcData.size());

    bytes[16] = (crc >> 24) & 0xFF;
    bytes[17] = (crc >> 16) & 0xFF;
    bytes[18] = (crc >> 8) & 0xFF;
    bytes[19] = crc & 0xFF;
}

// Verify rejection and ensure an invalid datagram does not
// modify the caller's existing output Packet.
void testRejection(
    const std::string& name,
    const std::vector<std::uint8_t>& bytes
) {
    Packet output{
        PacketType::Ack,
        0x11223344,
        77,
        {}
    };

    Packet originalOutput = output;

    bool accepted =
        decodePacket(bytes.data(), bytes.size(), output);

    check(
        name,
        !accepted && samePacket(output, originalOutput)
    );
}

int main() {
    const std::uint32_t session = 0x01020304;

    std::cout << "\n=== CRC-32 TEST ===\n";

    const char* text = "123456789";

    std::uint32_t crc = calculateCRC32(
        reinterpret_cast<const std::uint8_t*>(text),
        9
    );

    check("Standard CRC-32 vector", crc == 0xCBF43926u);

    std::cout << "\n=== PUBLISHED PACKET VECTORS ===\n";

    // HELLO: file size 3
    Packet hello{
        PacketType::Hello,
        session,
        0,
        {0x00, 0x00, 0x00, 0x03}
    };

    const std::vector<std::uint8_t> helloExpected = {
        0x46, 0x44, 0x01, 0x01,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x04, 0x00, 0x00,
        0xA5, 0xEA, 0x20, 0xC2,
        0x00, 0x00, 0x00, 0x03
    };

    testVector("HELLO", hello, helloExpected);

    // DATA: sequence 1, payload ABC
    Packet data{
        PacketType::Data,
        session,
        1,
        {'A', 'B', 'C'}
    };

    const std::vector<std::uint8_t> dataExpected = {
        0x46, 0x44, 0x01, 0x02,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x01,
        0x00, 0x03, 0x00, 0x00,
        0x4B, 0x5A, 0x87, 0x8C,
        0x41, 0x42, 0x43
    };

    testVector("DATA", data, dataExpected);

    // ACK: sequence 1
    Packet ack{
        PacketType::Ack,
        session,
        1,
        {}
    };

    const std::vector<std::uint8_t> ackExpected = {
        0x46, 0x44, 0x01, 0x03,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x00,
        0xB9, 0x64, 0x71, 0xFC
    };

    testVector("ACK", ack, ackExpected);

    // FIN: sequence 2
    Packet fin{
        PacketType::Fin,
        session,
        2,
        {}
    };

    const std::vector<std::uint8_t> finExpected = {
        0x46, 0x44, 0x01, 0x04,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x02,
        0x00, 0x00, 0x00, 0x00,
        0x83, 0xB7, 0x0D, 0x74
    };

    testVector("FIN", fin, finExpected);

    // FIN_ACK: sequence 2
    Packet finAck{
        PacketType::FinAck,
        session,
        2,
        {}
    };

    const std::vector<std::uint8_t> finAckExpected = {
        0x46, 0x44, 0x01, 0x05,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x02,
        0x00, 0x00, 0x00, 0x00,
        0x5E, 0x21, 0xD4, 0xF1
    };

    testVector("FIN_ACK", finAck, finAckExpected);

    std::cout << "\n=== PACKET SIZE TESTS ===\n";

    Packet maxData{
        PacketType::Data,
        session,
        1,
        std::vector<std::uint8_t>(512, 0xAB)
    };

    auto maxEncoded = encodePacket(maxData);

    check("512-byte DATA accepted",
          maxEncoded.size() == 532);

    Packet maxDecoded{};

    check(
        "512-byte DATA round trip",
        decodePacket(maxEncoded.data(),
                     maxEncoded.size(),
                     maxDecoded) &&
        samePacket(maxData, maxDecoded)
    );

    Packet oversizedData{
        PacketType::Data,
        session,
        1,
        std::vector<std::uint8_t>(513, 0xAB)
    };

    check(
        "513-byte DATA rejected by encoder",
        encodePacket(oversizedData).empty()
    );

    Packet emptyData{
        PacketType::Data,
        session,
        1,
        {}
    };

    check(
        "Empty DATA rejected by encoder",
        encodePacket(emptyData).empty()
    );

    Packet zeroSession{
        PacketType::Data,
        0,
        1,
        {'A'}
    };

    check(
        "Session ID zero rejected by encoder",
        encodePacket(zeroSession).empty()
    );

    Packet zeroSeqData{
        PacketType::Data,
        session,
        0,
        {'A'}
    };

    check(
        "DATA sequence zero rejected",
        encodePacket(zeroSeqData).empty()
    );

    std::cout << "\n=== MALFORMED DATAGRAM TESTS ===\n";

    testRejection("Empty datagram", {});

    // Reject a null pointer explicitly.
    Packet nullOutput{};
    check(
        "Null data pointer",
        !decodePacket(nullptr, 20, nullOutput)
    );

    auto truncatedHeader = dataExpected;
    truncatedHeader.resize(19);
    testRejection("Truncated header", truncatedHeader);

    auto truncatedPayload = dataExpected;
    truncatedPayload.pop_back();
    testRejection("Truncated payload", truncatedPayload);

    auto extraByte = dataExpected;
    extraByte.push_back(0x00);
    testRejection("Extra trailing byte", extraByte);

    std::vector<std::uint8_t> oversizedDatagram(533, 0);
    testRejection("533-byte datagram", oversizedDatagram);

    // Wrong magic number
    auto badMagic = dataExpected;
    badMagic[0] = 0x00;
    repairCRC(badMagic);
    testRejection("Incorrect magic number", badMagic);

    // Wrong protocol version
    auto badVersion = dataExpected;
    badVersion[2] = 0x02;
    repairCRC(badVersion);
    testRejection("Incorrect version", badVersion);

    // Unsupported packet type
    auto badType = dataExpected;
    badType[3] = 0x09;
    repairCRC(badType);
    testRejection("Unknown packet type", badType);

    // Invalid session ID
    auto badSession = dataExpected;
    for (int i = 4; i <= 7; ++i) {
        badSession[i] = 0;
    }
    repairCRC(badSession);
    testRejection("Zero session ID", badSession);

    // Reserved bytes must be zero
    auto badReserved = dataExpected;
    badReserved[14] = 0x01;
    repairCRC(badReserved);
    testRejection("Nonzero reserved field", badReserved);

    // Incorrect advertised payload length
    auto badLength = dataExpected;
    badLength[13] = 0x04;
    repairCRC(badLength);
    testRejection("Incorrect payload length", badLength);

    // Corrupt the payload but preserve the old CRC
    auto corruptedPayload = dataExpected;
    corruptedPayload[20] ^= 0x01;
    testRejection("Corrupted payload CRC", corruptedPayload);

    // Corrupt the stored CRC
    auto corruptedCRC = dataExpected;
    corruptedCRC[19] ^= 0x01;
    testRejection("Corrupted CRC field", corruptedCRC);

    // HELLO must use sequence zero
    auto badHelloSeq = helloExpected;
    badHelloSeq[11] = 0x01;
    repairCRC(badHelloSeq);
    testRejection("HELLO with nonzero sequence", badHelloSeq);

    // DATA cannot use sequence zero
    auto badDataSeq = dataExpected;
    badDataSeq[11] = 0x00;
    repairCRC(badDataSeq);
    testRejection("DATA with zero sequence", badDataSeq);

    // ACK must have an empty payload.
    // Reuse a DATA packet but change its type to ACK.
    auto badAckPayload = dataExpected;
    badAckPayload[3] = 0x03;
    repairCRC(badAckPayload);
    testRejection("ACK with payload", badAckPayload);

    // DATA must contain at least one byte.
    // Reuse ACK sequence 1 but change its type to DATA.
    auto badEmptyData = ackExpected;
    badEmptyData[3] = 0x02;
    repairCRC(badEmptyData);
    testRejection("DATA with zero-length payload", badEmptyData);

    std::cout << "\n=== ADDITIONAL PROTOCOL EDGE CASES ===\n";

    // A valid HELLO cannot advertise more than 262144 bytes.
    auto tooLargeHello = helloExpected;
    tooLargeHello[20] = 0x00;
    tooLargeHello[21] = 0x04;
    tooLargeHello[22] = 0x00;
    tooLargeHello[23] = 0x01;
    repairCRC(tooLargeHello);

    testRejection(
        "HELLO advertises 262145 bytes",
        tooLargeHello
    );

    // FIN sequence starts at 1 for an empty transfer.
    auto zeroFin = finExpected;
    zeroFin[11] = 0x00;
    repairCRC(zeroFin);
    testRejection("FIN with sequence zero", zeroFin);

    auto zeroFinAck = finAckExpected;
    zeroFinAck[11] = 0x00;
    repairCRC(zeroFinAck);
    testRejection("FIN_ACK with sequence zero", zeroFinAck);

    // ACK sequence zero is valid for HELLO.
    Packet ackZero{
        PacketType::Ack,
        session,
        0,
        {}
    };

    auto encodedAckZero = encodePacket(ackZero);
    Packet decodedAckZero{};

    check(
        "ACK zero round trip",
        !encodedAckZero.empty() &&
        decodePacket(encodedAckZero.data(),
                     encodedAckZero.size(),
                     decodedAckZero) &&
        samePacket(ackZero, decodedAckZero)
    );

    std::cout << "\n=== TEST SUMMARY ===\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Total:  " << passed + failed << '\n';

    if (failed == 0) {
        std::cout << "\nALL PACKET TESTS PASSED!\n";
        return 0;
    }

    std::cout << "\nSOME PACKET TESTS FAILED.\n";
    return 1;
}
