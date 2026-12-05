# Lingua 0.2.0 Beta

Lingua's first public beta is based on the tested Alpha11e1 feature set. The experimental speech synthesis integration is excluded, including its voices, build dependencies and Audio permission. Speech recognition is not included.

## Features

- Native offline neural text translation with dedicated language packs and optional 100-language universal pack.
- Direct translation without an intermediate language.
- Camera and gallery image translation, downloadable OCR models for 49 languages, editable recognised text, rotation, cropping and optional contrast enhancement.
- SHA-256 verification for newly downloaded OCR models.
- Optional local history, searchable favourites, and local language-pack management.
- Sailjail Internet, Pictures and Camera permissions.

## Before publishing

1. Build the AArch64 RPM using the documented SDK target.
2. Check the package version, dependencies, contents and absence of speech assets.
3. Install over Alpha11e1 and confirm saved settings, language packs and history remain available.
4. Test a clean install if practical; exercise dedicated and universal translation, camera, image import, OCR download, cropping, rotation and history.
5. Test offline after installing models.
6. Run the Harbour validator and document any findings. Do not describe this beta as Harbour-approved.
7. Complete repository-level licensing and redistribution review before distributing public binaries; bundled components and individual models retain their own licences.
8. Publish a GitHub prerelease with the tested RPM and its SHA-256 checksum, after resolving distribution prerequisites.

The beta is not a stable release. Translation and recognition accuracy vary by language, text and image quality.

## Validation status

The maintainer reports successful Harbour validation of the 0.2.0-1 AArch64 RPM and successful device testing. The final qmake dependency correction is committed as f18d0cbc810434a8f51e91a4cf3861b14b6a3156. Store approval is not implied. Licence review and public distribution remain pending.

Release 2 includes the approved MPL-2.0 application licence and expanded notices. Revalidation and inspection of the actual binary/source distribution are required before publication.
