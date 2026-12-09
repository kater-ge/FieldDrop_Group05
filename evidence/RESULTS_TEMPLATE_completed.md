# Required test results

## Test environment and reproduction

- Environment: Ubuntu Linux through WSL2; instructor-provided FieldDrop Course Tools v1.0.0.
- Peer combination for all 18 rows: **group sender + group receiver**. The reference-peer runs are documented separately in `evidence/reference-tests/`.
- Source of case outcomes: archived official course-tool runs in `evidence/course-tests/` and `evidence/course_tests_summary.txt`. These are the original archived 18-case runs; the newer post-fix 18/18 pass was verified separately in WSL.
- Reproduction from the course-tools working directory (set `PROJECT` to the absolute path of the project):

```bash
PROJECT=/path/to/FieldDrop_Group05
for n in $(seq 1 18); do
  ./FieldDrop_Course_Tools/scripts/run_case.sh "$n" \
    "$PROJECT/fielddrop-send" "$PROJECT/fielddrop-recv"
done
```

The instructor script creates a unique `/tmp/fielddrop-case-N-*` directory for each run and records sender, receiver, and relay logs. Paths shown below are the archived copies. Normal receivers can remain alive for roughly six seconds after FIN to acknowledge duplicates.

| Test no. | Input file | Peer combination | Relay or injection rule | Expected result | Observed result | Sender exit | Receiver exit | SHA-256 match or failure cleanup | Evidence file |
|---:|---|---|---|---|---|---:|---:|---|---|
| 1 | `tests/empty.bin` (0 B) | Group ↔ group | None | Success (empty file) | PASS — transferred bytes match | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-1-90134/` |
| 2 | `tests/abc.txt` (3 B) | Group ↔ group | None | Success (3-byte file) | PASS — transferred bytes match | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-2-90188/` |
| 3 | `tests/all_bytes.bin` (256 B) | Group ↔ group | None | Success (all byte values) | PASS — transferred bytes match | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-3-90232/` |
| 4 | `tests/kathara_8k.bin` (8,192 B) | Group ↔ group | Delayed DATA sequence 1 (relay trace) | Success (8 KiB, delayed packet) | PASS — transferred bytes match | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-4-90274/` |
| 5 | `tests/max_256k.bin` (262,144 B) | Group ↔ group | None | Success (maximum-size file) | PASS — transferred bytes match | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-5-90319/` |
| 6 | `tests/abc.txt` (3 B) | Group ↔ group | `drop:s2c:ACK:0:first` | Success after HELLO ACK retransmission | PASS — HELLO seq 0 resent | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-6-90379/` |
| 7 | `tests/abc.txt` (3 B) | Group ↔ group | `drop:c2s:DATA:1:first` | Success after DATA retransmission | PASS — DATA seq 1 resent | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-7-90426/` |
| 8 | `tests/abc.txt` (3 B) | Group ↔ group | `drop:s2c:ACK:1:first` | Success after lost DATA ACK; no duplicate bytes | PASS — DATA seq 1 resent; output unchanged | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-8-90471/` |
| 9 | `tests/abc.txt` (3 B) | Group ↔ group | `drop:s2c:FIN_ACK:2:first` | Success after lost FIN_ACK | PASS — FIN resent after lost FIN_ACK | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-9-90535/` |
| 10 | `tests/abc.txt` (3 B) | Group ↔ group | `corrupt:c2s:DATA:1:first` | Success after corrupt DATA is ignored | PASS — corrupt DATA ignored and resent | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-10-90582/` |
| 11 | `tests/abc.txt` (3 B) | Group ↔ group | Duplicate DATA sequence 1 (relay trace) | Success despite duplicate DATA; no duplicate bytes | PASS — duplicate DATA handled correctly | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-11-90627/` |
| 12 | `tests/abc.txt` (3 B) | Group ↔ group | `--inject wrong-session` | Ignore wrong-session packet; transfer succeeds | PASS — injected packet ignored | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-12-90691/` |
| 13 | `tests/abc.txt` (3 B) | Group ↔ group | `--inject wrong-endpoint` | Ignore wrong-endpoint packet; transfer succeeds | PASS — injected packet ignored | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-13-90738/` |
| 14 | `tests/abc.txt` (3 B) | Group ↔ group | `--inject early-fin` | Ignore premature FIN; transfer succeeds | PASS — early FIN ignored | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-14-90783/` |
| 15 | `too-large.bin` (262,145 B) | Group ↔ group | None | Reject oversized input before transmission | PASS — oversized input rejected | 2 | N/A | Input rejected; no transfer/output | `evidence/course-tests/fielddrop-case-15-90828/` |
| 16 | `tests/abc.txt` (3 B) | Group ↔ group | None | Reject existing output; preserve contents | PASS — existing output unchanged | 2 | 2 | Pre-existing output preserved | `evidence/course-tests/fielddrop-case-16-90839/` |
| 17 | `tests/abc.txt` (3 B) | Group ↔ group | `drop:c2s:DATA:1:all` | Exhaust sender attempts; receiver cleans temporary file | PASS — permanent loss fails cleanly | 2 | 2 | No completed output remains after timeout | `evidence/course-tests/fielddrop-case-17-90881/` |
| 18 | `tests/abc.txt` (3 B) | Group ↔ group | `--inject bad-version` | Ignore bad-version packet; transfer succeeds | PASS — bad-version packet ignored | 0 | 0 | Output matches input (course-tool byte comparison) | `evidence/course-tests/fielddrop-case-18-90969/` |

