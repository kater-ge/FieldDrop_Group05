
#include "../source/fielddrop_packet.hpp"

#include <gtest/gtest.h>
#include <cstdint>
#include <vector>

using namespace fielddrop;

// Standard CRC-32 reference vector
TEST(CRC32Test, StandardVector) {
    const char* text = "123456789";

    std::uint32_t crc = calculateCRC32(
        reinterpret_cast<const std::uint8_t*>(text),
        9
    );

    EXPECT_EQ(crc, 0xCBF43926u);
}

// Empty input should produce CRC-32 value zero
TEST(CRC32Test, EmptyInput) {
    std::vector<std::uint8_t> data;

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0x00000000u
    );
}

// The three-byte ABC payload
TEST(CRC32Test, ABCPayload) {
    std::vector<std::uint8_t> data = {'A', 'B', 'C'};

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0xA3830348u
    );
}

// Four zero bytes
TEST(CRC32Test, FourZeroBytes) {
    std::vector<std::uint8_t> data = {
        0x00, 0x00, 0x00, 0x00
    };

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0x2144DF1Cu
    );
}

// Four bytes containing all ones
TEST(CRC32Test, FourFFBytes) {
    std::vector<std::uint8_t> data = {
        0xFF, 0xFF, 0xFF, 0xFF
    };

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0xFFFFFFFFu
    );
}

// All possible byte values (0 through 255)
TEST(CRC32Test, AllByteValues) {
    std::vector<std::uint8_t> data;

    for (int i = 0; i < 256; ++i) {
        data.push_back(static_cast<std::uint8_t>(i));
    }

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0x29058C73u
    );
}

// A typical text message
TEST(CRC32Test, HelloWorld) {
    const char* text = "Hello, world!";

    EXPECT_EQ(
        calculateCRC32(
            reinterpret_cast<const std::uint8_t*>(text),
            13
        ),
        0xEBE6C6E6u
    );
}

// Check CRC-32 for a single zero byte
TEST(CRC32Test, SingleZeroByte) {
    std::vector<std::uint8_t> data = {0x00};

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0xD202EF8Du
    );
}

// Check CRC-32 for a single FF byte
TEST(CRC32Test, SingleFFByte) {
    std::vector<std::uint8_t> data = {0xFF};

    EXPECT_EQ(
        calculateCRC32(data.data(), data.size()),
        0xFF000000u
    );
}

// Flipping one bit should change the CRC
TEST(CRC32Test, DetectsSingleBitChange) {
    std::vector<std::uint8_t> original = {
        'A', 'B', 'C'
    };

    std::vector<std::uint8_t> modified = original;

    modified[0] ^= 0x01;

    std::uint32_t originalCRC =
        calculateCRC32(original.data(), original.size());

    std::uint32_t modifiedCRC =
        calculateCRC32(modified.data(), modified.size());

    EXPECT_NE(originalCRC, modifiedCRC);
}

// Repeated calculations on the same data
// should always produce the same result
TEST(CRC32Test, DeterministicResult) {
    std::vector<std::uint8_t> data = {
        0x12, 0x34, 0x56, 0x78
    };

    std::uint32_t first =
        calculateCRC32(data.data(), data.size());

    std::uint32_t second =
        calculateCRC32(data.data(), data.size());

    EXPECT_EQ(first, second);
}

// Zero-length input should not dereference
// the input pointer
TEST(CRC32Test, NullPointerWithZeroLength) {
    EXPECT_EQ(calculateCRC32(nullptr, 0), 0u);
}
