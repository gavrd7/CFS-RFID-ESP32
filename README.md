# CFS RFID

**Read and write Creality CFS filament tags, manage materials and look up rolls in Spoolman from a single ESP32 reader.** Choose a filament in your browser, write a tag and check the result on the reader’s colour display. The reader works independently of Spoolman and the printer.

[Download firmware](https://github.com/gavrd7/CFS-RFID-ESP32/releases) · [Installation and wiring](docs/INSTALL.md) · [Using Spoolman](docs/INSTALL.md#using-spoolman) · [v2.1.0 release notes](docs/v2.1.0.md)

> [!WARNING]
> **Upgrading from v1.0.1 or earlier, or any No OTA layout?** Back up `material_database.json` using **Database Updater → Download Database** and record your Wi-Fi, access point and printer settings **before flashing**. Moving to dual OTA requires a one-time USB flash that can erase local data. An OTA binary cannot change the partition layout. Follow the [USB migration guide](docs/INSTALL.md#moving-an-existing-reader-to-web-firmware-updates).

![Finished CFS RFID device](images/rfid-printer.JPG)

## What you can do

| Task | How it works |
| --- | --- |
| Identify a roll | Present a compatible tag to see its filament details on the display. Open **Spoolman → Tag & spool** to look up the linked roll, remaining weight and location with one tap. |
| Write a CFS tag | Choose the brand, filament type, spool size and colour. Select **Write Tag**, present a tag and wait for confirmation. |
| Manage inventory | Search Spoolman, add filaments and physical spools, or link a tag to a roll. Linking changes the inventory association only. |
| Prepare a material | Match a Spoolman filament to an existing material or copy a compatible template and review its settings. |
| Keep the printer in sync | Back up either database, review a pull from the printer or push one material or a whole-database merge. |

| Main screen | Reading a tag |
| --- | --- |
| ![Web interface home screen](screenshots/web-ui-home.PNG) | ![Tag read details in the web interface](screenshots/web-ui-tag-read.PNG) |

## Choose your board

| Board | Installation |
| --- | --- |
| Seeed Studio XIAO ESP32-C6 | Hardware-tested reference build. Use the [XIAO guide](docs/INSTALL.md) for USB setup and the XIAO application binary for subsequent OTA updates. |
| Other ESP32-C6 boards | Use the [generic C6 source and pin guide](docs/GENERIC_ESP32C6.md). Check GPIOs, antenna selection and flash layout on your board. |
| ESP32-S3 Super Mini / Zero | Use the [S3 source and wiring guide](docs/ESP32_S3.md). These boards have contributor-reported hardware testing. |

**The published OTA binary is for the XIAO ESP32-C6 only.** Compile a matching application for other boards.

## What you'll need

- An **ESP32-C6 or ESP32-S3 development board** — Seeed XIAO ESP32-C6 (tested reference), another [ESP32-C6](docs/GENERIC_ESP32C6.md), or an [ESP32-S3 Super Mini / Zero](docs/ESP32_S3.md) using its source-only build
- An **MFRC522 / RC522** RFID reader
- A **1.54-inch ST7789 240 × 240 SPI TFT** screen
- Suitable wires, a USB cable and a power source
- **MIFARE Classic 1K** RFID tags for CFS-compatible read/write testing
- A computer with **Arduino IDE** to upload the firmware
- A Wi-Fi connection for the web interface and optional compatible Creality printer connection

A buzzer and printable enclosure are also included in this build.

For the pin-by-pin connections, see the **[wiring reference (PDF)](docs/Wiring_Reference.pdf)** or the [editable Word version](docs/Wiring_Reference.docx).

## Quick installation

1. **Assemble the hardware.** Connect the board, RC522 and TFT. The [wiring PDF](docs/Wiring_Reference.pdf) covers the tested XIAO; for other boards follow the [generic C6](docs/GENERIC_ESP32C6.md) or [S3](docs/ESP32_S3.md) wiring tables. Check the display module's supply and backlight requirements.
2. **Install Arduino IDE and the ESP32 board package.** Install the external libraries listed in the [install guide](docs/INSTALL.md).
3. **Open the sketch:** `firmware/CFS_RFID_XIAO_C6_TFT/CFS_RFID_XIAO_C6_TFT.ino` for the XIAO, or the corresponding **C6 Generic Source** / **S3 Source** ZIP from the release. The sketch folder retains its original XIAO name for compatibility.
4. **Enter your own settings.** Review the placeholder Wi-Fi, access point and printer settings in the sketch. Do not put private passwords into a public GitHub commit.
5. **Select the board and upload.** For the tested XIAO, select **XIAO_ESP32C6**, **4 MB flash**, and **USB CDC On Boot: Enabled**. For other C6 and S3 boards, select the appropriate board target and verify the [C6](docs/GENERIC_ESP32C6.md) or [S3](docs/ESP32_S3.md) pin mappings. The supplied **dual-OTA `partitions.csv` is for 4 MB flash**; check compatibility before flashing. Upload over USB first and back up any existing data. Later OTA updates require a binary **built for the exact board and partition layout**; the published XIAO `.bin` is only for XIAO C6.
6. **Connect and test.** Open Serial Monitor at **115200 baud**, connect to the device using its configured network settings, and open the web interface. Start with a **read test** on a known tag before attempting to write.

**Important:** If you're updating an already configured board, keep **Erase All Flash disabled** to avoid unnecessarily wiping stored settings. See the installation guide for LittleFS considerations.

> [!CAUTION]
> **Use a trusted, isolated local network.** The web interface (port 80) and printer transfer service (port 8081) allow sensitive operations without verified access controls. Never port-forward them or expose them through a public proxy. Change the default access point password. Printer credentials are stored in plaintext on the reader. See [Security notes](docs/SECURITY.md).

## Reading and writing tags

1. Open the device's web interface.
2. For a **read**, select **Read Tag**, then hold a tag against the RC522 reader.
3. For a **write**, choose the filament details first, select **Write Tag**, then present a *spare/test* tag.
4. Check the confirmation on the TFT and in the browser.

Use an expendable tag when first learning the write process. Writing incorrect data may make a tag unsuitable for its intended use.

![Read tag prompt shown on the TFT](images/tag-read.JPG)

## Spoolman

Open the spool icon beside Settings and enter your trusted Spoolman server URL. Test the connection and save the address. Opening Spoolman reconnects to the saved server. Leave standalone lookups off unless you want passive tag scans sent to that server with the browser closed.

- **Tag & spool** shows the last scan until the next tap. Linking or unlinking changes the association in Spoolman and leaves the physical tag untouched.
- **Catalogue** searches active spools and filaments. **Add to Spoolman** adds physical rolls to an existing filament or creates a filament first.
- **Filament data → Prepare CFS tag** lets you select an existing reader material or copy a compatible template. Check the product, colour, density and temperature range. The template supplies the remaining slicer settings.
- **Local profiles** stay on the reader. To use a new material on the printer, create a material database entry and push it separately. Use **Write Tag** on the home screen when ready to write.

For **Spoolman-NG**, disconnect if connected, then choose **API token**, enter the final HTTPS address and paste the machine token without the Bearer prefix. **Test and enable** checks the connection before saving. Leave **None** selected for an open instance. Configure credentials only on a trusted network. [Setup, replacement and removal](docs/INSTALL.md#spoolman-ng-api-token).

Spoolman is optional. The reader can still read and write tags without an inventory server.

| Tap a linked roll | Check the filament | Prepare the tag |
| --- | --- | --- |
| <img src="screenshots/spoolman/tag-and-spool.jpg" width="260" alt="Linked ELEGOO spool 21 with 947.51 g remaining in CFS Box 1 Tray 4"> | <img src="screenshots/spoolman/filament-data.jpg" width="260" alt="ELEGOO Matte Black filament with suggested product PLA Matte and colour #090909"> | <img src="screenshots/spoolman/ready-to-write.jpg" width="260" alt="Writer ready for 1 kg of black Elegoo PLA Matte, reader material 90005"> |

**On the printer** — Both examples below started as filament records in Spoolman. After the materials were pushed to the K2 and the tags were written, the Creality CFS recognised each roll.

| Prusament PETG | Bambu Lab ABS |
| --- | --- |
| <img src="screenshots/spoolman/k2-prusament-petg.jpg" width="400" alt="K2 identifying Prusament PETG after reading its RFID tag"> | <img src="screenshots/spoolman/k2-bambu-lab-abs.jpg" width="400" alt="K2 identifying Bambu Lab ABS after reading its RFID tag"> |

For a complete example, see [From Spoolman to a CFS tag](docs/INSTALL.md#from-spoolman-to-a-cfs-tag).

## Printer sync and push

Open **Settings → Material Database**. Start by downloading the current reader and printer databases. Both downloads work in a new browser and leave both devices unchanged.

| Goal | Action |
| --- | --- |
| Copy printer materials to the reader | **Review replacement from printer** shows what would be removed or replaced. Cancel if you have local changes to keep. |
| Send reader materials to the printer | Choose one material or the whole database, then **Review Push to Printer**. A whole-database merge preserves printer-only records. |
| Recover the reader | Use **Database Updater → Select file → Update Database** with a saved JSON file. **Previous reader backup** is browser-specific. |

Sync before editing existing printer records and keep the same browser page open for the push. Review changes while the printer is idle. Reboot is optional. [Printer transfer instructions](docs/INSTALL.md#editing-and-verifying-a-printer-material)

## Network and Access Point management

In the web interface's network settings, select the AP mode that suits your installation:

| Mode | Behaviour |
| --- | --- |
| Always enabled | Keep the device's setup Access Point available alongside configured Wi-Fi. |
| Automatic | Start with AP available, disable it after 10 seconds of stable station connectivity, and restore it after 30 seconds of sustained connection loss. Requires configured Wi-Fi. |
| Always disabled | Use station-only mode. The AP stays disabled even if Wi-Fi fails. |

Enable Automatic mode only after configuring Wi-Fi. Keep USB access available for recovery if you disable the setup network.

## Display and RFID recovery

**Automatic display sleep:** Settings → Display offers 30 minutes (default), 1 hour, 3 hours or Never. The LCD controller sleeps while the reader and web interface remain active. Scanning a tag wakes the screen. On existing wiring the LED backlight remains powered, so a dimly illuminated black screen is normal. No wiring changes are required.

If the web interface is reachable but tags are not detected, remove the tag and cancel any armed operation. Use **Reset RFID** in Settings, or the recovery button on the home page when a hardware fault is detected. This resets the reader without erasing Wi-Fi or printer settings.

For hardware checks, connect over USB at **115200 baud** and enter `help`. See the [serial command reference](docs/INSTALL.md#serial-diagnostics).

## Web firmware updates (OTA)

Already using dual OTA? Back up the reader, open **Settings → Firmware Updater** and upload the application binary for your board. For the XIAO ESP32-C6, use `CFS-RFID-XIAO-ESP32C6-OTA.bin`. Keep power connected until the reader restarts. Verify the firmware version, network settings and material list afterwards.

Updates are manual. Keep USB recovery available because automatic rollback is not guaranteed. If your printer password was compiled into a private build, enter it under **Settings → Printer SSH Password** and save. A blank field retains the stored password.

## 3D-printable enclosure

You can print the same case used for the **tested XIAO build**. The files are in **[enclosure_stls/](enclosure_stls/)**, including individual STL parts and a ready-to-print 3MF project. **The provided enclosure is designed for the XIAO; other ESP32-C6 and ESP32-S3 development boards may need a different enclosure or mounting adaptation.**

![Finished reader enclosure](images/home-screen.JPG)

### Which file is which?

| File | What it's for |
| --- | --- |
| [RFID with display - front.stl](enclosure_stls/RFID%20with%20display%20-%20front.stl) | Main front shell. Holds the screen and RFID reader. |
| [RFID with display - display secure.stl](enclosure_stls/RFID%20with%20display%20-%20display%20secure.stl) | Display retainer, which presses onto the locating pegs. |
| [RFID with display - back.stl](enclosure_stls/RFID%20with%20display%20-%20back.stl) | Back cover designed to hold the tested XIAO ESP32-C6 board. |
| [RFID with display - xiao secure.stl](enclosure_stls/RFID%20with%20display%20-%20xiao%20secure.stl) | Optional XIAO retainer, fixed with two M2 screws. |
| [RFID with display - text.stl](enclosure_stls/RFID%20with%20display%20-%20text.stl) | Separate face decoration / lettering for the front. |
| [RFID with display.3mf](enclosure_stls/RFID%20with%20display.3mf) | Pre-assembled print project with colours and print settings already configured. |

### Putting the case together

1. **Place the front shell face down** on a clean, flat surface so the inside is accessible.
2. **Fit the TFT display and RFID reader** into their positions inside the front shell.
3. **Secure the screen:** line up the *display secure* retainer with its pegs, then push it down to hold the display in place. Check that nothing is trapped or under strain.
4. **For the XIAO enclosure, install the XIAO ESP32-C6 into the back cover.** If it needs additional support, fit the optional *xiao secure* part with **two M2 screws** in the pre-made holes. For another ESP32-C6 board, use a suitably adapted mount rather than assuming it fits the supplied case.
5. **Connect the electronics** according to the [wiring guide](docs/Wiring_Reference.pdf), carefully route the wires, then bring the front and back together.

**Adding the front logos:** The front STL does **not** include the RFID or Creality logos by default. To include them, import the front and the relevant separate logo/text pieces into **Creality Print** or **Orca Slicer**, align them and use the slicer's **Assemble** option to combine them into one print. Check alignment in the slicer preview before printing.

**Easiest way to print:** Open **[RFID with display.3mf](enclosure_stls/RFID%20with%20display.3mf)** to start with the pre-assembled model, colours and print settings. Review the printer profile, materials and plate settings before slicing for your own machine.

## Guides and reference

- **[Full installation guide](docs/INSTALL.md)** — software dependencies, Arduino settings and first tests for the tested XIAO
- **[Generic ESP32-C6 board guide](docs/GENERIC_ESP32C6.md)** — configurable GPIO mapping and source-only installation for other C6 boards
- **[ESP32-S3 installation and wiring](docs/ESP32_S3.md)** — contributor-tested Super Mini / Zero pin mapping, Arduino settings, and source-only builds
- **[Wiring reference](docs/Wiring_Reference.pdf)** — tested XIAO board-to-board connections
- **[Security notes](docs/SECURITY.md)** — credentials, network access and safe printer testing
- **[Project origin and licensing](docs/UPSTREAM_AND_LICENSE.md)** — upstream credits and outstanding permissions

## Credits and licence status

CFS RFID is based on [DnG-Crafts/K2-RFID](https://github.com/DnG-Crafts/K2-RFID). Thanks to [darklight72](https://github.com/darklight72) for [ESP32-S3 support](https://github.com/gavrd7/CFS-RFID-ESP32/pull/6), [serial diagnostics and access point testing](https://github.com/gavrd7/CFS-RFID-ESP32/pull/12) and multi-board validation.

**Licensing:** [AGPL-3.0-only](LICENSE) applies **only to original contributions that this project's author owns** (including original documentation and enclosure designs). It does **not** cover inherited DnG-Crafts Arduino code, bundled third-party sources or Creality logos. See [LICENSE-SCOPE.md](LICENSE-SCOPE.md) for the exact boundaries and [upstream licensing notes](docs/UPSTREAM_AND_LICENSE.md) for outstanding permissions. **Do not assume the complete firmware is AGPL-licensed.**

*This is a community hardware/firmware project, not an official Creality product.*
