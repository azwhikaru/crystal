# Momentum localization handoff

**Current checkpoint** · 2026-12-21 · `mntm-012-i18n-ui-r39b`

## r39b release

| Item | Pin |
| --- | --- |
| Firmware | `868fea3414cc5a31ab4258384b279c985e3a3d05` |
| Momentum Apps | `ace01d1e473fdc4c87bf9c47296543e09126c6ad` |
| Target and SDK | F7, API 87.7 |
| Debian WSL artifacts | `dist/f7-C` |
| Windows emulator artifacts | `C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r39b` |

The Windows directory holds the matching DFU and 64 MiB SD image, the update
archive, the SDK and `SHA256SUMS.txt`. The standalone profile booted the
clean tagged firmware and mounted the card. All 2,153 release files matched
the card byte for byte. The Apps bundle was verified against the Apps pin.

This batch localized the optional unit-test dialogs, fixed Archive folder
information with an SD-backed language, and corrected labels and layout in
25 external applications. The changes include the FlipperHTTP startup
dialogs, MALVEKE and FlipBoard accessory prompts, HC-11 and serial menus,
the NFC Login setup screen and cartridge/sensor terminology. The release
audit found zero UI literal candidates, `edge_overflow` findings or
`exceeds_area` findings. It validated 259 FAPs and 116 FALs. There are 188
wrapped labels, 190 runtime geometry cases and 104 runtime font cases in
the audit.

## Regression evidence

The r38 batch passed all 86 English and Simplified Chinese interaction
replays in `verification/expanded-ui/r38-resume-*`. The entry sweep ran 98
of 124 shortlisted apps in each language, with 184 of 196 initial results
meeting both the entry and exit checks. The 26 excluded apps and the full
task/status lists are in r38 `verification/r38-resume/`. Screens lacking
visible localized text or a supported accessory remain partial evidence.

The lower-concurrency r39a run passed 84 of the 86 interaction cases. The
Xbox control cases were replayed with the menu transition checked before
opening the controller view. `release-comparison.json` records byte
comparisons used to carry forward the r39a package and font evidence.

The r39b final verification used nine disposable profiles. It passed the
14 selected UI cases and six FlipperHTTP startup dialogs in each language.
The exact tagged firmware also passed both language replays of Sub-GHz RAW,
GPIO and MTP, and both Xbox Controller menu flows. Separate profiles passed
the Mass Storage and Portal of Flipper entry/exit checks. The French replay
displayed `Retour` in Archive, `Bonjour !` and `Langue : fr-FR` in the example
app, and the untranslated `Fallback label` in English. The English control
showed `Hello!` and `Tag: en-US`.

See `verification/r39b-final/worker-status.tsv` and
`verification/expanded-ui/r39b-final-*`. The detailed French result includes
the pack and sample FAP digests. The tagged firmware is 880,300 / 880,640
bytes. The updater is 129,281 / 131,072 bytes.

The original `unit_tests_min` build compiled the localized runner source.
It could not link the existing JavaScript test API exports while the JS app
is external. See `optional-unit-tests-build.log`. The standard r39b firmware
build and package audit passed.

## Default profile

The Windows emulator's `default` profile was upgraded from r34 (`9223f5ae`,
API 87.4) to r39b (`868fea34`, API 87.7). The backup is under
`devices/default/before-mntm-012-i18n-ui-r39b-20261221-173409-558` within the
emulator directory. Both `flash.img` and `sd.img` matched their recorded
SHA-256 digests, and a separate profile booted the backup before rehearsal.
The staged card preserved 2,063 unrelated files byte for byte. The rehearsal
and the installed `default` profile each booted, mounted the 512 MiB FAT32
card, and displayed `读取原始信号`, `内置` and `0 采样` before exiting back to
the desktop. `default` is running r39b. See `verification/default-*` and
`verification/expanded-ui/default-updated/` in the r39b release.

The release comparison records 376 added or changed payload files relative
to r34, with no r34 release files absent from the successor archive. The
installer derives the expected app changes from the pinned Apps source and
checks the entire delta against a staged card.

## r38 checkpoint history

The following sections preserve the prior r38 handoff.

**Checkpoint date** · 2026-12-21

The remaining bundled-app localization batch has been committed and built as
`mntm-012-i18n-ui-r38`. Further emulator verification was stopped at the
user's request. The standalone release pair is available, and the existing
`default` emulator profile was left on its previous installation.

