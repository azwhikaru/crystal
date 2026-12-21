# Momentum localization handoff

**Checkpoint date** · 2026-12-21

Work on full application localization and layout coverage is paused. The
latest staged emulator release is `r37a`. The FlipperEmu `default` profile
was last verified on `r34` with its existing 512 MiB card.

## Source and release pins

| Item | Location or revision |
| --- | --- |
| Source checkout | Debian WSL, `/home/azwhikaru/flipper` |
| Firmware branch | `fork/momentum-mntm-012` |
| Momentum base | `mntm-012` at `e1784e7418d8b074e971983ceb6fef0f37e52ae4` |
| Staged firmware | `mntm-012-i18n-ui-r37a` at `a1d847e98949c7196f7e7dfdf385a7eeeff18193` |
| Target and SDK | F7, API 87.6 |
| Momentum Apps | `applications/external` at `6f441d9a781e8d81477f29cb3972d38b58824313` on `fork/i18n-mntm-012` |
| Momentum Apps base | `85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4` |
| Apps history bundle | `patches/momentum-apps-i18n.bundle` |
| Last verified default profile | `r34`, firmware `9223f5ae`, API 87.4 |

The fork began on Official 1.5.1 and was ported to Momentum. Commit locally
and keep the firmware checkout without a remote. Update the Apps bundle
and the firmware submodule pin together when advancing the App commits.

## Staged emulator artifacts

In the Windows workspace at `C:\Users\Eris\Downloads\Flipper`, find
`r37a` under `dist/f7-C/emu-mntm-012-i18n-ui-r37a`.

| File | Use |
| --- | --- |
| `flipper-z-f7-full-mntm-012-i18n-ui-r37a.dfu` | Firmware for FlipperEmu 0.2.0 x64 |
| `sd.img` | Matching 64 MiB FAT32 SD image |
| `flipper-z-f7-update-mntm-012-i18n-ui-r37a.tgz` | Update archive and release resources |
| `flipper-z-f7-sdk-mntm-012-i18n-ui-r37a.zip` | SDK for the release packages |
| `SHA256SUMS.txt` | SHA-256 digests for the four artifacts |

All four digests matched during handoff. A standalone FlipperEmu profile
booted the tagged firmware and mounted the card. The SD comparison verified
all 2,153 release files byte for byte. See `verification/standalone-firmware.txt`,
`verification/standalone-sd-info.txt`, and `verification/standalone-card.txt`.

