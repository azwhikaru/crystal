# Momentum localization handoff

## Release pins

| Item | Revision |
| --- | --- |
| Firmware branch | fork/momentum-mntm-012 |
| Momentum base | mntm-012 at e1784e741 |
| Emulator release | mntm-012-i18n-ui-r23 at 3ebc9f15f |
| Target and SDK | F7, API 87.4 |
| Momentum Apps | b2827614e915d92ad9d17144bc20e08afafad836 on fork/i18n-mntm-012 |
| Momentum Apps base | 85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4 |

The work began on Official 1.5.1 and was ported to Momentum. The private
firmware checkout is `~/flipper` in WSL. Firmware and app changes are
committed locally. The firmware checkout has no remote, and the app
commits above the upstream base are carried by `patches/momentum-apps-i18n.bundle`.

This release adds English and Simplified Chinese app resources to 2048,
Four in a Row, Snake 2, Flappy Bird, Geometry Flip, Etch A Sketch, and
Hex Viewer. It fixes the final-page calculation in scrolling text
widgets so the text can reach its last complete line. The scope of the
emulator evidence is listed below.

## Build and open in FlipperEmu

For a fresh checkout, use the
[Momentum Apps bundle restore procedure](documentation/AppLocalization.md#restore-and-port-the-bundled-momentum-apps-changes).
In the firmware checkout, build the tag with its pinned submodules.

```sh
git switch --detach mntm-012-i18n-ui-r23
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r23.tgz /tmp/app-locales-r23.json
```

The Windows release is in
`C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r23`.
It contains the full DFU, update archive, SDK, 64 MiB FAT32 `sd.img`,
and `SHA256SUMS.txt`. The clean image was verified against all
2,152 files in the update resources and booted with its matching DFU.

To open a fresh device in FlipperEmu 0.2.0 x64, run these commands from
the Windows Flipper workspace.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r23').Path
$device = 'i18n-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r23.dfu"
```

For an existing profile, back up flash and the card, stage the changed
release files on a copy of its card, and verify the booted commit and
card mount. The default profile runs r23 with its existing 512 MiB card.
The staged update verified 35 changed release files and preserved 2,361
other files byte-for-byte. The installed Four in a Row displayed Chinese.
See `verification/default-firmware.txt`, `verification/default-sd-sync.txt`,
and `verification/default-backup-path.txt` in the Windows release.

## Localization architecture

[Firmware adaptation](documentation/FirmwareLocalization.md) covers
statically linked UI, updater strings, asset captions, and SD language
packs. [App adaptation](documentation/AppLocalization.md) covers FAP and
FAL catalog ownership, SDK builds, and package verification.
[The framework reference](documentation/Localization.md) describes the API,
font pipeline, cache, and upstream integration.

- Firmware English and Simplified Chinese are linked into flash.
  Additional firmware languages can ship as SD packs keyed by language tag.
- A FAP or FAL owns a namespace based on its manifest ID and ships its
  own packs in the binary. The loader binds the installed asset path to
  that namespace. The system language and per-message fallback apply to
  both firmware and app resources.
- Flash catalogs use no heap-resident index. An SD lookup reads the
  relevant index entries and text. Each participating thread can cache
  six entries with up to 3 KiB of text. The GUI reuses its cache storage,
  and further BDF glyphs load on demand.
- An app translation usually needs a new catalog and FAP build.
  A firmware port also needs the locale service, loader and build
  integration, resource-aware controls, and Unicode font and storage
  adapters. Keep stable message keys and app IDs, rebuild against the
  target SDK, then audit the archive and exercise the UI.
- SD cache misses and app asset validation add I/O. The renderer lays
  out Unicode scalars from left to right. Bidirectional scripts,
  contextual shaping, and grapheme-cluster editing need renderer work.
  Plural selection and locale-specific formatting are handled by apps.

## Review evidence

The audit matched 258 FAPs and 116 FALs to their manifests and verified
each declared locale pack. A total of 29 of 234 Momentum Apps FAPs ship
Simplified Chinese resources. The static report lists 6,246 candidates
for contextual text review, including drawing calls, messages, and
layout parameters.

All seven new apps passed a tracked interaction suite in both languages
on the packaged binaries. The runs include maximum scores in 2048 and
Flappy Bird, both winners and a draw in Four in a Row, a winning Snake
save, the end of a scrolling level name, drawing and clearing the Etch
A Sketch board, and empty-file and long-path cases in Hex Viewer.
The last lines of a long file path were reproduced on the 128 by 64 LCD.
Voltage Calculator also passed its app interaction suite after the
shared widget fix.

The inventory links 71 packages to qualifying bilingual evidence and 39
to interaction evidence. It preserves earlier results for byte-matched
packages and flags four packages for additional scroll-widget checks.
Text Viewer displayed the last line of a mixed-font UTF-8 fixture in
both languages. The follow-up sensor and barcode runs remain incomplete.
Previous settings, launcher, infrared, and clock evidence is retained
under the lineage directory.

Use the package hashes and `states_seen` column in
`verification/package-inventory.tsv` to identify the scope of
each result. Native captures and replay logs live in
`verification/expanded-ui` and `verification/r22-lineage`.
Scripts live under `verification/harness`. Many Momentum Apps
packages still need their own Chinese catalogs. Hardware-dependent and
unsampled states remain open.

The firmware-side build and audit are under `build/l10n_work/r23`.
For the next pass, audit apps with known English text and repeat the
shared widget checks with mixed-width content. Long text should reach
its final glyph without breaking a word when it can fit on the next line.
