
#include "../source/fielddrop_packet.hpp"

#include <gtest/gtest.h>
#include <cstdint>
#include <string>
#include <vector>

using namespace fielddrop;

namespace {

constexpr std::uint32_t session = 0x01020304;

bool samePacket(const Packet& a, const Packet& b) {
    return a.type == b.type &&
           a.session_id == b.session_id &&
           a.sequence == b.sequence &&
           a.payload == b.payload;
}

// Recalculate the CRC after changing packet fields.
// This separates structural validation from CRC validation.
void repairCRC(std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < kHeaderBytes) {
        return;
    }

    std::vector<std::uint8_t> crcData(
        bytes.begin(), bytes.begin() + 16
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

// Ensure an invalid datagram is rejected without
// modifying the caller's Packet object.
void expectRejected(const std::vector<std::uint8_t>& bytes) {
    Packet output{PacketType::Ack, 0x11223344, 77, {}};
    const Packet original = output;

    EXPECT_FALSE(
        decodePacket(bytes.data(), bytes.size(), output)
    );
    EXPECT_TRUE(samePacket(output, original));
}

struct PacketExample {
    std::string name;
    Packet packet;
    std::vector<std::uint8_t> expected;
};

const std::vector<PacketExample> examples = {
    {
        "Hello",
        {PacketType::Hello, session, 0, {0, 0, 0, 3}},
        {
            0x46, 0x44, 0x01, 0x01,
            0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x04, 0x00, 0x00,
            0xA5, 0xEA, 0x20, 0xC2,
            0x00, 0x00, 0x00, 0x03
        }
    },
    {
        "Data",
        {PacketType::Data, session, 1, {'A', 'B', 'C'}},
        {
            0x46, 0x44, 0x01, 0x02,
            0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0x00, 0x01,
            0x00, 0x03, 0x00, 0x00,
            0x4B, 0x5A, 0x87, 0x8C,
            0x41, 0x42, 0x43
        }
    },
    {
        "Ack",
        {PacketType::Ack, session, 1, {}},
        {
            0x46, 0x44, 0x01, 0x03,
            0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0x00, 0x01,
            0x00, 0x00, 0x00, 0x00,
            0xB9, 0x64, 0x71, 0xFC
        }
    },
    {
        "Fin",
        {PacketType::Fin, session, 2, {}},
        {
            0x46, 0x44, 0x01, 0x04,
            0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0x00, 0x02,
            0x00, 0x00, 0x00, 0x00,
            0x83, 0xB7, 0x0D, 0x74
        }
    },
    {
        "FinAck",
        {PacketType::FinAck, session, 2, {}},
        {
            0x46, 0x44, 0x01, 0x05,
            0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0x00, 0x02,
            0x00, 0x00, 0x00, 0x00,
            0x5E, 0x21, 0xD4, 0xF1
        }
    }
};

std::vector<std::uint8_t> dataBytes() {
    return examples[1].expected;
}

std::vector<std::uint8_t> helloBytes() {
    return examples[0].expected;
}

std::vector<std::uint8_t> ackBytes() {
    return examples[2].expected;
}

} // namespace

// CRC-32

TEST(CRC32Test, StandardVector) {
    const char* text = "123456789";

    EXPECT_EQ(
        calculateCRC32(
            reinterpret_cast<const std::uint8_t*>(text), 9
        ),
        0xCBF43926u
    );
}

// PUBLISHED PACKET VECTORS: 10 TESTS

class PublishedPacketTest
    : public ::testing::TestWithParam<PacketExample> {};

TEST_P(PublishedPacketTest, Encoding) {
    const auto& example = GetParam();

    EXPECT_EQ(encodePacket(example.packet), example.expected);
}

TEST_P(PublishedPacketTest, Decoding) {
    const auto& example = GetParam();

    Packet decoded{};

    ASSERT_TRUE(
        decodePacket(
            example.expected.data(),
            example.expected.size(),
            decoded
        )
    );

    EXPECT_TRUE(samePacket(example.packet, decoded));
}

INSTANTIATE_TEST_SUITE_P(
    PublishedVectors,
    PublishedPacketTest,
    ::testing::ValuesIn(examples),
    [](const ::testing::TestParamInfo<PacketExample>& info) {
        return info.param.name;
    }
);

// PACKET SIZE AND ENCODING

TEST(PacketSizeTest, Accepts512ByteData) {
    Packet packet{
        PacketType::Data, session, 1,
        std::vector<std::uint8_t>(512, 0xAB)
    };

    EXPECT_EQ(encodePacket(packet).size(), 532u);
}

TEST(PacketSizeTest, MaximumPayloadRoundTrip) {
    Packet original{
        PacketType::Data, session, 1,
        std::vector<std::uint8_t>(512, 0xAB)
    };

    auto bytes = encodePacket(original);
    Packet decoded{};

    ASSERT_TRUE(
        decodePacket(bytes.data(), bytes.size(), decoded)
    );

    EXPECT_TRUE(samePacket(original, decoded));
}

TEST(PacketValidationTest, Rejects513ByteData) {
    Packet packet{
        PacketType::Data, session, 1,
        std::vector<std::uint8_t>(513, 0xAB)
    };

    EXPECT_TRUE(encodePacket(packet).empty());
}

TEST(PacketValidationTest, RejectsEmptyData) {
    Packet packet{PacketType::Data, session, 1, {}};

    EXPECT_TRUE(encodePacket(packet).empty());
}

TEST(PacketValidationTest, RejectsZeroSession) {
    Packet packet{PacketType::Data, 0, 1, {'A'}};

    EXPECT_TRUE(encodePacket(packet).empty());
}

TEST(PacketValidationTest, RejectsZeroDataSequence) {
    Packet packet{PacketType::Data, session, 0, {'A'}};

    EXPECT_TRUE(encodePacket(packet).empty());
}

// MALFORMED DATAGRAMS

TEST(MalformedPacketTest, EmptyDatagram) {
    expectRejected({});
}

TEST(MalformedPacketTest, NullDataPointer) {
    Packet output{PacketType::Ack, session, 7, {}};
    Packet original = output;

    EXPECT_FALSE(decodePacket(nullptr, 20, output));
    EXPECT_TRUE(samePacket(output, original));
}

TEST(MalformedPacketTest, TruncatedHeader) {
    auto bytes = dataBytes();
    bytes.resize(19);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, TruncatedPayload) {
    auto bytes = dataBytes();
    bytes.pop_back();
    expectRejected(bytes);
}

TEST(MalformedPacketTest, ExtraTrailingByte) {
    auto bytes = dataBytes();
    bytes.push_back(0);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, OversizedDatagram) {
    expectRejected(std::vector<std::uint8_t>(533, 0));
}

TEST(MalformedPacketTest, IncorrectMagic) {
    auto bytes = dataBytes();
    bytes[0] = 0;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, IncorrectVersion) {
    auto bytes = dataBytes();
    bytes[2] = 2;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, UnknownPacketType) {
    auto bytes = dataBytes();
    bytes[3] = 9;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, ZeroSessionID) {
    auto bytes = dataBytes();

    for (int i = 4; i <= 7; ++i) {
        bytes[i] = 0;
    }

    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, NonzeroReservedField) {
    auto bytes = dataBytes();
    bytes[14] = 1;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, IncorrectPayloadLength) {
    auto bytes = dataBytes();
    bytes[13] = 4;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, CorruptedPayloadCRC) {
    auto bytes = dataBytes();
    bytes[20] ^= 0x01;
    expectRejected(bytes);
}

TEST(MalformedPacketTest, CorruptedStoredCRC) {
    auto bytes = dataBytes();
    bytes[19] ^= 0x01;
    expectRejected(bytes);
}

TEST(MalformedPacketTest, HelloNonzeroSequence) {
    auto bytes = helloBytes();
    bytes[11] = 1;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, DataZeroSequence) {
    auto bytes = dataBytes();
    bytes[11] = 0;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, AckWithPayload) {
    auto bytes = dataBytes();
    bytes[3] = 3;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(MalformedPacketTest, DataWithoutPayload) {
    auto bytes = ackBytes();
    bytes[3] = 2;
    repairCRC(bytes);
    expectRejected(bytes);
}

// ADDITIONAL PROTOCOL EDGE CASES

TEST(PacketEdgeCaseTest, RejectsOversizedHelloFile) {
    auto bytes = helloBytes();

    // Advertised size = 262145
    bytes[20] = 0x00;
    bytes[21] = 0x04;
    bytes[22] = 0x00;
    bytes[23] = 0x01;

    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(PacketEdgeCaseTest, RejectsFinSequenceZero) {
    auto bytes = examples[3].expected;
    bytes[11] = 0;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(PacketEdgeCaseTest, RejectsFinAckSequenceZero) {
    auto bytes = examples[4].expected;
    bytes[11] = 0;
    repairCRC(bytes);
    expectRejected(bytes);
}

TEST(PacketEdgeCaseTest, AckZeroRoundTrip) {
    Packet original{PacketType::Ack, session, 0, {}};

    auto bytes = encodePacket(original);
    ASSERT_FALSE(bytes.empty());

    Packet decoded{};

    ASSERT_TRUE(
        decodePacket(bytes.data(), bytes.size(), decoded)
    );

    EXPECT_TRUE(samePacket(original, decoded));
}
