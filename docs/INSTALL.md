# Installation guide — CFS RFID ESP32-C6 / ESP32-S3

This guide covers first-time setup and migration to OTA-capable firmware. You will need to **assemble and wire the electronics**, install Arduino software and use **USB for the first flash**. Once the dual-OTA partition layout is installed, later compatible application updates can be uploaded through the reader’s web interface.

**Start here:** [Project overview and photos](../README.md) · [Wiring diagram (PDF)](Wiring_Reference.pdf) · [Printable enclosure](../enclosure_stls/) · [Security notes](SECURITY.md)

> **IMPORTANT — upgrading from v1.0.1 or earlier:** Web updates require a **dual-OTA partition layout**. The first installation of this layout **requires USB** and can make the reader’s existing **LittleFS database and settings inaccessible or cause them to be formatted**. Before flashing, use **Database Updater → Download Database** to save `material_database.json` and record your access-point, Wi-Fi and printer configuration. Restore your data after the USB migration. **Do not upload the OTA `.bin` to an old No OTA installation.** See [the migration procedure](#moving-an-existing-reader-to-web-firmware-updates).

## Board compatibility

This guide's detailed wiring table and primary upload settings use the **hardware-tested Seeed XIAO ESP32-C6**. For the contributor-tested **ESP32-S3 Super Mini and ESP32-S3-Zero**, follow the dedicated [ESP32-S3 installation and wiring guide](ESP32_S3.md), which includes the pinout, Arduino settings and contribution credit to [darklight72](https://github.com/darklight72) ([PR #6](https://github.com/gavrd7/CFS-RFID-ESP32/pull/6)). For other ESP32-C6 variants, use the **Generic Source** ZIP (source only; no precompiled generic firmware) and follow [Generic ESP32-C6 setup](GENERIC_ESP32C6.md) instead of copying XIAO GPIO numbers. The generic package includes **pre-populated GPIO numbers matching the tested XIAO wiring**. Before flashing, compare them against your board's pinout and connections; change only those that differ in `board_config.h`. Check the actual board selection and flash/OTA partition layout as well. No GPIO editing is needed if the defaults really match your hardware. **Never flash the XIAO OTA binary on a non-XIAO board, including an ESP32-S3.**

## 1. Collect the parts

| Part | Purpose |
| --- | --- |
| **Seeed Studio XIAO ESP32-C6** | Hardware-tested reference controller for the reader, screen, web interface and printer connection. Other C6 and S3 board options are described in the linked board-specific guides. |
| **MFRC522 / RC522 RFID module** | Reads and writes compatible RFID tags |
| **1.54-inch ST7789 SPI TFT, 240 × 240** | Colour status display |
| Jumper wires / suitable soldered connections | Connects the boards |
| USB data cable | Powers the XIAO and uploads firmware |
| **MIFARE Classic 1K RFID tag** | For initial read testing; have a spare for write testing |
| Optional buzzer, printed enclosure and fixings | Finishes the standalone reader |

The enclosure includes a front shell, back shell, screen retainer, optional XIAO retainer and a ready-to-print **3MF**. See [the enclosure instructions in the README](../README.md#3d-printable-enclosure).

### Connect the hardware

**Power off the XIAO before changing wiring.** The RC522 is a **3.3 V** device; do not connect its logic to 5 V. Both the RC522 and TFT share the SPI clock and data wires, but **each has its own chip-select pin**.

| XIAO ESP32-C6 | RC522 | ST7789 TFT | Notes |
| --- | --- | --- | --- |
| 3V3 | 3.3V | VCC (if your module supports 3.3 V) | Confirm your exact TFT module's supply requirements |
| GND | GND | GND | Common ground |
| D8 / GPIO19 | SCK | SCL / SCK | Shared SPI clock |
| D10 / GPIO18 | MOSI | SDA / DIN | Shared SPI data to peripherals |
| D9 / GPIO20 | MISO | — | RC522 data back to controller |
| D3 / GPIO21 | SDA / SS / CS | — | RC522 chip select |
| D2 / GPIO2 | RST | — | RC522 reset |
| D4 / GPIO22 | — | CS | TFT chip select |
| D5 / GPIO23 | — | DC | TFT data/command |
| D6 / GPIO16 | — | RST / RES | TFT reset |
| D1 / GPIO1 | — | — | Optional buzzer signal |

**TFT backlight (BL/BLK):** The tested build powered its backlight from 3V3, but the module's current-limiting arrangement has **not** been independently verified. Check your particular display board before copying that connection. See the [complete wiring reference](Wiring_Reference.pdf).

**Do not use GPIO3 or GPIO14** for other accessories in this build; these pins are reserved for the XIAO's antenna RF switch.

## 2. Install Arduino IDE

1. Download and install **[Arduino IDE](https://www.arduino.cc/en/software)** for your operating system.
2. In Arduino IDE, open **File → Preferences** (or the equivalent preferences menu).
3. In **Additional Boards Manager URLs**, ensure the Espressif ESP32 boards package index is configured using the official [Espressif Arduino-ESP32 instructions](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html).
4. Open **Tools → Board → Boards Manager**, search for **esp32**, and install **esp32 by Espressif Systems**. The working project used an ESP32 Arduino core from the **3.3.x** series.
5. Connect the development board with a **USB data cable**, not a charge-only cable. Select the **appropriate board definition** under **Tools → Board** (XIAO ESP32-C6 for the reference device, ESP32-S3 for the S3 variants), then select the serial port under **Tools → Port**.

If you cannot see the board or port, try another data cable and check that the correct ESP32 package is installed.

## 3. Install the required libraries

In Arduino IDE open **Tools → Manage Libraries** (or **Sketch → Include Library → Manage Libraries**, depending on IDE version) and install:

- **Adafruit NeoPixel**
- **Adafruit GFX Library**
- **Adafruit ST7735 and ST7789 Library**

The project also requires **libssh_esp32**, including its compatible **libssh** headers/dependencies, for its printer connection. This dependency is **not bundled** with the repository. Use a version compatible with the selected ESP32 Arduino core and board. GitHub Actions currently builds using **ESP32 core 3.3.3** and **LibSSH-ESP32 5.10.0**; use these versions as a reference if local builds encounter dependency issues.

**Do not install a second copy of MFRC522 or AES over the project sources:** the sketch already includes those sources inside `firmware/CFS_RFID_XIAO_C6_TFT/src/`.

## 4. Open and configure the firmware

Open this file in Arduino IDE:

`firmware/CFS_RFID_XIAO_C6_TFT/CFS_RFID_XIAO_C6_TFT.ino`

The entire **`CFS_RFID_XIAO_C6_TFT` folder** must remain together; the sketch depends on local header files, web page source and other code under `src/`.

Near the start of the sketch you will find settings similar to:

```cpp
String AP_SSID = "CFS_RFID_Setup";
String AP_PASS = "CHANGE_ME_123";
String WIFI_SSID = "";
String WIFI_PASS = "";
String WIFI_HOSTNAME = "cfs-rfid";
String PRINTER_HOSTNAME = "";
bool AP_ENABLED = true;
```

What these mean:

- **AP_SSID / AP_PASS:** the Wi-Fi network and password that the device creates when access-point mode is enabled. **Choose a new, strong AP password before use.**
- **WIFI_SSID / WIFI_PASS:** your existing Wi-Fi name and password, if you want the device to join your network. They can initially be left blank while using setup AP mode.
- **WIFI_HOSTNAME:** the device's local network hostname.
- **PRINTER_HOSTNAME:** your compatible printer's address or hostname. Leave this empty until you're ready to configure printer functions.
- **AP_ENABLED:** enables or disables the device's own Wi-Fi access point. Keep it **true** for first-time setup so you have a way to reach the web page.

**Printer SSH credentials:** The release binary does not include your printer’s private root password. After installing the OTA-capable firmware, enter it under **Settings → Printer SSH Password** and save. This is especially important when upgrading from a sketch with a compiled-in password: the compiled value cannot be carried into a publicly built binary. The setting is saved in `/config.ini` and was confirmed to survive a subsequent OTA update. Leave the field blank in later settings changes to retain the saved password. **Do not publish credentials in commits, logs or screenshots.** The password is stored as plaintext in LittleFS and submitted over unauthenticated local HTTP: use only a trusted, isolated network.

> **Printer SSH password compatibility ([Issue #2](https://github.com/gavrd7/CFS-RFID-ESP32/issues/2)):** A contributor reported LibSSH-ESP32 authentication failures with a backslash (`\`) in the root password, even though their diagnostic reported the correct `0x5C` byte reaching the library. A separate K2 test successfully connected and pulled the material database with a trailing backslash, so this is **not a universal restriction**. When entering a password in the web Settings field, type the **literal password** normally; no C++ string escaping is required. If authentication fails, verify printer SSH access and saved settings. This applies only to printer SSH credentials, not Wi-Fi or AP passwords.

**Settings stored on the board can override the sketch's starting defaults.** When troubleshooting an existing device, check the web configuration and stored `/config.ini` values as well.

## 5. Choose Arduino upload settings

The table below is for the **XIAO ESP32-C6 reference board**. For ESP32-S3 Super Mini and Zero, use the [S3-specific settings](ESP32_S3.md#arduino-ide-setup) provided by the contributor instead.

In **Tools**, choose the equivalent settings for your installed ESP32 core:

| Setting | Value |
| --- | --- |
| Board | **XIAO_ESP32C6** |
| USB CDC On Boot | **Enabled** |
| Flash size | **4 MB** |
| Partition scheme | **Custom `partitions.csv` from the sketch folder (two OTA app slots + LittleFS)** |
| PSRAM | **None** |
| Erase All Flash Before Sketch Upload | **Disabled** when updating a configured device |
| Serial Monitor baud | **115200** |

Other menu labels may vary with your ESP32 core version.

Click **Verify** (✓) to compile first. If successful, click **Upload**. Watch the IDE output for completion, then open **Serial Monitor** at **115200 baud**.

**Important for existing devices:** the sketch calls `LittleFS.begin(true)`, which means a LittleFS mount failure can result in formatting the filesystem. Do not assume `Erase All Flash: Disabled` guarantees stored configuration survives every failure or partition-layout change. Back up settings before reflashing or changing partition schemes.

### Moving an existing reader to web firmware updates

**This is a one-time, potentially destructive filesystem migration.** Firmware **v1.0.1 and earlier** used **No OTA (2MB APP / 2MB SPIFFS)**, which cannot accept an OTA application update. The new `partitions.csv` for the **4 MB XIAO ESP32-C6** has two 0x1B0000-byte application slots and a 0x90000-byte LittleFS-compatible data partition. **The filesystem moves to a different offset and size. Existing files are not migrated automatically, and `LittleFS.begin(true)` can format an unmountable filesystem. Treat settings and local database contents as at risk of loss.**

1. **Back up before flashing.** On the existing reader, open **Database Updater → Download Database** and save the downloaded `material_database.json` somewhere safe. Record the AP/Wi-Fi SSIDs, passwords, hostname, printer address and any custom entries. The JSON backup does **not** include all of these settings.
2. **Prepare the complete sketch** from this release, including its `partitions.csv`. Select the XIAO ESP32-C6 with 4 MB flash; verify the custom partition layout is actually used and the application is no larger than its 0x1B0000-byte slot. Do not flash just the OTA application `.bin` to the old layout.
3. **Flash once over USB** to install the new partition table and firmware. The old local database/configuration may be lost or reformatted; this is an expected migration risk, not a normal OTA behaviour. Keep the USB cable available for recovery.
4. **Restore the reader configuration** through Settings (Wi-Fi/AP, hostname, printer host/IP). Enter the printer root password under **Settings → Printer SSH Password** and save; a publicly compiled image cannot contain the password from your old private sketch.
5. **Restore the local database** with **Database Updater → Select file → Update Database** using your saved JSON. Alternatively, **Review replacement from printer** can restore the printer’s current material list, but **may not recover custom entries stored only on the reader**. Confirm the entries before continuing.
6. **Test ordinary OTA updating.** In **Settings → Firmware Updater**, upload only the **`CFS-RFID-XIAO-ESP32C6-OTA.bin`** application image from a successful tagged release or Actions artifact. After the successful flash and restart, verify the local database, printer SSH password and Wi-Fi settings are retained.

**After migration:** Use **only the application OTA `.bin`** for web updates — never a bootloader, partitions, filesystem, merged-flash or arbitrary ESP32 binary. Ordinary OTA writes an inactive application partition, so it should **preserve the separate LittleFS data partition**. Hardware testing confirmed OTA upload/reboot and retention of the saved printer SSH password; the reader’s material database was also restored after the initial USB migration. OTA remains manual, cannot change the partition layout and does not guarantee automatic rollback.

> **Security:** The device's web interface, including its firmware upload endpoint, is currently intended **only for a trusted local network** and has no verified authentication. Anyone who can access that endpoint may be able to install arbitrary firmware. Never expose it directly to the internet or an untrusted LAN. **OTA does not currently provide signed-firmware verification or guaranteed rollback.**

### Build assets from GitHub Actions

The `Build ESP32-C6 / ESP32-S3 firmware and release assets` workflow compiles **XIAO and generic ESP32-C6, plus Waveshare, Super Mini and generic ESP32-S3 profiles**. It packages the **tested XIAO OTA application binary**, a versioned XIAO Arduino sketch ZIP, **editable generic ESP32-C6 and ESP32-S3 Super Mini / Zero source-only ZIPs**, the **XIAO wiring reference PDF**, **`enclosure_stls.zip`** (including the XIAO enclosure 3MF), and **SHA-256 checksums for every asset**. It takes the wiring and enclosure files from the same repository commit used to build the firmware, so releases automatically include revisions when those files change. Source code is also available from GitHub. Tagged `v*` releases attach these files when the build passes. The build is pinned to ESP32 core 3.3.3 and LibSSH-ESP32 5.10.0; it must pass CI and be hardware-tested before relying on release binaries. **If compilation fails or the binary is too large, no OTA binary should be published.**

The embedded web interface does not require a separate LittleFS filesystem upload. The public OTA `.bin` remains **XIAO ESP32-C6 only**; other boards must compile their own board-compatible firmware. Both source-only ZIPs contain the shared sketch and the relevant board setup documentation.

## 6. Connect to the web interface

With the starting configuration above:

1. Power the XIAO and let it start.
2. On your phone or computer, look for the Wi-Fi network **`CFS_RFID_Setup`**.
3. Connect using the **AP password you configured** in the sketch. You may see a warning that this Wi-Fi network has no internet; that's normal for a standalone device.
4. In a browser, go to **[http://10.1.0.1](http://10.1.0.1)**.
5. You should see the CFS RFID web interface, where you can configure networking and use the reader.

If the device has already been connected to your home Wi-Fi, it may also be available via its configured local hostname (for example `http://cfs-rfid.local`) or its assigned local IP address. mDNS `.local` names depend on your device/network; if that address doesn't work, check the IP printed in the **Serial Monitor** or shown in your router.

**Do not disable the setup AP until you've confirmed you can reach the web interface on your usual network.** You can manage the network settings from the web interface once connected.

![Web interface home](../screenshots/web-ui-home.PNG)

## 7. Test reading a tag (safe first test)

Do **reading first**, before testing writes or printer synchronisation.

1. Open the device's web interface and confirm it is responsive.
2. Present a known **MIFARE Classic 1K** tag close to the RC522 antenna. In passive mode, the display should show any information the firmware can recognise.
3. In the browser choose **Read Tag**, then present the tag again. Look for a read result or error message.
4. Remove the tag before trying another scan. The firmware is designed to avoid repeated operations on a continuously held tag.

The TFT may show the filament name, colour and UID when that information is available. Custom names depend on the display-name cache being populated.

![Read prompt on display](../images/tag-read.JPG)

### Test writing only after reading works

Use a **spare/disposable tag**, not one you depend on for a spool.

1. Select the intended filament/material and colour in the web UI.
2. Choose **Write Tag** explicitly.
3. Present the spare tag once and check the completion message.
4. Remove the tag and **read it back** to verify the expected details.

Writing is **not automatic** in passive mode. If the result is unexpected, stop rather than repeatedly attempting writes.

## Using Spoolman

### Connect the reader

Open the spool icon next to the settings cog. In **Spoolman → Settings**, enter the server URL, including HTTP or HTTPS. Choose **Test and enable** and save the settings. The reader must be able to reach the server. Opening Spoolman reconnects to the saved address. Clear the URL and save to forget it.

Enable **Look up tags with the browser closed** if you want passive scans sent to the server for display on the reader. Disconnecting the page leaves this option active. Turn it off and save to stop standalone lookups.

### Spoolman-NG API token

API token support requires CFS RFID v2.1.0 or later. If the authentication selector is missing after an update, check the firmware version and reload the reader page. Existing unauthenticated connections need no changes.

The reader settings page uses local HTTP. Use a private, trusted network and keep the reader off the public internet. Anyone with reader access can use its enabled Spoolman operations. The ESP32 stores the credential in NVS with the server address. Treat physical access and flash backups as sensitive. The settings response only tells the page whether a token exists.

1. For a server without authentication, leave **Authentication** set to **None**. Existing saved URLs continue to work.
2. For Spoolman-NG, select **Disconnect** first if connected. Enter the final HTTPS address, including any proxy subpath, such as `https://inventory.example.org/spoolman`. Omit `/api/v1`. Redirects are refused.
3. Select **API token** and enter only the value of `SPOOLMAN_API_TOKEN`. Keep the signing secret and account password private. **Test and enable** checks the version endpoint from the reader and saves a successful token. A failed test preserves the prior saved settings.
4. Re-enable standalone lookups after changing credentials if needed and choose **Save Settings**. Restart the board and check a known tag with the browser closed.

To rotate a token, disconnect and enter a replacement, then test again. Leaving the field empty reuses the saved token only at the same address. Changing the address requires fresh credentials. To remove a token, disconnect, select **None**, turn off standalone lookups and choose **Save Settings**. Clearing the URL and saving also forgets the credential.

A 401 means authentication is missing or rejected. A 403 indicates denied access. For TLS errors check the ESP32 clock, DNS and server certificate chain. The reader uses its bundled trust anchors. Keep certificate verification enabled.

### Find or link a roll

1. Open **Tag & spool**, tap the tag once and remove it. Its UID identifies the tag. The last result stays visible until the next scan.
2. For an unlinked tag, choose **Find spool** and locate the physical roll in **Active spools**. Check the spool ID and location, especially if you own several identical rolls.
3. Choose **Link scanned tag** and confirm the association. Use **Unlink tag** to remove it. Neither action writes the physical tag. To read the actual CFS data, use **Read Tag** on the home screen.
4. Use **Open Spool**, **Open Filament** or **Open Vendor** to inspect the corresponding record in Spoolman.

Here, **spool #21** is the physical roll with 947.51 g remaining. **View filament** opens **filament #20**, the product shared by rolls of the same filament. Check that the suggested product is PLA Matte and the colour is black.

| Tag & spool | Filament data |
| --- | --- |
| <img src="../screenshots/spoolman/tag-and-spool.jpg" width="350" alt="Linked ELEGOO spool 21 with 947.51 g remaining in CFS Box 1 Tray 4"> | <img src="../screenshots/spoolman/filament-data.jpg" width="350" alt="ELEGOO Matte Black filament with suggested product PLA Matte and colour #090909"> |

### Add a roll to inventory

A filament describes a product and colour. A spool represents one physical roll. In **Catalogue**, choose a search category and match field. Press **Search** or Enter. Leave the query empty to browse 4, 8, 12 or 20 results per page.

- **Existing filament** — select **Add spool**. Check starting weight, fill level and empty spool weight. For measured weight, include the empty spool in the measurement. Add location, lot, price, dates, comments or server-defined extra fields as needed. Check the count before saving.
- **New filament** — choose **Add to Spoolman → New filament**. Use **Find vendor** to select the manufacturer. Look up the colour in SpoolmanDB or use the colour picker and hex field. Review any possible matches before creating the filament, then add the physical spool.
- **Use current CFS selection** copies the home screen selection. **Use scanned tag** copies the filament from the last linked scan. Adding another roll leaves the original link in place.

Search for the manufacturer first. In this example, **Bambu** returns Yellow ABS. Use **Add spool** if that matches your roll. The form on the right shows a different example where the home selection is white Bambu Lab ABS and the last scanned tag belongs to ELEGOO. Check the source and colour before saving.

| Find an existing filament | Choose the source for a new entry |
| --- | --- |
| <img src="../screenshots/spoolman/catalogue.jpg" width="350" alt="Catalogue search for Bambu showing Yellow ABS and the View filament and Add spool actions"> | <img src="../screenshots/spoolman/add-to-spoolman.jpg" width="350" alt="Add to Spoolman with Bambu Lab ABS selected at home and ELEGOO on the scanned tag"> |

### From Spoolman to a CFS tag

1. If you plan to edit an existing printer material, [sync before editing](#editing-and-verifying-a-printer-material). Protect any pending reader changes first.
2. Find a filament in **Catalogue** or tap a linked tag. Choose **View filament → Prepare CFS tag**.
3. Choose **Use existing material** if the right record exists. Otherwise select **Create from template** and choose a compatible material. Review the inherited slicer settings, density, nozzle range, spool size and colour. For example, a Prusament PETG roll named Mango Yellow should use PETG as the material and Mango Yellow as the colour.
4. Choose **Review and prepare tag**. Check the material ID and confirm. This loads the writer and saves any new material locally. **Local profiles** can remember a match for the reader without adding a printer database record.
5. If the printer lacks the ID, [push the material](#editing-and-verifying-a-printer-material) and verify it. Return to the home screen, check the selection and choose **Write Tag**. Present the tag until completion. If the result is uncertain, read it back before trying again.
6. Check the brand and type on the printer after the CFS reads the tag. Link its UID in Spoolman separately if needed.

### Check the prepared tag and the printer result

The **Ready** message below shows the local material ID **#90005**, spool size **1 KG** and colour **#090909** for the ELEGOO example above. At this stage the reader is waiting for you to select **Write Tag**.

<p align="center"><img src="../screenshots/spoolman/ready-to-write.jpg" width="340" alt="Writer ready for 1 kg of black Elegoo PLA Matte, reader material 90005"></p>

These two examples started as separate filament records in Spoolman. The whole-database push included Prusament PETG. A later single-material push added Bambu Lab ABS. After both tags were written, the Creality CFS read them and the K2 displayed the matching brands and material types.

| Prusament PETG | Bambu Lab ABS |
| --- | --- |
| <img src="../screenshots/spoolman/k2-prusament-petg.jpg" width="400" alt="K2 identifying Prusament PETG after reading its RFID tag"> | <img src="../screenshots/spoolman/k2-bambu-lab-abs.jpg" width="400" alt="K2 identifying Bambu Lab ABS after reading its RFID tag"> |

## 8. Printer integration (optional)

You do **not** need printer connectivity to get the reader, TFT and web interface working.

When ready, configure a compatible Creality printer's address and SSH access. This project has been developed around Creality printer material-database workflows; paths and permissions can differ by printer model or firmware.

The web interface provides these separate manual actions:

- **Database Updater → Select file / Update Database:** upload a local `material_database.json` to restore the reader’s material database. This remains available for recovery.
- **Material Database → Download a copy** lets you download the current reader or current printer JSON directly, including on a first visit. Keep separate copies before making changes.
- **Review replacement from printer** is available in both Database Updater and Material Database. It compares the live printer data with the reader. Check the listed removals and replacements. Cancel if you need to keep unsent changes. Confirming copies the printer database onto the reader.
- **Previous reader backup** holds the reader state saved before the last replacement in this browser at this reader address. A replacement updates that snapshot. Download it first if you want to keep it. If browser storage fails, replacement stops before saving. Clearing site data can remove this backup.
- **Push to printer** merges one material or all eligible changes into the live printer database. Deleting a local entry never deletes it from the printer.

### Editing and verifying a printer material

1. With the printer idle, download both databases. Sync from the printer before editing existing records. Keep that page open so the review can compare against the synced copy.
2. Edit a material or use **Spoolman → Filament data → Prepare CFS tag** to copy a compatible template. Check the inherited settings and assigned ID. Preparing a tag leaves the printer and physical tag unchanged.
3. Select the material or whole database and choose **Review Push to Printer**. Check the target and proposed changes. If an ID conflicts or the printer has changed, keep a copy of your edits and reconcile them before retrying.
4. Confirm only when satisfied. The transfer checks the backup and verifies the result. If verification fails, check the live database and printer backup before retrying. Reboot only when safe.
5. Download the current printer database and check the material ID. Use that same ID for the CFS tag.

## 9. Common problems

| Problem | Things to check |
| --- | --- |
| Board or USB port isn't shown | Use a USB **data** cable, install the ESP32 board package, and select the correct port |
| Compile error for `Adafruit_GFX.h` or ST7789 | Install/update the corresponding Adafruit libraries |
| Compile error for `libssh_esp32.h` | Install a compatible `libssh_esp32` package and its dependencies; this is not bundled |
| TFT backlight on but screen blank | Recheck TFT CS/DC/RST pins and shared SPI wiring; verify the TFT's power/backlight requirements |
| RC522 won't read tags | Check 3.3 V supply, MISO/MOSI/SCK, RC522 CS and RST; try a supported tag |
| Can't find the setup Wi-Fi | Confirm `AP_ENABLED = true`, check the saved configuration and read the Serial Monitor |
| Can't open `10.1.0.1` | Connect **to the device's AP** first, check AP IP in Serial Monitor and use `http://` rather than `https://` |
| `.local` hostname not working | Use the device's local IP instead; mDNS discovery is network-dependent |
| Settings or database disappeared after first OTA-capable USB flash | This can happen because the partition layout moves LittleFS. Restore the saved `material_database.json`, re-enter settings and the printer SSH password; see the migration instructions above |
| Printer authentication fails after installing a public OTA binary | Enter **Settings → Printer SSH Password** and save. A compiled-in password from older private builds does not carry over automatically |
| Settings disappeared after reflashing | Review flash erase settings, partition changes and LittleFS mount/format messages |
| Printer sync/push fails | Verify network reachability, SSH access and printer compatibility; **do not keep retrying push without a database backup** |

## More information

- [README and project overview](../README.md)
- [Wiring reference PDF](Wiring_Reference.pdf) and [Word document](Wiring_Reference.docx)
- [Enclosure STLs and 3MF](../enclosure_stls/)
- [Security and safe publishing](SECURITY.md)
- [Original project, credits and licence review](UPSTREAM_AND_LICENSE.md)

**Credits:** This project builds on the Arduino code from [DnG-Crafts/K2-RFID](https://github.com/DnG-Crafts/K2-RFID). It is a community project, not an official Creality product.

## Serial diagnostics

Connect the ESP32 to a computer with a USB data cable and open Arduino IDE Serial Monitor (or another serial terminal) at **115200 baud**, with newline termination. Enter `help` to list commands.

| Command | Purpose |
| --- | --- |
| `build`, `status` | Firmware identity and system status |
| `cpu` | Report current CPU frequency |
| `cpu 80`, `cpu 160` | Temporarily change CPU frequency on C6 or S3 |
| `cpu 240` | S3 only |
| `temp`, `temp watch on`, `temp watch off` | Current/peak internal temperature and live monitoring |
| `temp watch 10` | Set monitoring interval to 10 seconds |
| `wifi info`, `wifi detail`, `wifi power` | Wi-Fi diagnostics and transmit-power information |
| `ap status` | Actual AP/STA operating state (change AP policy in web settings) |
| `heap`, `flash` | Memory and flash information |
| `rfid ver`, `rfid status`, `rfid reset`, `rfid scan`, `rfid dump` | RFID troubleshooting; dump reads tag data, not a write command |
| `display status`, `display test`, `display restore` | TFT diagnostics |
| `led on`, `led off`, `led blink` | LED diagnostics where supported by the hardware |
| `reboot` | Restart the device |

Clock changes are temporary and revert to the board's build default on reboot (160 MHz observed on the XIAO C6). The C6 supports a maximum of 160 MHz; S3 supports up to 240 MHz. The startup log reports the actual clock. Diagnostics may be rejected while an RFID operation or transfer is active. Use a spare tag for troubleshooting, and avoid running disruptive tests during normal operation.

## RFID recovery and troubleshooting

If the web interface is reachable but tags are not detected, remove the tag and cancel any armed operation. Use **Reset RFID** in Settings, or the recovery button on the home page when a hardware fault is detected. This resets the reader without erasing Wi-Fi or printer settings.

The firmware checks reader registers periodically. Hardware faults and repeated protocol failures share a maximum of three automatic resets, at least ten seconds apart. Protocol recovery waits for the reader to see the tag removed. A successful tag read or an explicit manual reset starts a fresh budget. Passing register checks alone does not restart the budget or prove that a tag can be read. Normal tag absence and unsupported tag types are not hardware faults. Resets wait while the existing transfer indicator is active or a firmware upload is in progress. Direct printer database transfers remain independent of RFID recovery.

Serial diagnostics: `rfid reset` and `rfid health`. Counters are since boot and include startup recovery.

### Recovery validation checklist

- Cold boot with and without a tag; verify passive and armed reads.
- Present an unreadable tag, remove it, then present a known-good tag.
- Verify failed armed writes are cancelled, never automatically replayed.
- Disconnect the RFID module with power off, boot, and verify the home warning and bounded recovery attempts.
- Power off before reconnecting the module; verify normal operation after boot.
- Verify manual reset, serial diagnostics, Wi-Fi settings, display and printer transfer remain functional.
- Compile all supported board profiles and validate OTA on the reference XIAO ESP32-C6 before release.
