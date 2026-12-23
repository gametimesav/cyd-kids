# CYD Kids SD Card

Download [CYD-Kids-SD-Card-v3.zip](CYD-Kids-SD-Card-v3.zip) and extract it to the root of a FAT32 microSD card.

## Included

- [PET.TXT](PET.TXT): 50 pet messages and facts for firmware 1.2.30+. This supplemental file is automatically included by the full USB setup or **Update pet messages only** mode. For manual setup copy it alongside the v3 ZIP contents to the card root.

- 302 original Pixel Pet question banks (12,869 records, Kindergarten through Grade 5); CYD Kids reads 11,839 records across its supported question categories. Additional banks are retained for Pixel Pet compatibility.
- [JOKES.TXT](JOKES.TXT): 50 child-friendly jokes, read by CYD Kids 1.2.27 or later.
- `PIXEL/GFX/PIXEL.PIX`: legacy artwork; CYD Kids 1.2.21+ uses built-in Pixel art instead.
- `PACKINFO.JSON`: original question pack metadata.

## Install

1. Back up your existing card.
2. Extract the ZIP on your computer. Copy the PIXEL folder, JOKES.TXT, PET.TXT and PACKINFO.JSON to the SD card root (merge existing folders and preserve custom files). The card must have paths such as `/PIXEL/P0001.BIN` and `/JOKES.TXT`.
3. Safely eject and insert the card. Load a learning app or Jokes to check the SD source label.

If your card already has the questions, copy just JOKES.TXT to the root or use **Update jokes only** in the [web installer](https://gametimesav.github.io/cyd-kids/). Firmware 1.2.27+ is required for USB jokes provisioning. Do not copy the ZIP itself to the card.

## Custom jokes

Use plain ASCII text: one question, one tab, then one punchline, per line. The reader supports questions up to 95 characters and punchlines up to 49 characters, with a total file limit of 32 KiB. It ignores malformed rows. The device cycles through valid jokes in file order; when no bank can be read, five built-in jokes are available. Back up custom jokes before using the installer's default replace option.

The v3 ZIP preserves every v2 file byte-for-byte and adds JOKES.TXT. The question pack metadata is unchanged.
