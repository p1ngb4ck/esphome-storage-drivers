# Configuration reference

Every option of the drivers in this repository, with an example per variant. The first steps are in
[README.md](README.md); the `storage:` block and the `storage.*` actions are documented in
[esphome-storage-interface](https://github.com/p1ngb4ck/esphome-storage-interface/blob/main/CONFIGURATION.md).

"Needs our core" below: the part needs the ESPHome core or the package system of
[esphome-package-manager](https://github.com/p1ngb4ck/esphome-package-manager). It works in `p1ngb4ck/esphome` `dev`,
not through `external_components` on a stock ESPHome.

- [`sd_storage`](#sd_storage) - SD cards
- [`network_shares`](#network_shares) - the network shares, with
  [`nfs_client`, `ftp_client`, `s3_client`, `smb_client`](#nfs_client-ftp_client-s3_client-smb_client)
- [`ftp_server`](#ftp_server) - FTP, FTPS and TFTP server
- [`binary_storage`](#binary_storage) - EEPROM, FRAM, MRAM, SPI flash, flash partitions, NVS
- [`preferences`](#preferences) - preferences on a storage or an external NVS
- [`spi`: pins from the NVS](#spi-pins-from-the-nvs)
- [`esp_ldo`](#esp_ldo) - voltage regulators of the ESP32-P4
- [`firmware_update`](#firmware_update)
- [`store_yaml`](#store_yaml)

## `sd_storage`

An SD card as a FAT (or exFAT) file system storage. `type: sd_mmc` (default) uses the SD-MMC host (ESP32-S3,
ESP32-S31, ESP32-P4), `type: sd_spi` an SPI bus (every ESP32, ESP-IDF).

### SD-MMC

Needs our core.

| Option | Default | Description |
|---|---|---|
| `clk_pin` | required | Clock pin. |
| `cmd_pin` | required | Command pin. |
| `data0_pin` | required | Data line 0. |
| `data1_pin`, `data2_pin`, `data3_pin` | - | Data lines 1-3 for 4-bit mode. |
| `mode_1bit` | `false` | Use data line 0 only. |
| `slot` | `0` | SD-MMC slot, 0 or 1. |
| `data_rate` | 40 MHz on the ESP32-P4, else 20 MHz | Bus clock, 400 kHz - 40 MHz. |
| `mount_path` | `/sdcard` | Mount point. |
| `cd_pin` | - | Card detect pin: insert and remove are handled at runtime. |
| `format_on_mismatch` | `false` | Format a card whose file system does not match `file_system`. |
| `file_system` | `auto` | Only with `esp32: ... advanced: enable_exfat: true`: `auto`, `fat32` or `exfat`. |
| `power_ldo` | - | The `esp_ldo` that powers the card: the card waits for it and switches it. |
| `power_ldo_channel`, `power_ldo_voltage` | `-1`, `passthrough` | With `esp_ldo:` in the configuration and no `power_ldo`: the channel the card takes itself. |
| `power_pin` | - | Pin that switches the card's power. |
| `power_pin_inverted` | `false` | Inverted power pin, for a pin set at runtime. |
| `power_cycle` | - | How the card is switched off and on: `at_boot` (`true`), `off_time` (`300ms`), `settle_time` (`0ms`), `retries` after a failed mount (`1`, 0-5). |
| `on_mounted`, `on_inserted`, `on_removed` | - | Automations for the card's state. |

```yaml
sd_storage:
  id: sd_card
  clk_pin: GPIO43
  cmd_pin: GPIO44
  data0_pin: GPIO39
  data1_pin: GPIO40
  data2_pin: GPIO41
  data3_pin: GPIO42
  cd_pin: GPIO45
  on_inserted:
    - logger.log: card inserted
```

### SPI

The card's pins are the SPI bus pins (`clk_pin`, `mosi_pin`, `miso_pin` of `spi:`); only 1-bit mode. The card must be
the only device on its bus. Works on a stock ESPHome with `external_components`.

| Option | Default | Description |
|---|---|---|
| `cs_pin` | required | Chip select. |
| `spi_id` | the only bus | The SPI bus, needed with more than one. It must be a hardware SPI bus. |
| `data_rate` | the bus default | SPI clock. |
| `mount_path`, `cd_pin`, `format_on_mismatch`, `file_system`, `on_*` | | as above |
| `assume_exclusive_bus` | `false` | Without effect: a card always has its bus alone. |

```yaml
spi:
  clk_pin: GPIO18
  mosi_pin: GPIO23
  miso_pin: GPIO19

sd_storage:
  type: sd_spi
  cs_pin: GPIO5
```

### SPI, set at runtime

`type: sd_spi_runtime` (needs our core): a card on a bus of `spi:` with `nvs_pins`, whose pins are set on the device.
Needs `preferences:`.

| Option | Default | Description |
|---|---|---|
| `spi_id` | the only bus | The SPI bus. |
| `cs_pin` | - | Chip select; may be left out and set at runtime. |
| `mhz` | `10` | SPI clock in MHz, 0.4-40. |
| `alternative_to` | - | An `sd_mmc` card with the same `mount_path`: one of the two is used, depending on the board. |
| `mount_path`, `cd_pin`, `format_on_mismatch`, `file_system`, `on_*` | | as above |

`sd_storage.spi_read` (`id`, `on_read`: `card`, `bus`, `cs_pin`, `frequency`, `board_slot`, `state`) and the condition
`sd_storage.spi_bus_usable` (`id`, `bus`) are for a settings page.

### Actions and condition

```yaml
- sd_storage.mount: sd_card
- sd_storage.unmount: sd_card
- sd_storage.list_files:
    id: sd_card
    path: /music
- if:
    condition:
      sd_storage.is_mounted: sd_card
    then:
      - logger.log: card ready
```

## `network_shares`

Needs our core. The list of network shares. A share is a record of the package system, kept in the device's NVS and
entered at runtime; there are no YAML keys for shares. `network_shares:` has no options of its own.

The record's list is `share` of `network_shares`. The package system's commands set and remove it:
`package_record_set` (`name`: `network_shares`, `list`: `share`, `record`: the share's name, `field`, `value`) and
`package_record_remove`. A changed share is unmounted and mounted again.

| Field | Types | Default | Description |
|---|---|---|---|
| `type` | - | required | `nfs`, `ftp`, `tftp`, `s3` or `smb`. |
| `host` | all | required | Host name or address of the server. |
| `mount` | all | required | Mount point on the device (`/nas`). |
| `port` | all | 2049, 21, 69, 443 (80 without TLS), 445 | Server port, in the order of the types. |
| `path` | all but `tftp` | required but for `ftp` | NFS: the export. FTP: the folder on the server. S3: the bucket. SMB: the share's name. |
| `user` / `secret` | `ftp`, `s3`, `smb` | required for `s3` | Login; S3: access key and secret key. |
| `auto` | all | `true` | Connect when the network is up. |
| `uid` / `gid` | `nfs` | `0` | User and group ID the device presents. |
| `tls` | `ftp`, `s3` | `false`, `true` | FTPS (`AUTH TLS`); HTTPS. |
| `tls_ca`, `tls_client_certificate` | `ftp`, `s3` | - | Certificate names of `cert_store`, see [esphome-cert-store](https://github.com/p1ngb4ck/esphome-cert-store/blob/main/CONFIGURATION.md). Without `tls_ca` the built-in CA bundle is used. |
| `region` | `s3` | `us-east-1` | Signing region. |
| `path_style` | `s3` | `true` | `host/bucket/key` addressing; `false` = `bucket.host/key`. |
| `base_path` | `s3` | `/` | A prefix inside the bucket that is the storage's root. |
| `domain` | `smb` | - | Domain of the login. |

| Action / condition | Options |
|---|---|
| `network_shares.mount` / `network_shares.unmount` | `share`: mount or unmount it until the next start. |
| `network_shares.read` | `share`, `on_read` (`state`: -1 unknown, 0 not made, 1 not mounted, 2 mounted, 3 stopping; `reason`). |
| `network_shares.list` | `rows` (1-32 automations, one per share from `offset` on, with `share`, `state`, `reason`, `values`), `fields` (the fields in `values`; `summary` is a ready text), `offset` (`0`), `on_done` (`total`, `shown`). |
| `network_shares.watch` | `on_change`: runs when a share changes. |
| `network_shares.mounted` (condition) | `share` |

```yaml
network_shares:

button:
  - platform: template
    name: Mount NAS
    on_press:
      - network_shares.mount: nas
```

## `nfs_client`, `ftp_client`, `s3_client`, `smb_client`

Need our core. Each mounts the shares of its type from `network_shares` as network storages; none has options of its
own. Use only those you need.

| Component | Share types |
|---|---|
| `nfs_client` | `nfs`: NFS v3 exports |
| `ftp_client` | `ftp`: FTP and FTPS servers; `tftp`: TFTP servers (ESP32 only, no login, no TLS) |
| `s3_client` | `s3`: S3 buckets (AWS, MinIO, Garage, ...), ESP-IDF |
| `smb_client` | `smb`: SMB shares (Windows, Samba), ESP-IDF |

```yaml
package_manager:

network_shares:

nfs_client:

s3_client:
```

## `ftp_server`

Needs our core, and `network_services` of [esphome-network](https://github.com/p1ngb4ck/esphome-network). ESP32 only.
Serves a storage folder over FTP; files go through the storage worker.

| Option | Default | Description |
|---|---|---|
| `root` | `/` | The served folder, a storage path such as `/sdcard`; `/` = every storage. |
| `port` | `21` | Control port. |
| `max_sessions` | `2` | Simultaneous sessions, 1-4. |
| `tls` | `false` | FTPS (`AUTH TLS`). |
| `tls_certificate` | `""` | Name of the certificate and key in `cert_store`, needed for FTPS. |
| `tftp` | - | A TFTP server on the same root: `enabled` (`false`), `port` (`69`), `access` (`read_only`), `max_file_size` (`1MB`, 512 B - 32 MB). |

The users are records of the package system, as the shares are: list `user` of `ftp_server`, with the fields
`password`, `access` (`read_only` (default) or `read_write`) and `root` (the folder the user is limited to).

```yaml
package_manager:

network_services:

ftp_server:
  root: /sdcard
  tftp:
    enabled: true
```

## `binary_storage`

Non-volatile memory chips and flash areas as storages. A list; `type` selects the device. A chip is one storage by
default (raw byte access); `regions` split it into parts, each `raw`, `littlefs` (a file system), `kv` (key-value)
or `nvs` (an ESP-IDF NVS, e.g. for preferences).

| Type (aliases) | Bus | Default model |
|---|---|---|
| `i2c_eeprom` (`eeprom`) | I2C | `AT24C256` |
| `i2c_fram` (`fram`) | I2C | `MB85RC256` |
| `spi_flash` (`flash`) | SPI (single, dual, quad) | `W25Q32` |
| `spi_fram` | SPI | `FM25V10` |
| `spi_mram` (`mram`) | SPI | `MR25H256` |
| `onewire_eeprom` (`onewire`) | 1-Wire | `DS2431` |
| `flash_partition` (`partition`) | the chip's own flash | - |
| `nvs` | the chip's own flash | - |

`spi_fram`, `spi_mram` and `onewire_eeprom` need our core; the other types do not.

### Common options of the chips

| Option | Default | Description |
|---|---|---|
| `id` | - | ID, used by actions and `preferences`. |
| `model` | per type | Known models set capacity, page size and addressing. |
| `capacity` | from the model | Size in bytes (`32kB`, `16MB`). |
| `addressing_bits` | from the model | I2C EEPROM 8/9/10/11/16, I2C FRAM 9/11/16/32, SPI FRAM / MRAM 16/24. |
| `page_size` | from the model | Write page: I2C EEPROM 8-128, 1-Wire 8-32, SPI flash 256. |
| `regions` | one raw region | Parts of the chip, see below. |
| `storage_name` | the type | Name shown in file browsers. |
| `device_node` | `true` with a file browser | Offer the raw side as a device node in file browsers. |
| `device_node_name` | the type | Name of that node. |
| `assume_exclusive_bus` | - | The chip is alone on its bus: its I/O may run on the storage worker's task. |

I2C chips also take `address` (default `0x50`) and `i2c_id`; SPI chips `cs_pin` (required), `spi_id`, `data_rate`,
`spi_mode`.

### SPI flash

| Option | Default | Description |
|---|---|---|
| `erase_size` | from the model | Erase unit: 4096, 32768 or 65536. |
| `jedec_id` | - | Expected JEDEC ID; a different chip is reported. |
| `io_mode` | from the bus | `single`, `dual` or `quad`. A flash on a `type: quad` bus runs in quad mode. |
| `flash_chip` | `generic` | Vendor driver of ESP-IDF's flash layer: `issi`, `gd`, `mxic`, `winbond`, `boya`, `th`. |
| `nvs_cs_pin` | - | Read CS and data lines 2 / 3 from the internal NVS (one firmware for boards with different wiring): `namespace` (required), keys `key` (`spi_flash_cs`), `lines` (`spi_lines`), `data2_pin` (`spi_d2`), `data3_pin` (`spi_d3`). |

### 1-Wire EEPROM

| Option | Default | Description |
|---|---|---|
| `pin` | required | The 1-Wire data pin. |
| `address` | the first device | 64-bit ROM address of the chip. |

### Regions

`size` is a byte size or `remaining` (default; at most one region per chip takes the rest). Regions are laid out in
order.

| Format | Options |
|---|---|
| `raw` | `size`, `label`, `storage_name` |
| `littlefs` | `size`, `mount_path` (default `/<chip id>`), `auto_format` (`true`), `label`, `storage_name` |
| `kv` | `size`, `storage_name` |
| `nvs` | `size`, `label`, `namespace` (`binary_storage`), `storage_name` |

### Flash partition (`flash_partition`)

A LittleFS file system in a partition of the chip's own flash.

| Option | Default | Description |
|---|---|---|
| `partition_label` | required | Partition label in the partition table. |
| `partition_size` | `512kB` | Partition size, at least 4 KB. |
| `mount_path` | `/littlefs` | Mount point. |
| `auto_format` | `true` | Format when the partition holds no file system. |
| `storage_name` | - | Name shown in file browsers. |
| `pre_fill` | - | Files built into the partition image: a list of `source` (a file next to the YAML) and `target` (absolute path in the file system). Together with `allow_partition_access` it needs our core. |

### NVS partition (`nvs`)

| Option | Default | Description |
|---|---|---|
| `partition_label` | required | Partition label. |
| `partition_size` | `64kB` | At least 12 KB. |
| `namespace` | `binary_storage` | NVS namespace, up to 15 characters. |
| `storage_name` | - | Name shown in file browsers. |

### Examples

I2C FRAM, raw:

```yaml
i2c:
  sda: GPIO21
  scl: GPIO22

binary_storage:
  - type: i2c_fram
    id: state_fram
    model: MB85RC256
    address: 0x50
```

I2C EEPROM as a small file system:

```yaml
binary_storage:
  - type: i2c_eeprom
    id: config_eeprom
    model: AT24C256
    address: 0x51
    regions:
      - format: littlefs
        mount_path: /eeprom
```

Quad SPI flash split into an NVS (for preferences) and a file system:

```yaml
spi:
  - id: flash_bus
    type: quad
    clk_pin: GPIO06
    data_pins: [GPIO20, GPIO21, GPIO22, GPIO05]
    interface: spi2

binary_storage:
  - type: spi_flash
    spi_id: flash_bus
    id: extra_flash
    model: MX25L256
    capacity: 32MB
    cs_pin: GPIO23
    data_rate: 40MHz
    flash_chip: mxic
    assume_exclusive_bus: true
    regions:
      - format: nvs
        size: 256kB
        label: nvs_store
        id: custom_nvs
      - format: littlefs
        mount_path: /flash
```

SPI FRAM and MRAM:

```yaml
binary_storage:
  - type: spi_fram
    id: log_fram
    model: FM25V10
    cs_pin: GPIO15
  - type: spi_mram
    id: state_mram
    model: MR25H256
    cs_pin: GPIO16
```

1-Wire EEPROM:

```yaml
binary_storage:
  - type: onewire_eeprom
    id: id_eeprom
    model: DS2431
    pin: GPIO4
```

A partition of the chip's flash with files built in:

```yaml
binary_storage:
  - type: flash_partition
    partition_label: assets
    partition_size: 1MB
    mount_path: /assets
    pre_fill:
      - source: www/index.html
        target: /index.html
```

An NVS partition:

```yaml
binary_storage:
  - type: nvs
    id: settings_nvs
    partition_label: settings
    partition_size: 64kB
```

### Actions

```yaml
- binary_storage.write:
    id: state_fram
    address: 0x0000
    data: [0x01, 0x02, 0x03, 0x04]
- binary_storage.write_byte:
    id: state_fram
    address: 0x0100
    value: 0xFF
- binary_storage.write_string:
    id: state_fram
    address: 0x0200
    value: "hello"
- binary_storage.fill:
    id: state_fram
    value: 0x00
- binary_storage.read:
    id: state_fram
    address: 0x0000
    length: 4
```

Bulk transfers (to and from files) are the `storage.raw_*` actions of the storage interface.

## `preferences`

ESP32 only. Where flash preferences live, and their backup.

| Option | Default | Description |
|---|---|---|
| `external_nvs` | - | The ID of an `nvs` region of a `binary_storage` chip: flash preferences live there. |
| `storage_backend` | `false` | Flash preferences through the storage interface. |
| `use_internal_nvs` | `true` | `false`: the internal NVS is no preferences backend (it is still initialised for WiFi / Bluetooth). |
| `keep_early` | - | Components that read their preferences before storages are up; their preferences stay in the early (RTC) store. |
| `nvs_backup_dir` | - | With `nvs:`: the folder the NVS snapshot taken before a reset at boot is written to (`nvs-<result>-<config hash>.bin`). |
| `initial_settings` | - | A preferences file read once from a storage: its name below the mount point, or `file` and `format` (`kv` or `json`). |

With `external_nvs`, `safe_mode` needs `storage: rtc` for its boot counter, so a failing external chip cannot defeat it.
`use_internal_nvs: false` needs `external_nvs`; preferences read before the external store is up then return
their defaults unless their component is listed in `keep_early`.

```yaml
preferences:
  external_nvs: custom_nvs
  use_internal_nvs: false
```

### `preferences.export` / `preferences.import`

Back up and restore preferences, every entry with its NVS key and type.

| Option | Default | Description |
|---|---|---|
| `path` | - | A file: `format` `kv` (key=value lines) or `json` (needs `json:`). |
| `device` + `address` | - | A raw storage and an address: the entries as stored. |
| `preferences` | all | Only the preferences of these components. |
| `reboot` | `false` | Import only: restart afterwards. |
| `on_done` / `on_error` | - | Automations with the `path`. |

Exactly one of `path` and `device`. Both actions work in the background; the next action runs when the job has ended,
after `on_done` or `on_error`.

```yaml
- preferences.export:
    path: /sdcard/backup/preferences.json
    format: json
- preferences.import:
    path: /sdcard/backup/preferences.json
    format: json
    reboot: true
```

## `nvs`

ESP32 only. The NVS guard: it records which firmware wrote the default NVS partition (namespace `nvs_meta`: config
hash, build time, `esphome: project:` name and version) and checks it at every boot, before any component reads a
value. Without `nvs:` nothing changes.

| Boot result | When |
|---|---|
| `fresh` | No record and no preferences. |
| `adopted` | No record but preferences (NVS written before the guard was added). |
| `same` | The same build. |
| `upgraded` / `downgraded` | Another build: by the project version, else by the build time. |
| `foreign` | Another project name. |
| `corrupt` | The partition cannot be initialised or opened. |

| Option | Default | Description |
|---|---|---|
| `on_upgrade` | `invalidate_changed` | Policy after an upgrade. |
| `on_downgrade` | `invalidate_changed` | Policy after a downgrade. |
| `on_foreign` | `read_only` | Policy for another project's NVS. |
| `on_corrupt` | `reset` | `reset` (formatted) or `keep` (left alone, no NVS this boot). |
| `protected_namespaces` | - | More namespaces kept through a reset. |
| `state` | - | A text sensor: result, policy, entries, unreadable entries. |
| `on_check` | - | Automation after each check; `result` and `state` as strings. |

Policies: `keep` (nothing changes), `invalidate_changed` (preferences whose stored size differs from this build's are
erased after setup; everything else stays), `read_only` (preferences are read, never written), `reset` (formatted,
protected namespaces written back), `reset_all` (formatted).

Protected namespaces: `nvs.net80211` (Wi-Fi), `phy` (RF calibration), `bt_config.conf` and `nimble_bond`
(Bluetooth bonds), `connected_bda` (`a2dp_source`), every namespace of a `spi: nvs_pins`, `i2s_audio: nvs`,
`network: name_from_nvs` and `improv_serial: identity` block, and `protected_namespaces`.

Nothing is erased without a policy or an action saying so. Buffers (the snapshot, the list of preferences) are
taken per use - PSRAM first, internal RAM without PSRAM - and freed when done.

```yaml
nvs:
  on_upgrade: invalidate_changed
  state:
    name: NVS state

preferences:
  nvs_backup_dir: /sdcard/backup/nvs
```

### Actions

| Action | Options | What |
|---|---|---|
| `nvs.check` | - | Reads every entry, publishes the state, runs `on_check`. |
| `nvs.invalidate` | `namespace`, `key` (empty: the whole namespace) | Erases a key or a namespace. |
| `nvs.reset` | `keep_protected` (`true`), `reboot` (`true`) | Formats the partition. |
| `nvs.request` | `policy` | A policy applied once at the next boot (for example before flashing another firmware). |
| `nvs.backup` | `path` | Every entry to a file (the boot snapshot if one is held). Needs `storage:`. |
| `nvs.restore` | `path`, `protected_only` (`false`), `reboot` (`true`) | Writes a backup back. Needs `storage:`. |

```yaml
- nvs.request:
    policy: reset
- nvs.backup:
    path: /sdcard/backup/nvs/now.bin
```

## `spi`: pins from the NVS

ESP32 only; needs our core. A bus's pins are read from the internal NVS at boot (one firmware for boards with
different wiring); `clk_pin`, `mosi_pin` and `miso_pin` may then be left out.

| Option | Default | Description |
|---|---|---|
| `nvs_pins.namespace` | required | NVS namespace of the keys. |
| `nvs_pins.clk_pin` / `mosi_pin` / `miso_pin` | `spi_clk` / `spi_mosi` / `spi_miso` | Keys of the bus pins. |
| `nvs_pins.data2_pin` / `data3_pin` | `spi_d2` / `spi_d3` | Keys of data lines 2 and 3 (quad). |
| `nvs_pins.lines` | `spi_lines` | Key of the number of data lines. |

```yaml
spi:
  - id: flash_bus
    clk_pin: GPIO06
    mosi_pin: GPIO20
    miso_pin: GPIO21
    nvs_pins:
      namespace: board
```

With the keys `clk_pin: clk`, `mosi_pin: mosi` and `miso_pin: miso` in `nvs_pins`, and `preferences:`, the pins can be
set on the device:

| Action | Options |
|---|---|
| `spi.bus_save` | `bus` (the bus's ID), `clk`, `mosi` (GPIO numbers), `miso` (`-1` = none), `on_saved`, `on_error` (`error`). |
| `spi.bus_remove` | `bus`, `on_removed`, `on_error`. |
| `spi.bus_read` | `bus`, `on_read` (`clk`, `mosi`, `miso`, `board`, `configured`), `on_error`. |

## `esp_ldo`

ESP32-P4: the chip's adjustable voltage regulators, as in ESPHome, with these changes.

| Option | Default | Description |
|---|---|---|
| `channel` | `0` | The regulator's channel; `0` = none, for a channel set at runtime. |
| `voltage` | `2.7` | Output voltage or `passthrough`. |

The actions `esp_ldo.turn_off` and `esp_ldo.turn_on` (the ID) switch a regulator.

## `firmware_update`

Updates the main firmware from a file on a storage, non-blocking (the image is read through the storage worker), with
an optional JSON manifest (version, name, summary, MD5). Needs our core: the `ota` changes of esphome-package-manager.

| Option | Default | Description |
|---|---|---|
| `path` | - | Default image path (`/sdcard/firmware.bin`). |
| `allow_partition_access` | `false` | ESP32: images that also carry partition table and data partitions. |

Plus the options of ESPHome's OTA platforms (`on_begin`, `on_progress`, `on_end`, `on_error`, ...).

```yaml
firmware_update:
  id: sd_update
  path: /sdcard/update/firmware.bin

button:
  - platform: template
    name: Update from SD
    on_press:
      - firmware_update.flash: sd_update
```

## `store_yaml`

Embeds the compressed YAML in the firmware so a device can give its configuration back.

| Option | Default | Description |
|---|---|---|
| `include_secrets` | `false` | Embed `!secret` values; otherwise they are replaced by a fill-in skeleton. |
| `allow_unencrypted` | `false` | Allow `store_yaml` with an unencrypted API (anyone on the network could read the YAML). |

```yaml
store_yaml:

button:
  - platform: template
    name: Export YAML
    on_press:
      - store_yaml.export_to_storage:
          path: /sdcard/config.yaml
```

`raw: true` on the action writes the compressed blob as it is. The export works in the background; `on_done` or
`on_error` (`path`) and the next action run when all files are closed.
