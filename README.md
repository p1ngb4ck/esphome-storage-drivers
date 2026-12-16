# esphome-storage-drivers

## Purpose
Storage drivers for [esphome-storage-interface](https://github.com/p1ngb4ck/esphome-storage-interface): SD cards, NFS,
FTP / FTPS / TFTP, S3, EEPROM / FRAM / MRAM / SPI flash and flash partitions, preferences on a storage or an external
NVS with its guard, firmware updates from a storage, the firmware's YAML embedded.

## How it works
Every driver registers its storage with the storage interface under a mount path (`/sdcard`, `/nfs`, `/ftp`, ...);
every consumer of the interface (file actions, the web server's file browser, players) then works with it. File I/O
runs on the storage interface's worker task. Network storages (`nfs_client`, `ftp`, `s3_client`) connect when the
network is up; `ftp` and `s3_client` take TLS material from `cert_store`. `binary_storage` turns memory chips and
flash areas into raw, LittleFS, key-value or NVS storages; `preferences` and `nvs` build on those.

## Quick start
Chips: ESP32, ESP32-S2, ESP32-S3, ESP32-P4

Needs: [esphome-storage-interface](https://github.com/p1ngb4ck/esphome-storage-interface),
[esphome-esp32-platform](https://github.com/p1ngb4ck/esphome-esp32-platform)

```yaml
external_components:
  - source: github://p1ngb4ck/esphome-storage-drivers@main
    components: [sd_storage, binary_storage, spi]
  - {source: github://p1ngb4ck/esphome-storage-interface@main, components: [storage]}
  - {source: github://p1ngb4ck/esphome-esp32-platform@main, components: [esp32]}
spi: {clk_pin: GPIO18, mosi_pin: GPIO21, miso_pin: GPIO14}
sd_storage: [{type: sd_spi, cs_pin: GPIO13}]
binary_storage: [{type: spi_flash, cs_pin: GPIO5, regions: [{format: littlefs, mount_path: /flash}]}]
```

Use your board's pins. SD-MMC (1 / 4 bit) on ESP32-S3 / -P4 / -S31: `clk_pin`, `cmd_pin`, `data0_pin`... instead
of `type: sd_spi`. `nfs_client`, `ftp`, `s3_client` need a network (esphome-network); `ftp` and `s3_client` also
esphome-cert-store `[cert_store]`.

## Main options
| Option | What it does | Default |
|---|---|---|
| [`sd_storage: type`](CONFIGURATION.md#sd_storage) | `sd_mmc` (S3, S31, P4) or `sd_spi` (every ESP32) | `sd_mmc` |
| [`sd_storage: mount_path`, `cd_pin`](CONFIGURATION.md#sd_storage) | mount point; card detect at runtime | `/sdcard` |
| [`nfs_client: server`, `export`](CONFIGURATION.md#nfs_client) | an NFS v3 export as a network storage | required |
| [`ftp: clients` / `server`](CONFIGURATION.md#ftp) | FTP / FTPS / TFTP clients; FTP (+ TFTP) server | - |
| [`s3_client: endpoint`, `bucket`](CONFIGURATION.md#s3_client) | an S3 bucket as a network storage | required |
| [`binary_storage: regions`](CONFIGURATION.md#binary_storage) | raw, littlefs, kv or nvs parts of a chip | one raw |
| [`preferences: external_nvs`](CONFIGURATION.md#preferences) | flash preferences in an external NVS region | - |
| [`nvs: on_upgrade`](CONFIGURATION.md#nvs) | NVS guard policy after an upgrade | `invalidate_changed` |
| [`firmware_update: path`](CONFIGURATION.md#firmware_update) | firmware image on a storage | - |

## Catalog
- Components (folder on main, configuration):
  - `sd_storage`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/sd_storage),
    [configuration](CONFIGURATION.md#sd_storage)
  - `nfs_client`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/nfs_client),
    [configuration](CONFIGURATION.md#nfs_client)
  - `ftp`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/ftp),
    [configuration](CONFIGURATION.md#ftp)
  - `s3_client`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/s3_client),
    [configuration](CONFIGURATION.md#s3_client)
  - `binary_storage`:
    [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/binary_storage),
    [configuration](CONFIGURATION.md#binary_storage)
  - `spi`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/spi),
    [configuration](CONFIGURATION.md#spi-pins-from-the-nvs)
  - `esp_ldo` (ESP32-P4):
    [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/esp_ldo)
  - `preferences`:
    [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/preferences),
    [configuration](CONFIGURATION.md#preferences)
  - `nvs`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/nvs),
    [configuration](CONFIGURATION.md#nvs)
  - `firmware_update`:
    [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/firmware_update),
    [configuration](CONFIGURATION.md#firmware_update)
  - `store_yaml`: [folder](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main/components/store_yaml),
    [configuration](CONFIGURATION.md#store_yaml)
- Branches ([`main`](https://github.com/p1ngb4ck/esphome-storage-drivers/tree/main) = the whole topic):
  [`pr/sd-storage`][b-sd], [`pr/nfs-client`][b-nfs], [`pr/ftp`][b-ftp], [`pr/ftp-client`][b-ftpc] (stale),
  [`pr/s3-client`][b-s3], [`pr/firmware-update`][b-fw], [`pr/store-yaml`][b-yaml], [`pr/spi-nvs-pins`][b-spi],
  [`pr/binary-storage`][b-bin], [`pr/esp32-nvs-ready`][b-ready], [`pr/esp32-nvs-defaults`][b-def],
  [`pr/esp32-nvs-actions`][b-act], [`pr/preferences-storage`][b-pref], [`pr/nvs`][b-nvs]
- Needed repos: [esphome-storage-interface](https://github.com/p1ngb4ck/esphome-storage-interface) (storage),
  [esphome-esp32-platform](https://github.com/p1ngb4ck/esphome-esp32-platform) (esp32);
  for network storages [esphome-network](https://github.com/p1ngb4ck/esphome-network), for `ftp` / `s3_client`
  [esphome-cert-store](https://github.com/p1ngb4ck/esphome-cert-store) (cert_store)
- USB and optical drives: [esphome-usb-drivers](https://github.com/p1ngb4ck/esphome-usb-drivers)
- All topics together: `github://p1ngb4ck/esphome@dev`

[b-sd]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/sd-storage
[b-nfs]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/nfs-client
[b-ftp]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/ftp
[b-ftpc]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/ftp-client
[b-s3]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/s3-client
[b-fw]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/firmware-update
[b-yaml]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/store-yaml
[b-spi]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/spi-nvs-pins
[b-bin]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/binary-storage
[b-ready]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/esp32-nvs-ready
[b-def]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/esp32-nvs-defaults
[b-act]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/esp32-nvs-actions
[b-pref]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/preferences-storage
[b-nvs]: https://github.com/p1ngb4ck/esphome-storage-drivers/tree/pr/nvs

---

# Detailed version

Storage drivers for the ESPHome storage interface
([esphome-storage-interface](https://github.com/p1ngb4ck/esphome-storage-interface)): SD cards, NFS shares,
FTP / FTPS / TFTP servers (and an FTP / TFTP server on the device), S3 buckets, EEPROM / FRAM / MRAM / SPI flash
chips and flash partitions, preferences on a storage or an external NVS, firmware updates from a storage, and the
firmware's own YAML embedded for recovery. Every storage appears under its mount path (`/sdcard`, `/nfs`, `/ftp`,
...) and works with every consumer of the interface: file actions, the web server's file browser, players.

USB drives and optical drives are in [esphome-usb-drivers](https://github.com/p1ngb4ck/esphome-usb-drivers).

## Examples

An SD card in 4-bit SD-MMC mode (ESP32-S3, ESP32-P4); `storage` comes from esphome-storage-interface, `esp32` from
esphome-esp32-platform, `esp_ldo` (ESP32-P4 only) and the other drivers of the examples below from this repository:

```yaml
external_components:
  - source: github://p1ngb4ck/esphome-storage-drivers@main
    components: [sd_storage, nfs_client, binary_storage, spi, esp_ldo]
  - source: github://p1ngb4ck/esphome-storage-interface@main
    components: [storage]
  - source: github://p1ngb4ck/esphome-esp32-platform@main
    components: [esp32]

storage:

sd_storage:
  clk_pin: GPIO43
  cmd_pin: GPIO44
  data0_pin: GPIO39
  data1_pin: GPIO40
  data2_pin: GPIO41
  data3_pin: GPIO42
```

An NFS share beside it (needs a network, e.g. from [esphome-network](https://github.com/p1ngb4ck/esphome-network)):

```yaml
nfs_client:
  - server: 192.168.1.10
    export: /srv/share
    mount_path: /nfs
```

An SPI flash chip as a LittleFS file system:

```yaml
spi:
  clk_pin: GPIO18
  mosi_pin: GPIO23
  miso_pin: GPIO19

binary_storage:
  - type: spi_flash
    id: extra_flash
    cs_pin: GPIO5
    regions:
      - format: littlefs
        mount_path: /flash
```

Use your board's pins and your server's address.

## More

**[CONFIGURATION.md](CONFIGURATION.md)** has every option of every driver with an example per variant:

- `sd_storage`: SD-MMC (1 / 4 bit) and SPI, card detect, exFAT, actions
- `nfs_client`, `ftp` (FTP / FTPS / TFTP clients, FTP and TFTP server), `s3_client`
- `binary_storage`: I2C EEPROM and FRAM, SPI flash, FRAM and MRAM, 1-Wire EEPROM, flash partitions, NVS partitions;
  regions as raw, LittleFS, key-value or NVS; pre-filled files
- `preferences`: preferences on a storage or an external NVS, export and import
- `spi`: bus pins from the NVS
- `firmware_update`, `store_yaml`

`ftp` and `s3_client` always need `cert_store` from
[esphome-cert-store](https://github.com/p1ngb4ck/esphome-cert-store) (also without TLS); their TLS certificates come
from there.

## Branches

One branch per component or change; `main` contains every branch. Base: ESPHome `dev` at `994a87176f`.

| Branch | Change | Chips | Needs |
|---|---|---|---|
| `pr/sd-storage` | `sd_storage`: SD card, SD-MMC (1 / 4 bit) or SPI | SPI: all; SD-MMC: S3, S31, P4 | `pr/storage` |
| `pr/nfs-client` | `nfs_client`: an NFS export as a network storage | all ESP32 | `pr/storage` |
| `pr/ftp` | `ftp`: FTP / FTPS / TFTP clients, FTP and TFTP server (1) | all ESP32 | `pr/storage`, `pr/cert-store` |
| `pr/s3-client` | `s3_client`: an S3 bucket as a network storage (2) | all ESP32 | `pr/storage`, `pr/cert-store` |
| `pr/firmware-update` | `firmware_update`: main firmware update from a storage (3) | all ESP32 | `pr/storage` |
| `pr/store-yaml` | `store_yaml`: the firmware's YAML embedded and exported to a storage | ESP32, host | `pr/storage` |
| `pr/spi-nvs-pins` | `spi`: bus pins, SPI flash CS and data lines 2 / 3 read from the internal NVS | all ESP32 | - |
| `pr/binary-storage` | `binary_storage`: memory chips and flash areas as storages (4) | all ESP32 | (5) |
| `pr/esp32-nvs-ready` | `nvs_ready`: the default NVS partition formatted when needed (6) | all ESP32 | - |
| `pr/esp32-nvs-defaults` | `add_nvs_default()`: defaults written into an NVS image at build time | all ESP32 | - |
| `pr/esp32-nvs-actions` | NVS browsing and erasing, API actions `nvs_list` / `nvs_erase` | all ESP32 | (7) |
| `pr/preferences-storage` | `preferences`: through the storage interface or an external NVS (8) | ESP32 | (9) |
| `pr/nvs` | `nvs`: the NVS guard (10) | ESP32 | `pr/preferences-storage`, `pr/esp32-nvs-actions` |

1. `pr/ftp`: FTP / FTPS / TFTP clients as network storages, an FTP server and a TFTP server on a storage.
2. `pr/s3-client`: TLS through `cert_store`.
3. `pr/firmware-update`: from a manifest on a storage, non-blocking through the storage worker.
4. `pr/binary-storage`: EEPROM, FRAM, MRAM and SPI flash on I2C / SPI / 1-Wire as raw or file system storages,
   flash partitions, LittleFS regions, NVS regions, pre-fill.
5. `pr/binary-storage` needs `pr/storage`, `pr/spi-nvs-pins`.
6. `pr/esp32-nvs-ready`: formatted when it reports no free pages or a new version.
7. `pr/esp32-nvs-actions` needs `pr/esp32-chip-revision`
   ([esphome-esp32-platform](https://github.com/p1ngb4ck/esphome-esp32-platform)).
8. `pr/preferences-storage`: flash preferences through the storage interface or an external NVS region, optional
   internal NVS, `keep_early`, backup / restore.
9. `pr/preferences-storage` needs `pr/binary-storage`, `pr/esp32-nvs-ready`.
10. `pr/nvs`: what wrote the NVS (meta record), boot check, a policy per result, protected namespaces, actions, state
    sensor; `preferences: nvs_backup_dir`; the `nvs` text platform.

`pr/storage` is in [esphome-storage-interface](https://github.com/p1ngb4ck/esphome-storage-interface),
`pr/cert-store` in [esphome-cert-store](https://github.com/p1ngb4ck/esphome-cert-store); `pr/esp32-nvs-ready` is a
branch of this repository. `firmware_update` and
`binary_storage`'s pre-fill with partition access build on reworked `ota` partition handling that is not published
yet.

All topics together: `github://p1ngb4ck/esphome@dev`. `external_components` replaces components only; the ESPHome
core of the build host stays as installed.

## License

- ESPHome's own files, also where this repository changes them: the [ESPHome License](LICENSE) (MIT for the Python
  code and everything else, GPLv3 for the C++ runtime files).
- New files written for this repository (new components, their code, tests and documentation): MIT,
  [LICENSE-MIT](LICENSE-MIT).
- Third-party code keeps its own licence:
  - `store_yaml/zstddeclib.c`: Zstandard decoder (Meta Platforms), BSD.

## Thanks

Thank you, Mallow ([youkorr](https://github.com/youkorr)) - your SD card component for ESPHome was where
`sd_storage` started. Everyone this project builds on:
[ATTRIBUTIONS.md](https://github.com/p1ngb4ck/esphome/blob/dev/ATTRIBUTIONS.md).

## Branch structure

Every branch holds only this topic's components in `components/` (for `external_components`); the ESPHome core and every other component come from the installed ESPHome or from the topic repos named above. Each `pr/` branch holds one part of this topic and says in its `BRANCH.md` what it is based on.
`main` holds all of them. SI = p1ngb4ck/esphome-storage-interface, CS = p1ngb4ck/esphome-cert-store.

| Branch | Based on |
|---|---|
| `pr/binary-storage` | `pr/spi-nvs-pins`, `pr/storage` of SI |
| `pr/esp32-nvs-actions` | `pr/esp32-chip-revision` of p1ngb4ck/esphome-esp32-platform |
| `pr/esp32-nvs-defaults` | upstream only |
| `pr/esp32-nvs-ready` | upstream only |
| `pr/firmware-update` | `pr/storage` of SI |
| `pr/ftp` | `pr/cert-store` of CS, `pr/storage-write-done` of SI |
| `pr/ftp-client` | `pr/cert-store` of CS (stale branch, not part of `main`'s topic; to be deleted or archived) |
| `pr/nfs-client` | `pr/storage` of SI |
| `pr/nvs` | `pr/esp32-nvs-actions`, `pr/preferences-storage` |
| `pr/preferences-storage` | `pr/binary-storage`, `pr/esp32-nvs-ready` |
| `pr/s3-client` | `pr/cert-store` of CS |
| `pr/sd-storage` | `pr/storage` of SI |
| `pr/spi-nvs-pins` | upstream only |
| `pr/store-yaml` | `pr/storage` of SI |
