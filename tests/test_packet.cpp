
#include "../source/fielddrop_packet.hpp"

#include <iostream>
#include <iomanip>
#include <vector>
#include <cstdint>

int main() {
    fielddrop::Packet packet;

    packet.type = fielddrop::PacketType::Data;
    packet.session_id = 0x01020304;
    packet.sequence = 1;
    packet.payload = {'A', 'B', 'C'};

    std::vector<std::uint8_t> encoded =
        fielddrop::encodePacket(packet);

    const std::vector<std::uint8_t> expected = {
        0x46, 0x44, 0x01, 0x02,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x01,
        0x00, 0x03, 0x00, 0x00,
        0x4B, 0x5A, 0x87, 0x8C,
        0x41, 0x42, 0x43
    };

    std::cout << "Encoded packet:\n";

    for (std::uint8_t byte : encoded) {
        std::cout << std::hex
                  << std::uppercase
                  << std::setw(2)
                  << std::setfill('0')
                  << static_cast<int>(byte)
                  << " ";
    }

    std::cout << "\n\n";

    if (encoded == expected) {
        std::cout << "PASS: Packet matches expected bytes!\n";
        return 0;
    } else {
        std::cout << "FAIL: Packet does not match expected bytes.\n";
        return 1;
    }
}
