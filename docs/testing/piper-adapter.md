# Across — Native Piper adapter validation

Date: 8 December 2026
Platform: Sailfish OS AArch64
Piper: 1.9.0
ONNX Runtime: 1.28.2

## Regression tests

PASS: Cold synthesis
PASS: Repeated synthesis
PASS: Slow speech
PASS: Fast speech
PASS: Speech speed changes audio duration
PASS: Cancellation before inference
PASS: Cancellation during synthesis
PASS: Recovery after cancellation
PASS: Switch to German voice
PASS: Switch back to English voice
PASS: Synthesis after cache cleared
PASS: Missing model rejected
PASS: Recovery after invalid model

Passed: 13/13

## Performance

Cached synthesis: 0.330598 seconds
Cold/warm speed ratio: 4.48425
Slow synthesis: 0.577368 seconds
Fast synthesis: 0.239858 seconds
Interrupted synthesis: 0.168442 seconds
Cancellation requested after 0.100 seconds
Voice switching: 1.23528 seconds
Switching back: 1.28065 seconds
Synthesis after cache clear: 1.30147 seconds
Recovery after invalid model: 1.37897 seconds

## Conclusion

The native Piper adapter successfully implements
the existing Across TTS interface.

Single-model caching significantly reduces
repeated speech generation latency.

Cooperative cancellation and recovery work
on the target device.

## Limitations

Cancellation is cooperative between inference chunks.
Peak memory and sustained performance remain untested.
Coexistence with Sherpa in the application process
has not yet been validated.

Public distribution approval remains outstanding.
