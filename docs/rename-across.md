# Across 0.3.0 Alpha 8

Formerly Lingua (the project by Mike Green). New application package, executable, desktop file, icon, QML entry point and Sailjail identity: harbour-across / uk.thegreens.Across. Private libraries are installed as libacross-*.so; existing internal engine build targets and exported lingua_* C symbols are deliberately unchanged. The model-hosting repository and published 0.2.0 artifacts retain their existing names.

## Migration

Across does not automatically read another application's sandbox or delete its files. Close both apps. Before first launch, inspect the old app's data and configuration directories from the phone's user terminal. The expected directories are ~/.local/share/uk.thegreens/Lingua, ~/.config/uk.thegreens/Lingua.conf and the historical ~/.local/share/harbour-lingua. Copy only verified data belonging to Mike Green's Lingua, not another app with a similar name. Copy to the corresponding Across paths without overwriting existing data; use the terminal migration script after checking its paths. Keep the old application and backups until models, history, settings and speech voices have been verified. Do not migrate cache or disable Sailjail. If paths differ on a specific device, inspect them before copying.

Internal Alpha 8 only; licensing and corresponding source gates are still open.
