# Creator batch verification review

Date: 8 December 2026

## Summary

Eight voices audited.
Five passed strict neural network identity verification.
Three require additional provenance investigation.
No audit execution errors.

## Cori Medium

The Sherpa archive contains the original Bryce Beattie
model trained from scratch for 640 epochs.

The pinned current Piper repository contains a successor
model fine-tuned from Hi-Fi TTS reader 92.

The models differ in weights, graph structure,
phoneme configuration and dataset provenance.

Classification: historical-model-revision-required.

Locate and verify the earlier Piper revision before
approving the Sherpa archive.

## Bryce Medium and John Medium

Both exhibit:

- 349 identical shared initializers.
- Zero changed shared initializers.
- One Piper-only initializer.
- 52 Sherpa-only initializers.
- Piper graph: 6423 nodes.
- Sherpa graph: 2288 nodes.
- Different operator sets and IR versions.

The differences are consistent with graph optimisation
and operator conversion, but equivalence is not proven.

Classification: probable-conversion-requires-verification.

## LJSpeech High

Computational graphs and all 460 initializers identical.

The model card difference concerns the Quality field:
Piper says high; Sherpa says medium.

Classification: verified-model-documentation-discrepancy.

Preserve both original cards and use the pinned Piper
card when preparing the new Across-format archive.

## Distribution

No model or archive is automatically approved by this
technical review.
