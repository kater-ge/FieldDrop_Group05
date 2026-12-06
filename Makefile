CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
LDLIBS ?= -lz
GTEST_LIBS ?= -lgtest_main -lgtest -pthread

ifeq ($(OS),Windows_NT)
  EXEEXT := .exe
else
  EXEEXT :=
endif

PACKET_SRC := source/fielddrop_packet.cpp
PACKET_HDR := source/fielddrop_packet.hpp

.PHONY: all clean packet-tests check-packet

all: fielddrop-send$(EXEEXT) fielddrop-recv$(EXEEXT)

ifeq ($(OS),Windows_NT)
fielddrop-send$(EXEEXT) fielddrop-recv$(EXEEXT):
	@echo "Sender/receiver currently require Linux/POSIX sockets. Build them on Linux or WSL."
	@exit 1
else
fielddrop-send$(EXEEXT): source/sender.cpp $(PACKET_SRC) $(PACKET_HDR)
	$(CXX) $(CXXFLAGS) -o $@ source/sender.cpp $(PACKET_SRC) $(LDLIBS)

fielddrop-recv$(EXEEXT): source/receiver.cpp $(PACKET_SRC) $(PACKET_HDR)
	$(CXX) $(CXXFLAGS) -o $@ source/receiver.cpp $(PACKET_SRC) $(LDLIBS)
endif

verify_packet_vectors$(EXEEXT): tests/verify_packet_vectors.cpp $(PACKET_SRC) $(PACKET_HDR)
	$(CXX) $(CXXFLAGS) -o $@ tests/verify_packet_vectors.cpp $(PACKET_SRC)

test_packet$(EXEEXT): tests/test_packet.cpp $(PACKET_SRC) $(PACKET_HDR)
	$(CXX) $(CXXFLAGS) -o $@ tests/test_packet.cpp $(PACKET_SRC) $(GTEST_LIBS)

test_crc32$(EXEEXT): tests/test_crc32.cpp $(PACKET_SRC) $(PACKET_HDR)
	$(CXX) $(CXXFLAGS) -o $@ tests/test_crc32.cpp $(PACKET_SRC) $(GTEST_LIBS)

packet-tests: test_packet$(EXEEXT) test_crc32$(EXEEXT) verify_packet_vectors$(EXEEXT)

check-packet: packet-tests
	./test_packet$(EXEEXT)
	./test_crc32$(EXEEXT)
	./verify_packet_vectors$(EXEEXT)

clean:
	$(RM) fielddrop-send fielddrop-recv fielddrop-send.exe fielddrop-recv.exe
	$(RM) test_packet test_crc32 verify_packet_vectors
	$(RM) test_packet.exe test_crc32.exe verify_packet_vectors.exe
