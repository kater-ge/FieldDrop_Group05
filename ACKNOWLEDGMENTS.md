# Acknowledgments

## AI Assistance —

AI was used as a development and documentation aid for portions of this project.

**Assistance included:**
- Assisting with debugging and reviewing packet validation logic.
- Assisting with the design and preparation of packet-protocol and CRC-32 GoogleTests.
- Helping prepare test documentation, the README, and final-submission planning.
- Assisting with Git troubleshooting and repository management instructions.
- Assisting with receiver implementation, debugging and reviewing packet handling logic.
- Helping with receiver testing, Kathará setup, and verification of transfer results.

**Independent verification:**
- Packet and CRC-32 unit tests were compiled and executed, with recorded results in the `evidence/` directory.
- The five published packet vectors were compared against encoded output from the project's C++ packet implementation.
- Sender and receiver functionality was exercised through local file-transfer tests.
- Tested the receiver in Kathará using the official reference sender.
- Verified all 7 assigned receiver tests and saved the results.

AI suggestions and code were reviewed diligently, and testing, and modification was scrutinized by the group. Required testing for the demonstration was performed individually.

## Course Materials

We used the CPSC 3780 FieldDrop project specification, starter files, published packet vectors, and course-provided testing instructions as the authoritative project requirements.

The instructor-provided reference peers, fault relay, packet injector, and Kathará environment are used for course-required testing where applicable.

## Libraries and Development Tools

- C++17 and the C++ standard library
- POSIX sockets — UDP communication.
- zlib
- GoogleTest — packet and CRC-32 unit testing.
- GNU Make and g++ — compilation and build management.
- Git and GitHub — version control and collaboration.

## Additional Assistance

