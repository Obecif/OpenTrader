# OpenTrader

An independently developed trading, safe-zone and vehicle-key mod for DayZ servers, maintained by **Obecif**.

OpenTrader provides a configurable in-game economy and supports classic text-based trader configurations to help server administrators migrate existing setups.

## Features

- Configurable traders, categories, prices and currencies.
- Buy and sell transactions, inventory handling and item previews.
- Original currency denominations, wallet, vehicle keys and road cone assets.
- Vehicle purchases, key services and vehicle cleanup.
- Configurable safe zones and trader world objects.
- Client/server catalog synchronization and in-game notifications.
- Server and transaction logs, plus an administrator catalog-reload command.
- Legacy configuration parsing and optional mapping of missing legacy item classes.

## Source version

The included mod declares version **1.7.4** in `OpenTrader/config.cpp`. This repository contains pre-packaging source and game-ready assets, not a signed PBO distribution.

## Build and installation

1. Install DayZ Tools and configure the project drive using the tools appropriate for your DayZ installation.
2. Place the `OpenTrader/` source directory on the project drive at the addon prefix `OpenTrader`.
3. Pack the addon with Addon Builder or your equivalent DayZ build workflow into `@OpenTrader/Addons/OpenTrader.pbo`.
4. Sign the PBO for multiplayer distribution if required; distribute the public key to the server and keep the private signing key private.
5. Load `@OpenTrader` on the server and clients. Configure the trader files under the server profile directory `OpenTrader`.
6. Test on a staging server before deploying to production.

The archive does not include signing keys, packed releases, map-specific trader configuration examples, or the economy XML mentioned in the migration guide. These must be supplied or generated for your deployment. Build and runtime compatibility have not been independently tested for this repository preparation.

See [the migration guide](OpenTrader/MIGRATION.md) for supported directives, legacy configuration handling and storage backup precautions. Back up your server profile and mission storage before replacing another mod.

## Repository layout

- `OpenTrader/config.cpp` — addon metadata and item definitions.
- `OpenTrader/scripts/3_Game/` — configuration, data models and shared constants.
- `OpenTrader/scripts/4_World/` — trader UI, transactions, networking, inventory, vehicles and safe zones.
- `OpenTrader/scripts/5_Mission/` — client and server mission integration.
- `OpenTrader/gui/`, `models/`, `data/`, `anims/` — mod assets.
- `OpenTrader/stringtable.csv` — localization.

## Contributing

Bug reports and contributions are welcome. Include the DayZ version, OpenTrader version, relevant logs, reproduction steps and other installed mods. Remove Steam IDs, private server information and credentials before sharing logs. Test changes in a local or staging environment.

## License

OpenTrader is released under the [MIT License](LICENSE), including the original assets supplied in this source archive. DayZ itself and its proprietary game/tool files are not included or licensed by this project. OpenTrader is an independent community project and is not affiliated with Bohemia Interactive.
