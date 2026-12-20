# Momentum localization handoff

## Release pins

| Item | Revision |
| --- | --- |
| Firmware fork | `fork/momentum-mntm-012` |
| Momentum base | `mntm-012` at `e1784e741` |
| Emulator release | `mntm-012-i18n-ui-r19` at `7f90f37bb`, target 7, SDK API 87.4 |
| Momentum Apps | `6b572f00ed92b090a2bdce2f2cc6322e49b66d3a` on `fork/i18n-mntm-012` |
| Momentum Apps upstream base | `85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4` |

The initial localization work started on Official 1.5.1. Momentum is
the base of this release. The WSL firmware checkout is `~/flipper`.
It has no configured remote. The external app commits above the upstream
base are carried by `patches/momentum-apps-i18n.bundle`.

The release contains the illustrated status caption fix, the GPS dashboard
layout, and the Weather Station layout. The GPS and Weather Station FAPs
carry their own English and Simplified Chinese catalogs.

## Build and open in FlipperEmu

Use the release tag and its pinned submodules. For a fresh checkout, follow
[the Momentum Apps bundle restore procedure](documentation/AppLocalization.md#restore-and-port-the-bundled-momentum-apps-changes).
In WSL, run the build and audit from the firmware tree.

```sh
git switch --detach mntm-012-i18n-ui-r19
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r19.tgz /tmp/app-locales-r19.json
```

The Windows release is under `C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r19`.
It contains the full DFU, the matching update archive and SDK, a standalone
64 MiB FAT32 `sd.img`, and `SHA256SUMS.txt`. The image contains the files
from the update archive and can boot on a fresh profile. Use the DFU and
card from the same build.

To open another profile in FlipperEmu 0.2.0 x64, run these commands in
PowerShell from `C:\Users\Eris\Downloads\Flipper`.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r19').Path
$device = 'i18n-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r19.dfu"
```

For an existing profile, keep the current flash and card images in a
backup, stage the changed release resources on a copy of its card, and
verify the booted commit and card mount. The default profile now runs r19 with its existing 512 MiB SD image.
The staged update verified 25 changed release files and preserved the
directory entries and sizes of 2,345 other files. See
`verification/default-firmware.txt`, `verification/default-sd-sync.txt`
and `verification/default-backup-path.txt` in the Windows release.

## Localization architecture

[Firmware adaptation](documentation/FirmwareLocalization.md) covers
statically linked UI, updater strings, asset captions, and SD language
packs. [App adaptation](documentation/AppLocalization.md) covers FAP and
FAL catalog ownership, SDK builds, and package verification.
[The framework reference](documentation/Localization.md) describes the API,
font pipeline, cache, and upstream integration.

- English is the complete source language. Firmware English and Simplified
  Chinese are linked into flash. Additional firmware languages can ship as
  SD packs keyed by language tag.
- A FAP or FAL owns its catalog under the manifest ID, and its packs are
  carried by the same binary. The loader binds the installed asset path to
  that namespace. The selected system language and per-message fallback
  apply to both firmware and app resources.
- Flash catalogs use no heap-resident catalog index. The SD lookup reads the
  relevant index entries and text. Each participating thread has a
  six-entry cache with up to 3 KiB of text. The GUI reuses its cache storage.
  Additional BDF glyphs are loaded from indexed files as needed.
- New app translations typically require a catalog file and a new FAP
  build. A firmware port also needs the locale service, loader and build
  integration, resource-aware controls, and Unicode font and storage
  adapters. Preserve existing keys and app IDs, rebuild against the target
  SDK, then validate the new release archive and exercise the emulator.
- SD cache misses and app asset validation add I/O. The renderer uses
  left-to-right Unicode scalar layout. Languages that require bidi,
  contextual shaping or grapheme-cluster editing need renderer work in
  addition to a catalog and glyph coverage. Plurals and locale-specific
  formatting currently depend on the application.

## Review evidence

The release audit matched 258 FAPs and 116 FALs to their manifests and
verified their declared locale packs. Seven of the 234 FAPs from the
Momentum Apps submodule declare Simplified Chinese. The static report
scanned 6,826 source files and retains 6,488 source candidates and 275
placement candidates. These lists include dynamic context and legacy
font assumptions that need individual review. The package inventory links
21 packages to screens that were exercised in the emulator.

Runtime evidence covers bilingual settings entry screens and four-row
Power layout, all nine launcher styles, all nine universal infrared
panels, long text and paginated notices, the illustrated caption fixture,
the Nightstand stopwatch and sampled bundled apps. The infrared and
clock/app screenshots were taken on r18. The six relevant FAPs were
verified byte-for-byte against r19. The launcher code also matches r18.
The GPS and Weather Station screens and the shared caption fixture were
retested on r19. The French test covered a partial system pack, English
message fallback, a renamed FAP, language persistence after reboot, and
built-in fallback without the card.

Physical sensors, all nested third-party scenes and hardware-only paths
still need runtime coverage. The layout fixture checks rendering with
synthetic text and artwork.

The Windows release `verification` directory holds the individual screen
captures and run logs, the standalone and default boot records, and the
package inventory. The firmware-side build, resource and layout reports
are under `build/l10n_work/r19/`. Reproduce a candidate at the LCD's native
resolution before changing its layout. Check both the leading and last
glyphs of a scrolling label, retain the 16-pixel settings rows, and confirm
that artwork and controls remain clear around the text.