### Source and release pins

| Item | Location or revision |
| --- | --- |
| Source checkout | Debian WSL, `/home/azwhikaru/flipper` |
| Firmware branch | `fork/momentum-mntm-012` |
| Momentum base | `mntm-012` at `e1784e7418d8b074e971983ceb6fef0f37e52ae4` |
| Released tag | `mntm-012-i18n-ui-r38` at `8f5792f0b42c19bde956bc0b672db8a14678382d` |
| Target and SDK | F7, API 87.7 |
| Momentum Apps | `applications/external` at `bcc43e6f41980f801591f1b501ab3e8ade4f3236` on `fork/i18n-mntm-012` |
| Momentum Apps base | `85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4` |
| Apps history bundle | `patches/momentum-apps-i18n.bundle` (bundle verification passed) |
| Previous staged release | `mntm-012-i18n-ui-r37a` |
| Last verified default profile | `r34`, firmware `9223f5ae`, API 87.4 |

The fork began on Official 1.5.1 and was ported to Momentum. The main checkout
has no Git remote. Keep local commits and update the Apps bundle and firmware
submodule pin together. No push was performed.

The latest source commits are `6f932f727` (retained text and font metrics),
`63f1af164` (GUI layout and soft keys), `8f5792f0b` (app catalog integration),
and Apps commit `bcc43e6`.

### Release artifacts

Windows workspace: `C:\Users\Eris\Downloads\Flipper`.
Release directory: `dist/f7-C/emu-mntm-012-i18n-ui-r38`.

| File | Purpose |
| --- | --- |
| `flipper-z-f7-full-mntm-012-i18n-ui-r38.dfu` | Firmware for FlipperEmu 0.2.0 x64 |
| `sd.img` | Matching 64 MiB FAT32 SD image |
| `flipper-z-f7-update-mntm-012-i18n-ui-r38.tgz` | Update archive with release resources |
| `flipper-z-f7-sdk-mntm-012-i18n-ui-r38.zip` | SDK for the release packages |
| `SHA256SUMS.txt` | SHA-256 digests of the four artifacts |

Firmware size is 880,052 / 880,640 bytes (588 bytes of headroom before the
radio region). Updater size is 129,277 / 131,072 bytes. Preserve these limits
when adding firmware features.

