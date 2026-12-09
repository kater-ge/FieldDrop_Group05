# FieldDrop Field Trial Results

## Test setup

Date: December 9, 2026
Environment: Ubuntu WSL2, x86_64
Input: input_32k.bin (32,768 bytes)
Generation: Python random.Random(3780).randbytes(32768)

Input SHA-256:
30bc19e4308fccab8d0baaccd4649460ae4759605a0f53e2e130f97d5dae3130

Before version: parent of commit d7b1438
After version: commit d7b1438

The receiver and packet implementation were unchanged.
Both senders were compiled with the same compiler flags.

## Implementation change

The original sender used socket receive timeouts.
The updated sender uses std::chrono::steady_clock and poll()
to enforce a fixed 500 ms ACK deadline per transmission attempt.
Ignored responses can no longer extend that deadline.

## Fault settings

A: drop:s2c:ACK:1:first
   Drops the first ACK for DATA sequence 1.

B: corrupt:c2s:DATA:1:first
   Corrupts the first transmission of DATA sequence 1.

## Measurements

Metric: Sender elapsed time, in milliseconds, measured around
the sender process using time.perf_counter().

Each setting was tested three times before and three times after.

Setting A:
  Before: 574.81, 595.03, 574.89 ms
  After:  572.38, 572.09, 568.21 ms
  Mean before: 581.58 ms
  Mean after:  570.89 ms

Setting B:
  Before: 594.62, 575.92, 579.77 ms
  After:  573.06, 570.22, 573.64 ms
  Mean before: 583.44 ms
  Mean after:  572.31 ms

Overall:
  Mean before: 582.51 ms
  Mean after:  571.60 ms
  Observed decrease: 10.91 ms (1.87%)

## Correctness

All 12 transfers passed.
All sender and receiver exit codes were 0.
All received files matched the input SHA-256.
Each trial required exactly one retransmission.

## Interpretation

Both implementations reliably recovered from the two injected
faults. The updated sender showed slightly lower average
elapsed time, but the sample size was small.

These tests did not specifically simulate a continuous stream
of invalid or unrelated ACK responses. Consequently, they
verify that the deadline fix preserves reliable transfer
behavior, but they do not independently demonstrate its
main timing advantage under continuous invalid responses.

Detailed measurements are in measurements.csv.
Sender, receiver, and relay logs are in evidence/.
