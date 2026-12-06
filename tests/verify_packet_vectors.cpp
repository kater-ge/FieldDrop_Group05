#include "../source/fielddrop_packet.hpp"
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using fielddrop::Packet;
using fielddrop::PacketType;

struct Example {
    const char* name;
    Packet packet;
    std::vector<std::uint8_t> expected;
};

static void printBytes(const std::vector<std::uint8_t>& bytes) {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i && i % 16 == 0) std::cout << '\n';
        std::cout << std::hex << std::uppercase << std::setfill('0')
                  << std::setw(2) << static_cast<unsigned>(bytes[i]);
        if (i + 1 != bytes.size() && (i + 1) % 16 != 0) std::cout << ' ';
    }
    std::cout << std::dec << '\n';
}

int main() {
    const std::uint32_t sid = 0x01020304;
    const std::vector<Example> cases = {
        {"HELLO", {PacketType::Hello, sid, 0, {0, 0, 0, 3}},
         {0x46,0x44,0x01,0x01,0x01,0x02,0x03,0x04,0x00,0x00,0x00,0x00,0x00,0x04,0x00,0x00,0xA5,0xEA,0x20,0xC2,0x00,0x00,0x00,0x03}},
        {"DATA", {PacketType::Data, sid, 1, {'A','B','C'}},
         {0x46,0x44,0x01,0x02,0x01,0x02,0x03,0x04,0x00,0x00,0x00,0x01,0x00,0x03,0x00,0x00,0x4B,0x5A,0x87,0x8C,0x41,0x42,0x43}},
        {"ACK", {PacketType::Ack, sid, 1, {}},
         {0x46,0x44,0x01,0x03,0x01,0x02,0x03,0x04,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0xB9,0x64,0x71,0xFC}},
        {"FIN", {PacketType::Fin, sid, 2, {}},
         {0x46,0x44,0x01,0x04,0x01,0x02,0x03,0x04,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x00,0x83,0xB7,0x0D,0x74}},
        {"FIN_ACK", {PacketType::FinAck, sid, 2, {}},
         {0x46,0x44,0x01,0x05,0x01,0x02,0x03,0x04,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x00,0x5E,0x21,0xD4,0xF1}}
    };
    int passed = 0;
    for (const auto& item : cases) {
        auto actual = fielddrop::encodePacket(item.packet);
        Packet decoded{};
        bool decode_ok = !actual.empty() &&
            fielddrop::decodePacket(actual.data(), actual.size(), decoded) &&
            decoded.type == item.packet.type &&
            decoded.session_id == item.packet.session_id &&
            decoded.sequence == item.packet.sequence &&
            decoded.payload == item.packet.payload;
        bool match = actual == item.expected;
        std::cout << "=== " << item.name << " ===\nActual encoded bytes:\n";
        printBytes(actual);
        std::cout << "Expected published bytes:\n";
        printBytes(item.expected);
        std::cout << "Exact byte match: " << (match ? "PASS" : "FAIL") << '\n';
        std::cout << "Decode round trip: " << (decode_ok ? "PASS" : "FAIL") << "\n\n";
        if (match && decode_ok) ++passed;
    }
    std::cout << "SUMMARY: " << passed << "/" << cases.size() << " vectors passed\n";
    return passed == static_cast<int>(cases.size()) ? 0 : 1;
}
