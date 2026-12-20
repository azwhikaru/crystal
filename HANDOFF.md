# Momentum localization handoff

## Release pins

| Item | Revision |
| --- | --- |
| Firmware branch | fork/momentum-mntm-012 |
| Momentum base | mntm-012 at e1784e741 |
| Emulator release | mntm-012-i18n-ui-r22 at 5868e0353 |
| Target and SDK | F7, API 87.4 |
| Momentum Apps | 939de4dc99d309f2b2fe7ff27ebd4ac751e8859e on fork/i18n-mntm-012 |
| Momentum Apps base | 85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4 |

The work began on Official 1.5.1 and was ported to Momentum. The private
firmware checkout is `~/flipper` in WSL. Firmware and app changes are
committed locally. The firmware checkout has no remote, and the app
commits above the upstream base are carried by `patches/momentum-apps-i18n.bundle`.

This release adds independent English and Simplified Chinese resources
to Countdown Timer, Flipp Pomodoro, Calculator, Programmer Calculator,
Multi Converter, Resistance Calculator, Voltage Calculator, Tone
Generator, Music Player, and Tuning Fork. It also keeps calculator
outputs and labels inside their LCD regions. The coverage report refers
to the packaged binaries that ran in FlipperEmu.

## Build and open in FlipperEmu

For a fresh checkout, use the
[Momentum Apps bundle restore procedure](documentation/AppLocalization.md#restore-and-port-the-bundled-momentum-apps-changes).
In the firmware checkout, build the tag with its pinned submodules.

```sh
git switch --detach mntm-012-i18n-ui-r22
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r22.tgz /tmp/app-locales-r22.json
```

The Windows release is in
`C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r22`.
It contains the full DFU, update archive, SDK, 64 MiB FAT32 `sd.img`,
and `SHA256SUMS.txt`. The clean image was verified against all
2,152 files in the update resources and booted with its matching DFU.

To open a fresh device in FlipperEmu 0.2.0 x64, run these commands from
the Windows Flipper workspace.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r22').Path
$device = 'i18n-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\`sd.img`" -Destination "$emu\devices\$device\`sd.img`"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r22.dfu"
```

For an existing profile, back up flash and the card, stage the changed
release files on a copy of its card, and verify the booted commit and
card mount. The default profile now runs r22 with its existing 512 MiB card.
The staged update verified 30 changed release files and preserved the
directory entries and sizes of 2,355 other files.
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
every declared locale pack. A total of 22 of the 234 Momentum Apps FAPs
ship Simplified Chinese packs. The static report retains 6,327
text candidates and 264 placement candidates. Review them in context
before counting them as untranslated user-facing text or clipped pixels.

The ten new app flows passed on the released binaries in both languages.
They cover timer states and settings, calculation results and bad input,
three to six resistor bands, both ends of a scrolling unit label,
portrait expression capacity, tone settings, music selection and volume,
and tuning navigation and play controls. The native LCD captures and
run logs are under `verification/expanded-ui`, with the replay scripts
under `verification/harness`.

On r22, the settings suite captured 13 entry screens per language and
checked the Power menu's four 16-pixel rows and the charging caption.

The package inventory links 75 packages to bilingual runtime evidence.
Of those, 36 have interaction evidence and 65 have byte-matched evidence
from an earlier release. It carries prior runs
forward for byte-identical packages after checking the shared rendering
sources and indexed Zpix assets. `verification/r20-lineage` includes the
earlier settings, launcher, infrared, clock and other app results. The
French fixture exercised a partial language pack, English fallback,
package renaming, and language persistence.

Coverage still needs app-owned translations for many third-party
packages and review of unsampled scenes, hardware-only paths, and
values that depend on live hardware. A package with a valid catalog
or a passing entry screen still needs interaction checks.

The firmware-side build and audit are under `build/l10n_work/r22`.
Reproduce layout reports at the LCD's native resolution and verify
both ends of scrolling labels, all glyph rows, and the gaps between
text, artwork, and nearby controls.
