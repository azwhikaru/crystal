# Momentum localization handoff

## Release pins

| Item | Revision |
| --- | --- |
| Firmware branch | fork/momentum-mntm-012 |
| Momentum base | mntm-012 at e1784e741 |
| Emulator release | mntm-012-i18n-ui-r29 at 3347fcdc4 |
| Target and SDK | F7, API 87.4 |
| Momentum Apps | d880f9bdf77bcb756a3d15da20ddc998eaf395e2 on fork/i18n-mntm-012 |
| Momentum Apps base | 85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4 |

The work began on Official 1.5.1 and was ported to Momentum. The private
firmware checkout is `~/flipper` in WSL. Firmware and app changes are
committed locally. The firmware checkout has no remote, and the app
commits above the upstream base are carried by `patches/momentum-apps-i18n.bundle`.

Since r22, the fork added app-owned English and Simplified Chinese
resources to 2048, Four in a Row, Snake 2, Flappy Bird, Geometry Flip,
Etch A Sketch, Hex Viewer, T-Rex Runner, Tetris, 15 Puzzle, BomberDuck,
Tic Tac Toe, Roots of Life, Simon Says, Barcode, QR Code, Morse Code,
Text to SAM, Tasks, and Hex Editor. The shared scroll
widget preserves words that fit on a line and reaches the last
complete line. BomberDuck shows results without field artwork behind
the text. Release r27 added app-owned catalogs to Image Viewer, Air Labyrinth,
Jetpack Joyride, Yappy Invaders, and Zombiez. Result views use their own text
regions, and Image Viewer bounds image loading to the supported bitmap
format. Release r28a localizes Solitaire, Slot Machine, and Scorched
Tanks. It also removes lettering from the Yappy Invaders enemy sprite and
reserves a clear background for the Zombiez health indicator. Release r29
localizes Pinball0, Asteroids, FMatrix, and the HC-SR04 distance sensor.
Pinball0 preserves custom filenames and scrolls them in the focused row.
The distance sensor separates its wiring instructions, measurement status,
and readouts.

## Build and open in FlipperEmu

For a fresh checkout, use the
[Momentum Apps bundle restore procedure](documentation/AppLocalization.md#restore-and-port-the-bundled-momentum-apps-changes).
In the firmware checkout, build the tag with its pinned submodules.

```sh
git switch --detach mntm-012-i18n-ui-r29
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r29.tgz /tmp/app-locales-r29.json
```

The Windows release is in
`C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r29`.
It contains the full DFU, update archive, SDK, 64 MiB FAT32 `sd.img`,
and `SHA256SUMS.txt`. The clean image was verified against all
2,152 files in the update resources and booted with its matching DFU.

To open a fresh device in FlipperEmu 0.2.0 x64, run these commands from
the Windows Flipper workspace.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r29').Path
$device = 'i18n-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r29.dfu"
```

For an existing profile, back up flash and the card, stage the changed
release files on a copy of its card, and verify the booted commit and
card mount. The default profile runs r29 with its existing 512 MiB card.
The staged update verified 29 changed release files and preserved 2,382
other files byte-for-byte. The installed FMatrix title and first menu
item displayed Simplified Chinese.
See `verification/default-firmware.txt`, `verification/default-sd-sync.txt`,
`verification/default-backup-path.txt`, and `verification/default-screen.txt`
in the Windows release.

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

The archive contains 258 FAPs and 116 FALs. The audit matched the packages
to their manifests and verified their declared locale packs. A total of
54 of 234 Momentum Apps FAPs ship Simplified Chinese. Among the remaining
180 FAPs, Paint, Pong, and WAV Player have verified language-neutral
controls. The other packages still need review.

The current bilingual interaction records include Pinball0's portrait menu,
settings, long table names, play, game over, invalid table, and tilt warning.
Asteroids exercises its splash screen, field, pause, resume, and exit.
FMatrix exercises its options, inverted display, range bounds, and animation.
The production HC-SR04 app opens its wiring screen, starts a measurement,
and reports an absent echo in FlipperEmu. Disposable fixture packages verified
ordinary and maximum Asteroids scores, restart, and the sensor's reading and
power-required screens. The fixture packages are absent from the release image.

The inventory contains 67 packages with bilingual evidence and 70 with
interaction evidence for the states listed in the table. It carries
77 packages with byte-matched evidence from the preceding release.
The firmware's shared renderer and both SD font assets were unchanged.

Use `verification/package-inventory.tsv` for package hashes, states,
and links to current and earlier evidence. Native LCD captures and logs are
under `verification/expanded-ui`. Replay scripts are under
`verification/harness`. The source audit lists 6,116 text candidates
and 261 potential placement issues. Resolve them in the relevant UI context.

The build and audit are under `build/l10n_work/r29`. Air Labyrinth's
motion sensor and physical HC-SR04 readings still need hardware coverage.
The Momentum baseline's manifest validator also skips the upstream
`.cli_gui` and `.f0_mtp` app IDs. Neither package is included in the
234 Momentum Apps FAPs counted by the audit. Space Playground,
Quadrastic, and other unreviewed apps remain in the coverage queue.
