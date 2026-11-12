#include "fielddrop_packet.hpp"

namespace fielddrop {

    bool validatePacket(const Packet& packet) {

        if(packet.session_id == 0) {
            return false;
        }

        if(packet.payload.size() > kMaxPayloadBytes) {
            return false;
        }

        switch(packet.type) {

            case PacketType::Hello: {

            if(packet.sequence != 0 || packet.payload.size() != 4) {
                return false;
            }

            std::uint32_t fileSize =
            (static_cast<std::uint32_t>(packet.payload[0]) << 24) | 
            (static_cast<std::uint32_t>(packet.payload[1]) << 16) | 
            (static_cast<std::uint32_t>(packet.payload[2])  << 8) |
            static_cast<std::uint32_t>(packet.payload[3]);

            if(fileSize > kMaxFileBytes) {
                return false;
            }
            break;
            }
            
            case PacketType::Data:

            if(packet.sequence == 0 || packet.payload.empty()) {
                return false;
            }
            break;

            case PacketType::Ack:

            if(!packet.payload.empty()) {
                return false;
            }
            break;

            case PacketType::Fin:

            case PacketType::FinAck:

            if(packet.sequence == 0 || !packet.payload.empty()) {
                return false;
            }
            break;

            default:
            return false;
        }

        return true;
    }

    std::uint32_t calculateCRC32(const std::uint8_t* data,
    std::size_t length) {

        std::uint32_t crc = 0xFFFFFFFF;

        for(std::size_t i = 0; i < length; i++) {
            crc ^= data[i];

            for(int j = 0; j < 8; j++) {

                if( (crc & 1u) != 0) {
                    crc >>= 1;
                    crc ^= 0xEDB88320;
                }
                else {
                    crc >>= 1;
                }
            }
        }

        return crc ^ 0xFFFFFFFFu;
    }

    std::vector<std::uint8_t> encodePacket(const Packet& packet) {

        if(!validatePacket(packet)) {
            return {};
        }

        std::vector<std::uint8_t> bytes(kHeaderBytes + packet.payload.size(), 0);

        bytes[0] = kMagic >> 8;
        bytes[1] = kMagic & 0xFF;
        bytes[2] = kVersion;
        bytes[3] = static_cast<std::uint8_t>(packet.type);
        bytes[4] = (packet.session_id >> 24) & 0xFF;
        bytes[5] = (packet.session_id >> 16) & 0xFF;
        bytes[6] = (packet.session_id >> 8) & 0xFF;
        bytes[7] = packet.session_id & 0xFF;
        bytes[8] = (packet.sequence >> 24) & 0xFF;
        bytes[9] = (packet.sequence >> 16) & 0xFF;
        bytes[10] = (packet.sequence >> 8) & 0xFF;
        bytes[11] = packet.sequence & 0xFF;

        std::uint16_t payloadLength = packet.payload.size();

        bytes[12] = (payloadLength >> 8) & 0xFF;
        bytes[13] = payloadLength& 0xFF;

        for(std::size_t i = 0; i < packet.payload.size(); i++) {
            bytes[kHeaderBytes + i] = packet.payload[i]; 
        }

        std::vector<std::uint8_t> crcData;

        for(int i = 0; i < 16; i++) {
            crcData.push_back(bytes[i]);
        }

        crcData.insert(crcData.end(), packet.payload.begin(), packet.payload.end());

        std::uint32_t crc = calculateCRC32(crcData.data(), crcData.size());

        bytes[16] = (crc >> 24) & 0xFF;
        bytes[17] = (crc >> 16) & 0xFF;
        bytes[18] = (crc >> 8) & 0xFF;
        bytes[19] = crc & 0xFF;

        return bytes;
    }
        
    bool decodePacket(const std::uint8_t* data, std::size_t length,
        Packet& packet) {
            if(data == nullptr || length < kHeaderBytes ||
            length > (kHeaderBytes + kMaxPayloadBytes)) {
                return false;
            }

            std::uint16_t magic = (static_cast<std::uint16_t>(data[0]) << 8) | data[1];

            if(magic != kMagic) {
                return false;
            }

            if(data[2] != kVersion) {
                return false;
            }

            Packet decoded{};

            decoded.type = static_cast<PacketType>(data[3]);

            decoded.session_id = 
            (static_cast<std::uint32_t>(data[4]) << 24) | 
            (static_cast<std::uint32_t>(data[5]) << 16) | 
            (static_cast<std::uint32_t>(data[6])  << 8) |
            static_cast<std::uint32_t>(data[7]);

            decoded.sequence = 
            (static_cast<std::uint32_t>(data[8]) << 24) | 
            (static_cast<std::uint32_t>(data[9]) << 16) | 
            (static_cast<std::uint32_t>(data[10]) << 8) |
            static_cast<std::uint32_t>(data[11]);

            std::uint16_t payloadLength = 
            (static_cast<std::uint16_t>(data[12]) << 8)|
            static_cast<std::uint16_t>(data[13]);

            if(length != (kHeaderBytes + payloadLength)) {
                return false;
            }

            if(data[14] != 0 || data[15] != 0) {
                return false;
            }

            std::uint32_t receivedCRC =
            (static_cast<std::uint32_t>(data[16]) << 24) |
            (static_cast<std::uint32_t>(data[17]) << 16) |
            (static_cast<std::uint32_t>(data[18]) << 8) |
            static_cast<std::uint32_t>(data[19]);

            std::vector<std::uint8_t> crcData;

            for(int i = 0; i < 16; i++) {
                crcData.push_back(data[i]);
            }

            crcData.insert(crcData.end(), data + kHeaderBytes, data + length);

            std::uint32_t calculatedCRC = calculateCRC32(crcData.data(), crcData.size());

            if(calculatedCRC != receivedCRC) {
                return false;
            }

            decoded.payload.assign(data + kHeaderBytes, data + length);

            if(validatePacket(decoded) == false) {
                return false;
            }

            packet = decoded;

            return true;
    }
}
