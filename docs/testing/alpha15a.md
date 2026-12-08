# Across 0.3.0 Alpha 15a

Date: 8 December 2026
Platform: Sailfish OS AArch64
RPM release: 15.1
Distribution: Internal development

## Installation and migration

PASS: Upgrade from Alpha 14 succeeds
PASS: About page displays Alpha 15a
PASS: Existing settings and history retained
PASS: Existing translation models retained
PASS: Existing neural voices retained
PASS: All eight new voices appear in settings

## Original creator voices

PASS: Cori High generates correct speech
PASS: Original Cori Medium generates correct speech
PASS: Kristin Medium generates correct speech
PASS: Norman Medium generates correct speech
PASS: LJSpeech Medium generates correct speech
PASS: LJSpeech High generates correct speech
PASS: Bryce Medium generates correct speech
PASS: John Medium generates correct speech

## Speech engine regression

PASS: Modern Cori Medium still works
PASS: Existing Sherpa voice still works
PASS: Original and modern Cori remain distinct
PASS: Switching between native Piper voices works
PASS: Switching between Piper and Sherpa works
PASS: Speech speed adjustment works
PASS: Stop playback works
PASS: Cancellation during generation works
PASS: Selected voice retained after restart
PASS: Native Piper speech works in flight mode
PASS: Sherpa speech works in flight mode

## General regression

PASS: Bergamot translation works
PASS: M2M-100 translation works
PASS: Camera OCR works
PASS: Whisper speech recognition works
PASS: No crashes or freezes

Device regression: 30/30 PASS

## Supporting validation

Original creator host synthesis: 8/8
Legacy configuration synthesis: 11/11
Sherpa installer regression: 23/23
Piper installer regression: 24/24
Real archive installation: 8/8

Total recorded Alpha 15 test passes: 104/104

## Limitations

Voice archives were installed manually on the device
after successful production extractor testing on
the development host.

Public catalogue downloads and installations still
require end-to-end testing.

Public distribution remains blocked pending licensing,
attribution and corresponding-source review.
