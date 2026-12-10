
#include "fielddrop_packet.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <arpa/inet.h>
#include <cerrno>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace {

void usage(const char* program) {
    std::cerr << "Usage: " << program
              << " INPUT_FILE RECEIVER_HOST RECEIVER_PORT\n";
}

// Send one packet and wait for the correct acknowledgment.
// Retry up to the protocol's transmission limit.
bool sendWithAck(
    int sock,
    const addrinfo* receiver,
    const fielddrop::Packet& outgoing,
    fielddrop::PacketType expectedAck
) {
    std::vector<std::uint8_t> bytes =
        fielddrop::encodePacket(outgoing);

    if (bytes.empty()) {
        std::cerr << "Failed to encode packet\n";
        return false;
    }

    for (int attempt = 1;
         attempt <= fielddrop::kMaxTransmissions;
         ++attempt) {

        ssize_t sent = sendto(
            sock,
            bytes.data(),
            bytes.size(),
            0,
            receiver->ai_addr,
            receiver->ai_addrlen
        );

        if (sent < 0 ||
            static_cast<std::size_t>(sent) != bytes.size()) {
            std::cerr << "Failed to send packet\n";
            return false;
        }

        std::cout << "Sent packet sequence "
                  << outgoing.sequence
                  << " (attempt " << attempt << ")\n";

        // One fixed deadline per transmission attempt. Ignored packets must
        // not extend the 500 ms ACK window.
        const auto deadline = std::chrono::steady_clock::now() +
            std::chrono::milliseconds(fielddrop::kTimeoutMs);

        // Wait for a valid acknowledgment.
        while (true) {
            const auto now = std::chrono::steady_clock::now();
            if (now >= deadline) {
                std::cout << "ACK timeout\n";
                break;
            }

            // Round up remaining time so poll() does not expire early.
            const auto remainingUs =
                std::chrono::duration_cast<std::chrono::microseconds>(
                    deadline - now).count();
            const int remainingMs =
                static_cast<int>((remainingUs + 999) / 1000);

            pollfd descriptor{};
            descriptor.fd = sock;
            descriptor.events = POLLIN;

            const int ready = poll(&descriptor, 1, remainingMs);
            if (ready == 0) {
                // Check the monotonic deadline again on the next iteration.
                continue;
            }
            if (ready < 0) {
                if (errno == EINTR) {
                    continue;
                }
                std::cerr << "Error waiting for ACK\n";
                return false;
            }
            if (!(descriptor.revents & POLLIN)) {
                std::cerr << "Socket error while waiting for ACK\n";
                return false;
            }

            std::array<std::uint8_t,
                fielddrop::kHeaderBytes +
                fielddrop::kMaxPayloadBytes> buffer{};

            sockaddr_storage source{};
            socklen_t sourceLength = sizeof(source);

            ssize_t received = recvfrom(
                sock,
                buffer.data(),
                buffer.size(),
                0,
                reinterpret_cast<sockaddr*>(&source),
                &sourceLength
            );

            if (received < 0) {
                if (errno == EINTR) {
                    continue;
                }

                if (errno == EAGAIN ||
                    errno == EWOULDBLOCK) {
                    continue;
                }

                std::cerr << "Error receiving ACK\n";
                return false;
            }

            // Ignore packets from a different endpoint.
            if (source.ss_family != AF_INET ||
                receiver->ai_family != AF_INET) {
                continue;
            }

            const auto* actual =
                reinterpret_cast<const sockaddr_in*>(&source);

            const auto* expected =
                reinterpret_cast<const sockaddr_in*>(
                    receiver->ai_addr
                );

            if (actual->sin_addr.s_addr !=
                    expected->sin_addr.s_addr ||
                actual->sin_port != expected->sin_port) {
                continue;
            }

            fielddrop::Packet acknowledgment{};

            if (!fielddrop::decodePacket(
                    buffer.data(),
                    static_cast<std::size_t>(received),
                    acknowledgment)) {
                continue;
            }

            if (acknowledgment.type == expectedAck &&
                acknowledgment.session_id ==
                    outgoing.session_id &&
                acknowledgment.sequence ==
                    outgoing.sequence) {

                std::cout << "ACK received for sequence "
                          << outgoing.sequence << "\n";
                return true;
            }

            // Ignore unrelated or stale acknowledgments.
        }
    }

    std::cerr << "Maximum transmissions reached for "
              << "sequence " << outgoing.sequence << "\n";

    return false;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 &&
        std::string_view(argv[1]) == "--help") {
        usage(argv[0]);
        return 0;
    }

    if (argc != 4) {
        usage(argv[0]);
        return 2;
    }

    // Validate receiver port.
    int port = 0;
    std::string_view portText(argv[3]);

    auto result = std::from_chars(
        portText.data(),
        portText.data() + portText.size(),
        port
    );

    if (result.ec != std::errc{} ||
        result.ptr != portText.data() + portText.size() ||
        port < 1 || port > 65535) {
        std::cerr << "Invalid receiver port\n";
        return 2;
    }

    // Open input file.
    std::ifstream input(argv[1], std::ios::binary);

    if (!input) {
        std::cerr << "Cannot open input file\n";
        return 2;
    }

    // Check file size.
    std::error_code error;

    auto size =
        std::filesystem::file_size(argv[1], error);

    if (error || size > fielddrop::kMaxFileBytes) {
        std::cerr << "Invalid file size\n";
        return 2;
    }

    std::cout << "Sender input validation successful\n";

    // Read the complete input file.
    std::vector<char> fileData(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>()
    );

    if (input.bad() || fileData.size() != size) {
        std::cerr << "Error reading input file\n";
        return 2;
    }

    std::cout << "File loaded successfully: "
              << fileData.size() << " bytes\n";

    // Generate a nonzero session ID.
    std::random_device rd;
    std::uint32_t sessionId = 0;

    do {
        sessionId =
            (static_cast<std::uint32_t>(rd()) << 16) ^
            static_cast<std::uint32_t>(rd());
    } while (sessionId == 0);

    std::cout << "Session ID generated successfully\n";

    // Calculate the number of DATA packets.
    std::size_t totalChunks =
        (fileData.size() +
         fielddrop::kMaxPayloadBytes - 1) /
        fielddrop::kMaxPayloadBytes;

    std::cout << "Total DATA packets: "
              << totalChunks << "\n";

    // Resolve IPv4 receiver address.
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    addrinfo* receiver = nullptr;

    int status = getaddrinfo(
        argv[2],
        argv[3],
        &hints,
        &receiver
    );

    if (status != 0) {
        std::cerr << "Cannot resolve receiver: "
                  << gai_strerror(status) << "\n";
        return 2;
    }

    // Create UDP socket.
    int sock = socket(
        receiver->ai_family,
        receiver->ai_socktype,
        receiver->ai_protocol
    );

    if (sock < 0) {
        std::cerr << "Cannot create UDP socket\n";
        freeaddrinfo(receiver);
        return 2;
    }

    std::cout << "UDP socket created successfully\n";

    // Configure ACK timeout.
    timeval timeout{};
    timeout.tv_sec = fielddrop::kTimeoutMs / 1000;
    timeout.tv_usec =
        (fielddrop::kTimeoutMs % 1000) * 1000;

    if (setsockopt(
            sock,
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)) < 0) {

        std::cerr << "Cannot set ACK timeout\n";
        close(sock);
        freeaddrinfo(receiver);
        return 2;
    }

    std::cout << "ACK timeout configured successfully\n";

    // HELLO: sequence 0, four-byte file size.
    std::uint32_t fileSize =
        static_cast<std::uint32_t>(fileData.size());

    fielddrop::Packet helloPacket{};
    helloPacket.type = fielddrop::PacketType::Hello;
    helloPacket.session_id = sessionId;
    helloPacket.sequence = 0;

    helloPacket.payload = {
        static_cast<std::uint8_t>(fileSize >> 24),
        static_cast<std::uint8_t>(fileSize >> 16),
        static_cast<std::uint8_t>(fileSize >> 8),
        static_cast<std::uint8_t>(fileSize)
    };

    std::cout << "Sending HELLO packet\n";

    if (!sendWithAck(
            sock,
            receiver,
            helloPacket,
            fielddrop::PacketType::Ack)) {

        std::cerr << "HELLO handshake failed\n";
        close(sock);
        freeaddrinfo(receiver);
        return 2;
    }

    std::cout << "HELLO handshake successful\n";

    // DATA: stop-and-wait transmission.
    for (std::size_t i = 0; i < totalChunks; ++i) {
        std::size_t offset =
            i * fielddrop::kMaxPayloadBytes;

        std::size_t chunkSize = std::min(
            fielddrop::kMaxPayloadBytes,
            fileData.size() - offset
        );

        fielddrop::Packet dataPacket{};
        dataPacket.type = fielddrop::PacketType::Data;
        dataPacket.session_id = sessionId;
        dataPacket.sequence =
            static_cast<std::uint32_t>(i + 1);

        for (std::size_t j = 0; j < chunkSize; ++j) {
            dataPacket.payload.push_back(
                static_cast<std::uint8_t>(
                    fileData[offset + j]
                )
            );
        }

        std::cout << "Sending DATA sequence "
                  << dataPacket.sequence
                  << ": " << chunkSize << " bytes\n";

        if (!sendWithAck(
                sock,
                receiver,
                dataPacket,
                fielddrop::PacketType::Ack)) {

            std::cerr << "DATA transfer failed at sequence "
                      << dataPacket.sequence << "\n";

            close(sock);
            freeaddrinfo(receiver);
            return 2;
        }
    }

    std::cout << "All DATA packets acknowledged\n";

    // FIN: sequence number follows the last DATA.
    fielddrop::Packet finPacket{};
    finPacket.type = fielddrop::PacketType::Fin;
    finPacket.session_id = sessionId;
    finPacket.sequence =
        static_cast<std::uint32_t>(totalChunks + 1);

    std::cout << "Sending FIN packet\n";

    if (!sendWithAck(
            sock,
            receiver,
            finPacket,
            fielddrop::PacketType::FinAck)) {

        std::cerr << "FIN handshake failed\n";
        close(sock);
        freeaddrinfo(receiver);
        return 2;
    }

    std::cout << "FIN_ACK received successfully\n";

    close(sock);
    freeaddrinfo(receiver);

    std::cout << "File transfer completed successfully\n";
    return 0;
}
