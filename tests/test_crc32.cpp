#include "../source/fielddrop_packet.hpp"
#include <iostream>
#include <iomanip>

int main() {
    const char* input = "123456789";

    std::uint32_t result = fielddrop::calculateCRC32(
        reinterpret_cast<const std::uint8_t*>(input), 9
    );

    std::cout << "CRC-32: 0x"
              << std::hex << std::uppercase
              << result << '\n';

    return 0;
}