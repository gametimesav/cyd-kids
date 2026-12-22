# CYD Kids SD Card

Download [CYD-Kids-SD-Card.zip](CYD-Kids-SD-Card.zip) and extract it to the root of a FAT32 microSD card.

## Included

- 302 original Pixel Pet question banks (12,869 records, Kindergarten through Grade 5); CYD Kids reads 11,839 records across its supported question categories. Additional banks are retained for Pixel Pet compatibility.
- `PIXEL/GFX/PIXEL.PIX`: optional Pixel artwork, supported by firmware 1.2.17 and later.
- `PACKINFO.JSON`: original question pack metadata; optional on the card.

## Install

1. Back up your existing card.
2. Extract the ZIP on your computer. Copy the PIXEL folder to the SD card root (merge existing folders and preserve custom files). The SD card must have paths such as `/PIXEL/P0001.BIN` and `/PIXEL/GFX/PIXEL.PIX`.
3. Safely eject and insert the card. Load a learning app or Pixel and check the SD source label.

Do not copy the ZIP itself to the card. If your card already has question banks, only add missing files. The existing Files app supports local upload, and firmware 1.2.18 adds New folder. No firmware or Wi-Fi credentials are required on the SD card.

All question records and ZIP contents were validated against the firmware format; physical SD performance and available RAM still need device testing.