The standalone profile `i18n-ui-r38-standalone-8f5792f0` booted the clean
tagged release and mounted the card. All 2,153 release files were compared
byte for byte against the card. Use a fresh profile for any subsequent test.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r38').Path
$device = 'i18n-r38-handoff'
New-Item -ItemType Directory "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r38.dfu"
```

### Completed localization work

- The release includes 259 FAPs and 116 FALs. Of 235 Momentum Apps FAPs,
  230 carry a Simplified Chinese catalog. The remaining five (Arkanoid,
  Flipper Pong, Game of Life, Paint, WAV Player) have earlier language-neutral
  source reviews. The latest batch added catalogs for the previously pending
  124 FAPs.
- The catalog checker passed for 580 firmware resources and 299 independent
  catalogs. App resources are stored in the owning package, including
  independent or host-shared native plugin catalogs.
- The batch added reference-aware text boxes, public font ascent measurement,
  bounded custom rendering and widget soft keys, UTF-8-safe layout changes,
  and localized custom menus and display models. Serialized identifiers,
  paths and protocol values retain their original representation.
- The GPIO I2C scanner baseline was adjusted to restore the missing blank
  LCD row. The LFRFID raw help and FindMy layout were also adjusted.
- The release archive audit recorded no package errors and no static
  `edge_overflow` or `exceeds_area` findings. There are 198 wrapped labels and
  several runtime-dependent measurements. Four literal labels remain in the
  optional debug unit-test runner at
  `applications/debug/unit_tests/test_runner.c`. Keep these in the next
  source-review batch.
- The extraction and Chinese translation were assisted by an offline
  English-to-Chinese model, with glossary reuse and manual corrections.
  A complete human review of terminology and every app state remains open.
  External accessory output, user files and graphical game assets may
  legitimately contain language-independent or externally supplied text.

### Verification recorded before the stop

The tagged release build, catalog check, archive audit and standalone boot
completed. The Windows release's `verification/` directory contains
`release-build-r38.log`, `catalog-check.log`, `audit-r38.log`,
`layout-final.json`, the standalone card and firmware results, and native
LCD captures.

The completed quick replays include four passing case runs:

- `gpio_system` in English and Simplified Chinese, including the previously
  failing scanner row assertion and the SFP screen.
- `subghz_raw` in English and Simplified Chinese.

The completed quick entry sweep also records successful entry and exit for
Chief Cooker, HC-11 Modem and Longwave Clock in both languages. See
`verification/expanded-ui/r38-quick-core-{en,zh}/run.txt` and
`verification/expanded-ui/r38-quick-entry2-{en,zh}/entry-results.json`.
The first entry-sweep attempt had a harness import error, corrected in
`r38_entry_sweep.py`. Entry screenshots do not establish complete bilingual
coverage of every screen.

The broader suite was not run for r38. The older r37a release recorded 85
passes in 86 runs. Its historical reports and the previous handoff remain
available at the r37a release and commit `5cff68588`.

### Localization contract and upstream porting

The English project guides are
`documentation/Localization.md`, `documentation/FirmwareLocalization.md`
and `documentation/AppLocalization.md`.

Firmware resources use flash English and Simplified Chinese catalogs.
Additional BCP 47 languages can be installed as system packs. Each native
app or independent plugin declares `fap_locales` in its manifest and ships
its own locale assets with English fallback. The selected system language
is shared, and the app resolves messages through the language fallback chain.
Embedded plugins may share their host catalog through `fal_locale_parent`.
Component catalogs can be included without changing resource IDs.

Keep `L10N_REF` in persistent UI models and use `L10N` for immediate
formatting and drawing. Pack lookups use a bounded six-entry cache of up
to 3 KiB per participating thread. The loader reads fast relocations through
a 128-byte buffer. Optional indexed BDF fonts extend glyph coverage.
The current framework requires further renderer work for right-to-left
layout, contextual shaping and grapheme-aware editing, and applications
still choose plural forms and locale-specific formats.

For an upstream update, port the locale service, build/loader hooks, Unicode
font and storage adapters, and shared controls. Reapply the app-owned catalogs
against the new Apps pin. Keep app IDs, message keys and saved data stable.
Build with the updated target SDK, run the catalog and package audit, and
replay both languages and an additional installed language.

### Resume work and verification when requested

1. Run the remaining interaction and entry tests against the exact r38
   release pair in separate disposable emulator profiles. The full batch
   launcher is prepared but has not been run:
   `verification/harness/run_r38_batch.ps1 -Commit 8f5792f0 -Parallel 6`.
   It takes the pending FAP list from the r37a inventory and uses the
   existing r36/r37 interaction tests and the new r38 entry sweep.
   Record launch errors, actual localized glyph evidence, exit behavior,
   hardware-dependent states, and any clipped screens. Carry old evidence
   forward only where package and relevant font comparisons justify it.
2. Review the remaining debug literals, runtime geometry and translated
   terminology in a subsequent batch. The scratch working data, initial
   migration reports and offline translation corrections are retained in
   `build/l10n_work/r38`. The final static layout JSON is in the release
   verification directory.
3. Test the existing `example_locale.fap` with a French system pack and
   English fallback. The generated fixture is
   `build/l10n_work/r38/fr-FR.l10n`; the FAP is under
   `build/f7-firmware-C/.extapps/`. A new third-language replay has not been
   completed for r38.
4. The existing 512 MiB `default` profile was not updated during this
   checkpoint. After the successor is accepted, adapt the prior
   `install_r37a.ps1` and `sync_release_card.py` procedures for r38.
   Verify the live profile revision, back up flash and card, stage the
   release delta on a card copy while preserving unrelated files, and
   confirm the new boot, SD mount and localized RAW screen. The older
   script's fixed modified-app list must be expanded for this batch.

To reproduce or audit the release, use the tagged firmware and its pinned
Apps revision. Restore the Apps bundle through the app guide before a fresh
build.

```sh
git switch --detach mntm-012-i18n-ui-r38
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -k -j12 DEBUG=0 COMPACT=1 \
  DIST_SUFFIX=mntm-012-i18n-ui-r38 UPDATE_VERSION_STRING=mntm-012-i18n-ui-r38 \
  updater_package sdk_tree fap_example_locale fap_example_plugins
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r38.tgz /tmp/app-locales-r38.json
```

