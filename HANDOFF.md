# Momentum localization handoff

## Release pins

| Item | Revision |
| --- | --- |
| Firmware branch | fork/momentum-mntm-012 |
| Momentum base | mntm-012 at e1784e741 |
| Emulator release | mntm-012-i18n-ui-r34 at 9223f5aef |
| Target and SDK | F7, API 87.4 |
| Momentum Apps | bc02cb04f8000853cd62674acf55d25a08c0b458 on fork/i18n-mntm-012 |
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
and readouts. Release r30 localizes Space Playground, Quadrastic, and
Heap Defence. Space Playground applies and preserves simulation settings.
Quadrastic uses localized text for its menus, credits, and results.
Heap Defence renders a translated title over its result animation.
Arkanoid gives its score a dedicated area and updates ball movement
independently of drawing. Game of Life fills the field before its first draw.
Release r31 adds Yatzee and IconEdit. Yatzee presents score categories on a
dedicated list. IconEdit fits its drawing commands, help, dimensions, and
export dialogs within the LCD. The browser reads translated names packaged
with all 59 localized Momentum FAPs before loading their code.
The compact built-in Zpix records preserve the original glyph metrics and pixels.
Release r32 adds package-owned locales and display names to Blackjack,
Video Poker, Tanks, and Air Arkanoid. The card games separate captions
from card artwork. Tanks reserves its status column and result panel.
Air Arkanoid renders its title, options, and sensor message as text.
Release r33 adds app-owned catalogs to USB MIDI, Minesweeper, Chess, and
Multi-Dice. Minesweeper draws its title over the existing animation and
reserves a full-height status footer. Chess separates its localized
status from ASCII move notation. Multi-Dice reserves up to two rows for
rolls and scrolls long answers. Release r34 adds the Video Player and
Flizzer Tracker catalogs. Video Player localizes file and playback
state messages and validates the container before loading frames.
Flizzer Tracker replaces the baked help text, reserves an editor
caption strip, and explains its compact notation in the selected
language.

## Build and open in FlipperEmu

For a fresh checkout, use the
[Momentum Apps bundle restore procedure](documentation/AppLocalization.md#restore-and-port-the-bundled-momentum-apps-changes).
In the firmware checkout, build the tag with its pinned submodules.

```sh
git switch --detach mntm-012-i18n-ui-r34
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
python3 scripts/audit_release_locales.py \
  dist/f7-C/flipper-z-f7-update-mntm-012-i18n-ui-r34.tgz /tmp/app-locales-r34.json
```

The Windows release is in
`C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r34`.
It contains the full DFU, update archive, SDK, 64 MiB FAT32 `sd.img`,
and `SHA256SUMS.txt`. The clean image was verified against all
2,152 files in the update resources and booted with its matching DFU.

To open a fresh device in FlipperEmu 0.2.0 x64, run these commands from
the Windows Flipper workspace.

```powershell
$emu = (Resolve-Path '.\FlipperZeroEmu-Windows-0.2.0-x64').Path
$release = (Resolve-Path '.\dist\f7-C\emu-mntm-012-i18n-ui-r34').Path
$device = 'i18n-handoff'
New-Item -ItemType Directory -Path "$emu\devices\$device" -ErrorAction Stop
Copy-Item -LiteralPath "$release\sd.img" -Destination "$emu\devices\$device\sd.img"
& "$emu\FlipperEmu.cmd" -d $device run -f "$release\flipper-z-f7-full-mntm-012-i18n-ui-r34.dfu"
```

For an existing profile, back up flash and the card, stage the changed
release files on a copy of its card, and verify the booted commit and
card mount. The default profile runs r34 with its existing 512 MiB card.
The staged update verified 23 changed release files and preserved 2,408
other files byte-for-byte. The installed Flizzer Tracker editor displayed
its Simplified Chinese caption.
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
69 of 234 Momentum Apps FAPs ship Simplified Chinese. Arkanoid, Game of
Life, Paint, Pong, and WAV Player have reviewed language-neutral controls.
A further 160 Momentum FAPs still need a catalog or a review that
establishes language-neutral controls. The release has no bilingual
evidence for 301 of its 374 FAP and FAL entries.

The r30 production packages were tested in English and Simplified Chinese.
Space Playground was exercised with a legacy configuration, edited settings,
and a scrolling English row. Quadrastic was checked through its start,
settings, credits, pause, and return screens. Heap Defence was played to
its result animation and restarted. Arkanoid samples show movement, both
paddle boundaries, and a normal exit. Game of Life reaches successive
visible generations. A disposable Quadrastic fixture verified the result
screen at a score of 4,294,967,295. The fixture is absent from the release.

On r31, the production Yatzee package was exercised through its help,
dice, roll limit, category selection, and score record. The production
IconEdit package was exercised through its tabs, drawing tools, duplicate
frame, frame rate, help, credits, dimensions, and PNG export confirmation.
The launcher displayed a translated package name and the original name
of an older package in the same list. Physical USB receipt and unusual
input files still need coverage.

On r32, both languages were checked from the release card. Blackjack
covers the title, settings, action selector, and dealer notice. Video Poker
covers the bet, held cards, outcome, and next bet. Tanks covers the mode
selector and single-player status column. Air Arkanoid covers the title,
settings, absent-sensor message, and playfield.

The r33 release card passed both language runs for four new apps.
USB MIDI covers the local controls, USB/IP note messages, and return to
the serial console. Minesweeper covers settings, help through the final
line, loss, and restart. Chess covers settings, move history, checkmate,
and saved board notation. The Chess speech effects use the original
English synthesizer. Multi-Dice covers all fifteen modes, including
six dice, the result timer, and sampled randomized answers.

The r34 release card passed both language runs in Video Player and
Flizzer Tracker. Video Player covers motion, pause, seeking, volume,
and invalid and truncated containers. Flizzer Tracker covers song,
instrument, and program views, audio settings, the help QR code,
file-name entry and cancellation, and the copy and paste menu.
Physical audio and the Tracker's less common file states still need coverage.

The inventory lists 73 packages with bilingual evidence and 85 with
interaction evidence for the observed states. It retains evidence for 83
byte-matched packages from the preceding release. Both SD font files
were byte-identical. The r31 font comparison covered all 699 built-in
firmware glyphs and 292 built-in updater glyphs.

Use \`verification/package-inventory.tsv\` for package hashes, states,
and links to current and earlier evidence. Native LCD captures and logs
are under \`verification/expanded-ui\`. Replay scripts are under
\`verification/harness\`. The source audit lists 5,739 text candidates
and 257 potential placement issues. A source candidate requires review
in the relevant UI context.

The build and audit are under \`build/l10n_work/r34\`. Minesweeper's
win screen and the less common Chess draw outcomes still need
interaction evidence. Air Labyrinth's motion sensor, Tanks co-op, and
physical HC-SR04 readings still need hardware coverage.
The Momentum baseline's manifest validator skips the upstream
`.cli_gui` and `.f0_mtp` app IDs. The release inventory covers the
packages included on the SD card.