The default profile's prior installation evidence is in
`dist/f7-C/emu-mntm-012-i18n-ui-r34/verification/default-*.txt`. Use a
fresh profile name when opening the staged pair. This example runs from the
Windows workspace.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r37a').Path
$device = 'i18n-r37a-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img" -ErrorAction Stop
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r37a.dfu"
```

To reproduce the build, use the pinned firmware tag and app submodule in
a clean checkout. Follow the Apps bundle restore steps in the app guide
before running FBT.

```sh
git switch --detach mntm-012-i18n-ui-r37a
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r37a.tgz /tmp/app-locales-r37a.json
```

## Localization design and porting

The English guides are in the WSL source checkout.

- System and updater resources, SD language packs, and layout checks in
  `documentation/FirmwareLocalization.md`.
- The package contract for FAPs and FALs and the Momentum Apps bundle restore
  procedure in `documentation/AppLocalization.md`.
- The locale API, UTF-8 and Zpix rendering, RAM use, and upstream integration
  in `documentation/Localization.md`.

Firmware English and Simplified Chinese are linked into flash. Additional
firmware language packs use BCP 47 tags under `/ext/locales/`. Each app or
independent plugin declares `fap_locales` in its manifest and ships its own
catalogs. The installed package follows the system language, with per-message
fallback through parent tags to its English catalog. Keep app IDs, resource
keys, and saved data formats stable. Store `L10N_REF` in retained UI models
and resolve `L10N` at the point of use.

Flash catalogs need no heap index. SD lookups use a six-entry cache with
up to 3 KiB of text per participating thread, with reusable storage in the
GUI task. Packaged app text stays in non-loadable assets. The loader reads
fast relocations through a 128-byte buffer. These choices save RAM at the
cost of more SD I/O on cache misses and at app launch. Languages outside
Zpix's glyph coverage can supply a BDF fallback. Right-to-left layout,
contextual shaping, and grapheme-aware editing require renderer work.
Apps handle plural selection and locale-specific formatting.

Standard views can use the GUI timer for UTF-8 scrolling. The launcher and
file browser feed their own counters to the same renderer. Custom fields
can use `elements_draw_fitted_text()` and soft keys can use
`elements_button_bounded()`. Direct-draw screens own their redraw loop.
Preserve the original 16-pixel settings rows, put spaces between Chinese
and Latin text, and verify glyph clearance and the end of scrolling on
the native 128 × 64 LCD.

For an upstream upgrade, port the locale service, build and loader hooks,
Unicode font and storage adapters, and shared UI controls. Reapply the
app-owned catalog changes against the new Apps pin. Build the firmware
and packages with the target SDK, check the catalogs, audit the update
archive, and replay English, Simplified Chinese, and an additional language
with fallback. The package contract and catalogs are reusable across
baselines. Integration effort depends on upstream changes in the loader,
SDK, storage, and drawing code.

## Verification and open work

- The catalog check recorded 580 firmware resources and 174 independent
  catalogs. The release archive contains 259 FAPs and 116 FALs. Of the 235
  Momentum Apps FAPs, 106 ship a Simplified Chinese pack. Five other FAPs
  had earlier language-neutral reviews. Reconcile those results and the
  other packages against the current release inventory.
- The final `r37a` emulator logs record 85 passes in 86 case runs across
  English and Simplified Chinese. These cover sampled states. The Sub-GHz
  RAW replay passed in both languages, including the long preset label.
  uPython ran a local arithmetic script, returned from the picker, and
  passed exit checks. An example FAL loaded and ran. The batch also
  localized infrared remote artwork labels and addressed the oscilloscope
  About-screen stack overflow and MTP illustration overlap.
- The outstanding failed replay is `gpio_system [zh]`. The assertion
  expected LCD row 15 to be blank. Inspect the native
  `gpio_system-scanner.png` and the assertion in
  `verification/expanded-ui/r37a-final-core-zh/run.txt` before deciding
  whether the layout or the assertion needs to change.
- The source audit reports 5,375 text candidates and 241 potential
  placement issues, with 218 `edge_overflow` and 23 `exceeds_area` flags.
  Review the flags in the relevant screen. The release inventory and
  unexercised states, including physical accessory flows, remain open.

The staged release has the native captures and logs under
`verification/expanded-ui/r37a-final-*` and the replay scripts under
`verification/harness/`. The `verification/` directory also holds
`catalog-check.log`, `release-build-r37a.log`, `audit-r37a.log`, and
`layout-final.json`, copied from `build/l10n_work/r37` in WSL. Earlier
release inventories and the r34 handoff at `c5e19bfcc` retain the
historical evidence.

## Resume when requested

Resolve the GPIO finding and generate the release inventory from the
`r35` baseline. Run the inventory command in WSL.

```sh
cd ~/flipper
releases=/mnt/c/Users/Eris/Downloads/Flipper/dist/f7-C
prior="$releases/emu-mntm-012-i18n-ui-r35"
current="$releases/emu-mntm-012-i18n-ui-r37a"
python3 "$current/verification/harness/r37a_coverage.py" "$PWD" "$prior" "$current"
```

Carry earlier results forward only where package and font comparisons
support them. Batch the remaining app catalogs and pixel layout fixes.
Build and replay both languages against the same release pair. Record
hardware-dependent states separately.

Install the accepted successor into `default` after checking the live
installed revision and the preconditions of `verification/harness/install_r37a.ps1`
or its successor. Back up flash and the existing card, stage the delta on
a copy of that card, verify preservation of unrelated files, and check
the booted commit, SD mount, and localized RAW screen. Existing preview
profiles and backups remain available for the next session.
