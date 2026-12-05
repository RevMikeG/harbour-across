# Lingua
Native offline-first translation app for Sailfish OS.

## 0.1.0 alpha 1
Native Silica preview with asynchronous offline translation, clipboard, language selectors, cover and locally installed model status. English to German is the verified model direction. Other directions require matching local models. Automatic download, sharing, speech and camera are not implemented yet.

Build with the existing Sailfish SDK and engine:
```sh
sfdk build-shell bash scripts/package-ui.sh
```
The preview reuses the existing engine and models. No text is sent to a server. The launcher icon is an SVG draft; final raster assets and Harbour validation remain outstanding.
