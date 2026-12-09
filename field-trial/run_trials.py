import csv
import hashlib
import re
import subprocess
import time
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
TRIAL_DIR = PROJECT / "field-trial"
EVIDENCE = TRIAL_DIR / "evidence"
EVIDENCE.mkdir(exist_ok=True)

RELAY = Path.home() / "fielddrop-course-testing/FieldDrop_Course_Tools/fielddrop-relay"
RECEIVER = PROJECT / "fielddrop-recv"
INPUT = TRIAL_DIR / "input_32k.bin"

VERSIONS = {
    "before": Path("/tmp/fielddrop-before/fielddrop-send"),
    "after": Path("/tmp/fielddrop-after/fielddrop-send"),
}

SETTINGS = {
    "A": "drop:s2c:ACK:1:first",
    "B": "corrupt:c2s:DATA:1:first",
}

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

expected_hash = digest(INPUT)
rows = []
all_passed = True

for setting_name, rule in SETTINGS.items():
    for phase, sender in VERSIONS.items():
        for trial in range(1, 4):
            number = len(rows)
            receiver_port = 44000 + number * 2
            relay_port = receiver_port + 1
            name = f"{setting_name}_{phase}_{trial}"
            output = EVIDENCE / f"{name}_output.bin"

            print(f"Running {name}...", flush=True)

            receiver_log = open(EVIDENCE / f"{name}_receiver.log", "w")
            relay_log = open(EVIDENCE / f"{name}_relay.log", "w")

            receiver = None
            relay = None
            sender_exit = -1
            receiver_exit = -1
            elapsed_ms = -1
            sender_text = ""

            try:
                output.unlink(missing_ok=True)

                receiver = subprocess.Popen(
                    [str(RECEIVER), str(output), str(receiver_port)],
                    stdout=receiver_log,
                    stderr=subprocess.STDOUT,
                )
                time.sleep(0.25)

                relay = subprocess.Popen(
                    [str(RELAY), str(relay_port), "127.0.0.1",
                     str(receiver_port), "--fault", rule],
                    stdout=relay_log,
                    stderr=subprocess.STDOUT,
                )
                time.sleep(0.25)

                start = time.perf_counter()

                completed = subprocess.run(
                    [str(sender), str(INPUT), "127.0.0.1",
                     str(relay_port)],
                    capture_output=True,
                    text=True,
                    timeout=35,
                )

                elapsed_ms = round(
                    (time.perf_counter() - start) * 1000, 2
                )
                sender_exit = completed.returncode
                sender_text = completed.stdout + completed.stderr

                receiver_exit = receiver.wait(timeout=25)

            except (subprocess.TimeoutExpired, OSError) as error:
                sender_text += f"\nTrial error: {error}\n"

            finally:
                (EVIDENCE / f"{name}_sender.log").write_text(
                    sender_text
                )

                for process in (relay, receiver):
                    if process is not None and process.poll() is None:
                        process.terminate()
                        try:
                            process.wait(timeout=3)
                        except subprocess.TimeoutExpired:
                            process.kill()
                            process.wait()

                relay_log.close()
                receiver_log.close()

            matching = (
                output.exists()
                and output.stat().st_size == INPUT.stat().st_size
                and digest(output) == expected_hash
            )
            passed = sender_exit == 0 and receiver_exit == 0 and matching
            retransmissions = len(re.findall(
                r"Sent packet sequence \d+ \(attempt (?:[2-9]|10)\)",
                sender_text,
            ))

            rows.append({
                "phase": phase,
                "trial": trial,
                "fault_setting": rule,
                "input_file": "input_32k.bin",
                "metric_name": "sender_elapsed_ms",
                "metric_value": elapsed_ms,
                "notes": f"setting={setting_name}",
                "sender_exit": sender_exit,
                "receiver_exit": receiver_exit,
                "retransmissions": retransmissions,
                "sha256_match": matching,
                "result": "PASS" if passed else "FAIL",
            })

            if not passed:
                all_passed = False

            print(
                f"  {'PASS' if passed else 'FAIL'} | "
                f"{elapsed_ms} ms | "
                f"retransmissions={retransmissions}",
                flush=True
            )

with open(TRIAL_DIR / "measurements.csv", "w", newline="") as file:
    writer = csv.DictWriter(file, fieldnames=rows[0].keys())
    writer.writeheader()
    writer.writerows(rows)

print("\nResults saved to field-trial/measurements.csv")
print(f"Input SHA-256: {expected_hash}")
print(f"Overall: {'PASS' if all_passed else 'CHECK FAILURES'}")
raise SystemExit(0 if all_passed else 1)
