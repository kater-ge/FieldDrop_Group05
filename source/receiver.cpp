
#include "fielddrop_packet.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
using Clock = std::chrono::steady_clock;
using fielddrop::Packet;
using fielddrop::PacketType;

void usage(const char* name) {
    std::cerr << "Usage: " << name << " OUTPUT_FILE LISTEN_PORT\n";
}

bool parsePort(const char* value, unsigned short& port) {
    if (!value || !*value) return false;
    unsigned long number = 0;
    for (const char* p = value; *p; ++p) {
        if (*p < '0' || *p > '9') return false;
        number = number * 10 + (*p - '0');
        if (number > 65535) return false;
    }
    if (number == 0) return false;
    port = static_cast<unsigned short>(number);
    return true;
}

bool samePeer(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

bool sendReply(int sock, const sockaddr_in& peer, PacketType type,
               std::uint32_t session, std::uint32_t sequence) {
    Packet reply{type, session, sequence, {}};
    auto bytes = fielddrop::encodePacket(reply);
    return !bytes.empty() &&
           sendto(sock, bytes.data(), bytes.size(), 0,
                  reinterpret_cast<const sockaddr*>(&peer), sizeof(peer)) ==
               static_cast<ssize_t>(bytes.size());
}

std::uint32_t helloSize(const Packet& packet) {
    return (static_cast<std::uint32_t>(packet.payload[0]) << 24) |
           (static_cast<std::uint32_t>(packet.payload[1]) << 16) |
           (static_cast<std::uint32_t>(packet.payload[2]) << 8) |
           static_cast<std::uint32_t>(packet.payload[3]);
}
}  // namespace

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        usage(argv[0]);
        return 0;
    }
    if (argc != 3) {
        usage(argv[0]);
        return 2;
    }
    unsigned short port = 0;
    if (!parsePort(argv[2], port)) {
        std::cerr << "Invalid listening port\n";
        return 2;
    }
    const std::string output = argv[1];
    struct stat info{};
    if (lstat(output.c_str(), &info) == 0) {
        std::cerr << "Output file already exists\n";
        return 2;
    }
    if (errno != ENOENT) {
        std::perror("Checking output file");
        return 2;
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        std::perror("socket");
        return 2;
    }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(port);
    if (bind(sock, reinterpret_cast<sockaddr*>(&local), sizeof(local)) < 0) {
        std::perror("bind");
        close(sock);
        return 2;
    }

    bool active = false;
    bool finished = false;
    sockaddr_in peer{};
    std::uint32_t session = 0, fileSize = 0, accepted = 0, expected = 1;
    int tempFd = -1;
    std::string tempPath;
    auto deadline = Clock::time_point::max();
    int result = 2;

    while (true) {
        auto now = Clock::now();
        if (deadline != Clock::time_point::max() && now >= deadline) {
            result = finished ? 0 : 2;
            if (!finished) std::cerr << "Receiver timed out\n";
            break;
        }
        timeval wait{};
        if (deadline == Clock::time_point::max()) {
            wait.tv_sec = 1;
        } else {
            auto remaining = std::chrono::duration_cast<std::chrono::microseconds>(deadline - now).count();
            if (remaining < 1) remaining = 1;
            wait.tv_sec = static_cast<time_t>(remaining / 1000000);
            wait.tv_usec = static_cast<suseconds_t>(remaining % 1000000);
        }
        if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait)) < 0) {
            std::perror("setsockopt");
            break;
        }
        std::uint8_t buffer[2048];
        sockaddr_in from{};
        socklen_t fromLen = sizeof(from);
        ssize_t count = recvfrom(sock, buffer, sizeof(buffer), 0,
                                 reinterpret_cast<sockaddr*>(&from), &fromLen);
        if (count < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) continue;
            std::perror("recvfrom");
            break;
        }
        Packet packet{};
        if (!fielddrop::decodePacket(buffer, static_cast<std::size_t>(count), packet)) continue;

        if (!active) {
            if (packet.type != PacketType::Hello) continue;
            fileSize = helloSize(packet);
            session = packet.session_id;
            peer = from;
            std::string pattern = output + ".part.XXXXXX";
            std::vector<char> path(pattern.begin(), pattern.end());
            path.push_back('\0');
            tempFd = mkstemp(path.data());
            if (tempFd < 0) {
                std::perror("Creating temporary file");
                break;
            }
            tempPath = path.data();
            active = true;
            if (!sendReply(sock, peer, PacketType::Ack, session, 0)) {
                std::perror("Sending ACK");
                break;
            }
            deadline = Clock::now() + std::chrono::milliseconds(fielddrop::kReceiverIdleMs);
            continue;
        }
        if (!samePeer(from, peer) || packet.session_id != session) continue;
        if (finished) {
            if (packet.type == PacketType::Fin && packet.sequence == expected) {
                if (!sendReply(sock, peer, PacketType::FinAck, session, expected)) {
                    std::perror("Sending FIN_ACK");
                    break;
                }
                deadline = Clock::now() + std::chrono::milliseconds(fielddrop::kFinLingerMs);
            }
            continue;
        }
        bool valid = false;
        if (packet.type == PacketType::Hello && helloSize(packet) == fileSize) {
            valid = true;
            if (!sendReply(sock, peer, PacketType::Ack, session, 0)) break;
        } else if (packet.type == PacketType::Data) {
            if (packet.sequence == expected && accepted < fileSize) {
                std::size_t remaining = fileSize - accepted;
                std::size_t chunk = remaining < fielddrop::kMaxPayloadBytes ? remaining : fielddrop::kMaxPayloadBytes;
                if (packet.payload.size() == chunk) {
                    std::size_t offset = 0;
                    while (offset < chunk) {
                        ssize_t written = write(tempFd, packet.payload.data() + offset, chunk - offset);
                        if (written < 0 && errno == EINTR) continue;
                        if (written <= 0) {
                            std::perror("Writing temporary file");
                            goto cleanup;
                        }
                        offset += static_cast<std::size_t>(written);
                    }
                    accepted += static_cast<std::uint32_t>(chunk);
                    ++expected;
                    valid = true;
                    if (!sendReply(sock, peer, PacketType::Ack, session, packet.sequence)) break;
                }
            } else if (expected > 1 && packet.sequence == expected - 1) {
                valid = true;
                if (!sendReply(sock, peer, PacketType::Ack, session, packet.sequence)) break;
            }
        } else if (packet.type == PacketType::Fin && packet.sequence == expected && accepted == fileSize) {
            valid = true;
            if (close(tempFd) < 0) {
                tempFd = -1;
                std::perror("Closing temporary file");
                break;
            }
            tempFd = -1;
            // Do not overwrite an output path created during the transfer.
            if (lstat(output.c_str(), &info) == 0 || errno != ENOENT) {
                std::cerr << "Output path became unavailable\n";
                break;
            }
            if (rename(tempPath.c_str(), output.c_str()) < 0) {
                std::perror("Completing output file");
                break;
            }
            tempPath.clear();
            finished = true;
            if (!sendReply(sock, peer, PacketType::FinAck, session, expected)) break;
            deadline = Clock::now() + std::chrono::milliseconds(fielddrop::kFinLingerMs);
        }
        if (valid && !finished) {
            deadline = Clock::now() + std::chrono::milliseconds(fielddrop::kReceiverIdleMs);
        }
    }
cleanup:
    if (tempFd >= 0) close(tempFd);
    if (!tempPath.empty()) unlink(tempPath.c_str());
    close(sock);
    return result;
}
