# Momentum localization handoff

## Release pins

| Item | Revision |
| --- | --- |
| Firmware branch | fork/momentum-mntm-012 |
| Momentum base | mntm-012 at e1784e741 |
| Emulator release | mntm-012-i18n-ui-r25 at d021db969 |
| Target and SDK | F7, API 87.4 |
| Momentum Apps | 41efbbf6b04653a812e004e01a0a744171222cef on fork/i18n-mntm-012 |
| Momentum Apps base | 85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4 |

The work began on Official 1.5.1 and was ported to Momentum. The private
firmware checkout is `~/flipper` in WSL. Firmware and app changes are
committed locally. The firmware checkout has no remote, and the app
commits above the upstream base are carried by `patches/momentum-apps-i18n.bundle`.

Since r22, the fork added app-owned English and Simplified Chinese
resources to 2048, Four in a Row, Snake 2, Flappy Bird, Geometry Flip,
Etch A Sketch, Hex Viewer, T-Rex Runner, Tetris, 15 Puzzle, BomberDuck,
Tic Tac Toe, Roots of Life, Simon Says, and Barcode. The shared scroll
widget preserves words that fit on a line and reaches the last
complete line. BomberDuck shows results without field artwork behind
the text.

## Build and open in FlipperEmu

For a fresh checkout, use the
[Momentum Apps bundle restore procedure](documentation/AppLocalization.md#restore-and-port-the-bundled-momentum-apps-changes).
In the firmware checkout, build the tag with its pinned submodules.

```sh
git switch --detach mntm-012-i18n-ui-r25
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r25.tgz /tmp/app-locales-r25.json
```

The Windows release is in
`C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r25`.
It contains the full DFU, update archive, SDK, 64 MiB FAT32 `sd.img`,
and `SHA256SUMS.txt`. The clean image was verified against all
2,152 files in the update resources and booted with its matching DFU.

To open a fresh device in FlipperEmu 0.2.0 x64, run these commands from
the Windows Flipper workspace.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r25').Path
$device = 'i18n-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r25.dfu"
```

For an existing profile, back up flash and the card, stage the changed
release files on a copy of its card, and verify the booted commit and
card mount. The default profile runs r25 with its existing 512 MiB card.
The staged update verified 31 changed release files and preserved 2,368
other files byte-for-byte. The installed Barcode app displayed Chinese.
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

The archive contains 258 FAPs and 116 FALs. The audit matched them to
their manifests and verified each declared locale pack. A total of 37
of 234 Momentum Apps FAPs ship Simplified Chinese resources. The
project still has 197 Momentum Apps FAPs without an embedded Chinese
pack. Some of those packages need source or artwork review to
determine whether they present translatable text.

The 15 translated apps passed their tracked English and Simplified
Chinese interaction flows. The coverage table records the exact
screens visited. It includes upper score limits, full scrolling
filenames and paths, portrait game overlays, valid and invalid barcode
data, and mixed-font scroll pages. The shared widget regression also
exercised Text Viewer, Lightmeter, Weather Station, Hex Viewer, and
Voltage Calculator. The r25 BomberDuck test checks that the result
screen contains only the complete text.

The inventory links 76 packages to qualifying bilingual evidence and
50 to interaction evidence. Earlier runs are carried forward when
the package hash and the renderer dependencies checked for that run
match. A passing screen, a catalog, or a matching package hash covers
only the behavior recorded in the inventory.

Use `verification/package-inventory.tsv` for state lists and
package hashes. Native LCD captures and live logs are under
`verification/expanded-ui` and the versioned lineage directories.
Replay scripts are under `verification/harness`. The audit
contains 6,205 text candidates and 264 potential placement issues.
Review them in their UI context before counting them as defects.

The firmware-side build and audit are under `build/l10n_work/r25`.
Further review is needed for untranslated catalogs, artwork labels,
unvisited scenes, and hardware-dependent screens. The next app batch
should use the inventory to select packages still missing Chinese
resources and exercise the visible error and long-value states.
