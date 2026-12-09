# FieldDrop Fault Trace Explanations

## Test 6 — Dropped HELLO ACK

The relay delivered HELLO sequence 0 but dropped the receiver's acknowledgment at `t_ms=29517815`. Since the sender did not receive the ACK, it retransmitted HELLO sequence 0 at `t_ms=29518340`, approximately 525 ms later. The second acknowledgment was delivered successfully, allowing DATA transmission and FIN/FIN_ACK completion.

**Result:** PASS. The handshake recovered from a lost acknowledgment.

**Evidence:** `evidence/course-tests/fielddrop-case-6-90379/relay.log`

## Test 8 — Dropped DATA ACK

The relay delivered DATA sequence 1 but dropped its acknowledgment at `t_ms=29531641`. The sender retransmitted DATA sequence 1 at `t_ms=29532164`, approximately 523 ms later. The receiver acknowledged the retransmitted packet, and the transfer completed with matching file contents.

**Result:** PASS. The implementation recovered from a lost DATA acknowledgment without producing duplicate output bytes.

**Evidence:** `evidence/course-tests/fielddrop-case-8-90471/relay.log`

## Test 10 — Corrupted DATA

The relay corrupted DATA sequence 1 at `t_ms=29545463`. No valid acknowledgment was returned for that transmission. The sender retransmitted DATA sequence 1 at `t_ms=29545988`, approximately 525 ms later. The retransmission was delivered and acknowledged, followed by successful transfer completion.

**Result:** PASS. Corruption was not accepted as successfully delivered DATA, and retransmission recovered the transfer.

**Evidence:** `evidence/course-tests/fielddrop-case-10-90582/relay.log`

## Summary

These traces demonstrate stop-and-wait retransmission after lost control acknowledgments, lost DATA acknowledgments, and corrupted DATA. In all three cases, retransmission occurred approximately 523–525 ms after the original packet and the course-testing script reported a successful transfer.
