# Migrating to OpenTrader

OpenTrader is a 100% clean-room standalone trading, safezone, and vehicle-key mod for DayZ.
It natively reads classic admin text configurations so server administrators can switch mods in minutes.

## Quick Migration Steps

1. Remove the old trader mod from your server & client `-mod=` launch parameters and add `@OpenTrader`.
2. Copy the `@OpenTrader\Keys\OpenTrader.bikey` file into your server `keys\` folder.
3. Import `@OpenTrader\extras\OpenTrader\opentrader_types.xml` into your mission `types.xml` (or register it in `cfgeconomycore.xml`).
4. **Config Files (Zero Manual Conversion):**
   - Option A (Recommended): Copy your existing `TraderConfig.txt`, `TraderObjects.txt`, `TraderVariables.txt`, `TraderVehicleParts.txt`, `TraderAdmins.txt` (and any `<OpenFile>` linked files) into `$profile:OpenTrader\`.
   - Option B (Drop-in): Leave them in `$profile:Trader\`. If `$profile:OpenTrader\TraderConfig.txt` does not exist, OpenTrader automatically falls back to `$profile:Trader\`.
5. **Currency & Item Mapping:**
   - OpenTrader provides its own clean-room currency items: `OT_Banknote_1`, `OT_Banknote_5`, `OT_Banknote_10`, `OT_Banknote_25`, `OT_Banknote_50`, `OT_Banknote_100`, `OT_Wallet`, `OT_VehicleKey`, and `OT_RoadCone`.
   - By default (`<AutoMapLegacyItems> yes`), if a config references a currency/utility classname that is not loaded in `CfgVehicles` (e.g., `MoneyRuble1..100`, `TM_Wallet`, `Land_RoadCone`, `VehicleKey*`), OpenTrader automatically maps it to the corresponding `OT_*` item at load time and logs the mapping.
   - To disable auto-mapping (for example, if you use a custom third-party currency mod), set `<AutoMapLegacyItems> no` in `TraderVariables.txt`.

## Supported Directives & Quantity Tokens

- `TraderConfig.txt`: `<CurrencyName>`, `<Currency>`, `<Trader>`, `<Category>`, `<OpenFile>`, `<FileEnd>`
  - Quantity tokens: `*` (max), `N` (exact integer), `V` (vehicle with key), `VNK` (vehicle without key), `M` (magazine), `W` (weapon), `S` (steak/meat, >=50% and not rotten), `K` (duplicate key in hands), `KL` (issue replacement key for last-driven vehicle in bay).
- `TraderObjects.txt`: `<TraderMarker>`, `<TraderMarkerPosition>`, `<TraderMarkerSafezone>`, `<VehicleSpawn>`, `<VehicleSpawnOri>`, `<Object>`, `<ObjectPosition>`, `<ObjectOrientation>`, `<ObjectAttachment>`, `<OpenFile>`, `<FileEnd>`
  - Using `<ObjectAttachment> NPC_DUMMY` registers a static object class as an interactive trader.
- `TraderVariables.txt`: `<BuySellTimer>`, `<VehicleCleanupTimer>`, `<SafezoneTimeout>`, `<SafezoneRemoveAnimals>`, `<SafezoneRemoveInfected>`, `<SafezoneRemoveEAI>`, `<SafezoneShowDebugShape>`, `<TradingDistance>`, `<AutoMapLegacyItems>`
- `TraderVehicleParts.txt`: `<VehicleParts>`, `<OpenFile>`, `<FileEnd>`
- `TraderAdmins.txt`: One Steam64 ID per line.

## Note on Storage / Wipe Safety
Removing any mod whose physical items exist inside `storage_1` causes DayZ to clean up those removed item classes on first boot. Back up `storage_1` before switching mods on a live server.
