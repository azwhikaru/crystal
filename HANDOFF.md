# Flipper Momentum Localization Handoff (`r41` — `5c7e6428a`)

## Current Release & Git State
- **Remote**: `https://github.com/azwhikaru/crystal` (`main` branch, tag `mntm-012-i18n-ui-r41`)
- **Base Build Commit**: `5c7e6428a` (API **`87.8`**; tag `mntm-012-i18n-ui-r41` updated to self-contained vendored commit)
- **Bundled Apps (`applications/external`)**: vendored directly in the repository (imported from `17c72b424` on `fork/i18n-mntm-012`, 11,574 files); obsolete `patches/momentum-apps-i18n.bundle` removed
- **Legacy font naming cleanup**: Zero legacy font references remain in either main repo or submodule. Internal files use `unicode_font.{h,c}` and `scripts/generate_unicode_font.py`; compact sorted binary-search SD index uses **`UFN2`** magic (`606,972 B`, 37,935 glyphs).

## 标准压缩与构建规范（长期执行）
1. **干净工作树构建**：先本地 commit 再从干净工作树构建，确保产物 `dirty: false`（`Git Commit: <hash> (0)`），可精确复现。
2. **固定构建命令**：
   `FBT_NO_SYNC=1 ./fbt -j$(nproc) DEBUG=0 COMPACT=1 DIST_SUFFIX=<tag> UPDATE_VERSION_STRING=<tag> updater_package`
3. **主固件（`IS_BASE_FIRMWARE`）**：启用 `-Oz` + `-flto -ffat-lto-objects` + 链接 `-flto=auto -flto-partition=1to1 -Oz`。
4. **更新器（`FURI_RAM_EXEC`）**：仅启用 `-Oz`，**不启用 `-flto`**（避免与 `--wrap=snprintf`/`vsnprintf` 链接冲突），并在 `#ifdef FURI_RAM_EXEC` 下剥离未使用的原生 u8g2 字体与解码路径。
5. **数据压缩与瘦身**：
   - 固件内置词库 `locale_catalog` 使用 **Block-16 规范 Unicode 字符哈夫曼压缩**（在 `test_locale_host.c` 中做全量逐字节往返校验）。
   - 内置 `FusionPixel12` 字形使用 **Block-of-8 4-bit 行 XOR 规范哈夫曼压缩**。
   - 定期清理已确认零引用的固件死词条（保留 `DesktopBubble*` 动态引用及 `unit_tests`）。
6. **体积与 ABI 门禁**：每次构建必须核验 `firmware.dfu <= 880,640 B`、`updater.bin <= 131,072 B`、API 版本保持 `87.8`。

## Key `r41` Optimizations & Fixes
- **Flash headroom & size reduction (`24ebf91b9`, `5c7e6428a`, combined `-12,356 B`)**:
  - `firmware.dfu`: `878,265 B` -> **`870,281 / 880,640 B`** (**-7,984 B**, **+10,359 B free**)
  - `firmware.bin`: `877,956 B` -> **`869,972 / 880,640 B`** (**-7,984 B**, **+10,668 B free**)
  - `updater.bin`: `127,625 B` -> **`123,253 / 131,072 B`** (**-4,372 B**, **+7,819 B free**)
  - `locale_catalog` compressed from `20,456 B` -> **`11,949 B`** (**-8,507 B**, Block-16 canonical Unicode-char Huffman, `523` IDs, `569` symbols, `max_len=13`, `33` blocks, `8,625 B` stream, `2,048 B` static `.bss` ring with critical-section copy + stack helper for `locale_app_ref`).
  - Removed **63 unique verified dead firmware locale keys** (64 entries across `subghz`, `locale`, `updater`; preserved `DesktopBubble*` and `unit_tests`), shrinking built-in `FusionPixel12` from `592` -> **`580` glyphs** (`7,277 B` -> **`7,114 B`** Huffman stream).
  - Stripped unused native u8g2 fonts/decoder under `#ifdef FURI_RAM_EXEC` in `canvas.c` and enabled `-Oz` (without `-flto`) on `updater` in `site_scons/firmwareopts.scons` & `firmware.scons`.
  - Earlier removed dead `u8g2_font_haxrcorp4089_tr` (`-956 B`).
- **Battery Info UI fixes (`24ebf91b9`)**:
  - `applications/settings/power_settings_app/views/battery_info.c`: raised stat boxes (`y = 28`, `height = 22`) so `y = 50..63` is clear for the `14 px` bottom buttons; switched to `FontSecondary` before `elements_button_left()`/`elements_button_right()` & width checks (fixing squished 7 px Chinese button labels) and restored `FontBatteryPercent` for uptime (`y = 60`).
  - `applications/settings/power_settings_app/locales/{en-US,zh-CN}.json`: tightened `PowerSettingsAppLuLuVLumA` to `"%lu.%luV %lumA"` so `"5.0V 480mA"` fits cleanly inside the 67 px speech bubble without scrolling/clipping.
- **Native u8g2 font `AlignCenter` & battery indicator fix (`7cba4dd16`)**:
  - `applications/services/gui/canvas.c` (`canvas_draw_str_aligned`) & `applications/services/gui/elements.c` (`elements_multiline_text_bounded`, `elements_draw_fitted_text`): restricted the `AlignCenter` descender shift `(ascent - descender) / 2` strictly to `canvas->use_unicode_font`, restoring upstream `ascent / 2` for native u8g2 fonts (`FontBatteryPercent`, `FontBigNumbers`, `FontKeyboard`, asset-pack fonts). Eliminates the 1 px upward shift in the status bar battery icon and restores natural centering for `FontBigNumbers` without per-view workarounds.
- **Text Scroll naming & single entry (`e9a3d6e96`)**:
  - Renamed scroll options in `applications/settings/system/locales/{en-US,zh-CN}.json` to **`Standard` / `Loop`** (`标准` / `循环`).
  - Removed the duplicate Text Scroll entry from `Momentum -> Interface -> General` and cleaned unused keys `MomentumAppMarquee`, `MomentumAppStandard`, `MomentumAppTextScroll`. **Settings -> System -> Text Scroll** (`设置 -> 系统 -> 文本滚动`) is now the single canonical entry point.
- **Global vertical centering & container border clearance (`e9a3d6e96`, `042d9f725`, `0facdab4b`, `7cba4dd16`)**:
  - `clock_settings_module.c`: expanded `日期` (`ROW_1_H = 15`) and `闹钟` (`ROW_2_H = 15`) blocks (`ROW_0_Y=4/H=18`, `ROW_1_Y=26`, `ROW_2_Y=45`).
  - `file_browser.c`: upgraded to `LIST_ITEMS = 4u`, `FRAME_HEIGHT = 15`, `Y_OFFSET = 2`, 14 px highlight box (`icon +2`, `baseline +11`).
  - `archive_browser_view.{h,c}`: `MENU_ITEMS = 4u`, 13 px highlight box; context menu popup shifted to `y = 1`, `menu_height = (visible + 1)*row_height + 3`; status bar tab & clipboard `rframe`s set to `y = -1, h = 15` with baseline `10`; localized sentinel `"/app:search/Search for files"` via `ArchiveSearchFiles` (`"Search for files"` / `"搜索文件"`).
  - `button_menu.c`: lifted button label baseline to `y + 1 + ascent`.
  - `desktop_view_lock_menu.c` & `locale/locales/zh-CN.json`: popup labels at `y = 15, 31, 47`, widened popup frame to `88 px` (selection frame `80 px`), `elements_draw_fitted_text(..., 74, ...)`, and tightened `LocalePINLockOFF` to `"PIN 锁+关机"`.
- **Soft-key button padding & icon centering (`25d589a08`)**:
  - `elements.c` & `dialog_ex.c`: `MAX(12u, font_height + 2)` (`14 px`) button height, lifted baseline, vertically centered icons.
- **Selectable Text Scroll style (`Standard` / `Loop`) (`25d589a08`, `e9a3d6e96`)**:
  - `system_settings.c`: `Text Scroll` (`文本滚动`) bound to `momentum_settings.scroll_marquee` + `momentum_settings_save()`.
  - `elements_i.h`, `gui.c`, `elements.c`: `elements_draw_span_clipped()` with `u8g2_SetClipWindow()` strictly clipped to `[x, x + width)` (`50 ms` redraw period, `20`-tick / `1.0 s` head hold, `18 px` loop gap).
- **Localized FAP stack overflow & Settings -> About crash fix (`4c0b49c2f`)**:
  - `locale_read_pack()` heap-allocates `LocalePackHeader` (104 B); `flipper_application_alloc_thread()` enforces minimum **`2048 B`** stack whenever `app->locale_binding != NULL`; `about/application.fam` raised to `2 * 1024`.
- **Passport barcode overlap fix (`4c0b49c2f`)** & **Input app name localization (`31f3e624`)**.
- **Font engine (`unicode_font.c`)**: 16-slot LRU glyph cache, negative bitmask, compact sorted **`UFN2`** binary-search index (`606,972 B`).
- **Generality & safety APIs (API `87.8`)**: CLDR plural helper (`locale_plural_category()`, `locale_resource_plural()`, `locale_resource_plural_ex()`), order-independent `locale_format()` (`{0}..{9}`, `{{`/`}}`), and `@warning` lifetime docstrings on all 8 non-copying GUI setters.
- **Permanent test suite (`tests/locale/run_tests.py`)**:
  - `scripts/check_locale.py`: **523** firmware resources, **300** independent catalogs PASS.
  - `tests/locale/test_locale_tools.py`: **6/6 PASS**.
  - Host C (`test_locale_host.c`): **10,054 assertions PASS** (incl. exhaustive 3-pass catalog round-trip & ring wraparound + all 580 built-in glyphs pixel-for-pixel), 0 leaks, 0 open handles.
  - Dual-slot boot recovery: **3/3 PASS**.
  - C-vs-Python `format_signature` parity: **25/25 PASS**.
- **WSL `ccache 4.11.2`**: installed user-space at `~/.local/bin/ccache` (4.0 GB cap, 99.97% cacheable).

## Release Audit & Emulator Installation
- `scripts/audit_release_locales.py`: **259** FAPs, **116** FALs, **235** external FAPs (**230** with `zh-CN`), **0** candidates, **0** errors.
- Staged release: `C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r41\` (64 MiB `sd.img`: 2,153 files verified, `SHA256SUMS.txt` updated for `5c7e6428a`).
- FlipperEmu `default` running **`r41` (`5c7e6428`, API `87.8`)**:
  - Clean 512 MiB FAT32 `sd.img` preserving **all 2,473 files (incl. all user files)** with all 2,153 updated release resources overlaid.
  - E2E verified (`verification/r42-verify.log`):
    - `info device` (`mntm-012-i18n-ui-r41` / `5c7e6428` / `dirty: false` / API `87.8`), `0 [CRASH]`.
    - `free` heap: `136,528 / 187,616 B` free (min `136,168 B`, max block `136,272 B`, pool free `384 B`).
    - Visually verified across `r42-battery-info.png` (`5.0V 480mA` + full-height `返回`/`继续` buttons), `r42-desktop-battery.png` (unbroken top battery border), `r42-sys-en.png` (live `zh-CN -> en-US -> zh-CN` toggle), `r42-subghz.png` (compressed core Sub-GHz strings), `r42-passport.png`, `r42-clock-date-edit.png`, `r42-clock-alarm-edit.png`, `r42-sys-scroll-loop.png`, `r42-sys-scroll-std.png`, `r42-mntm-general-single.png`, `r42-fb-padded.png`, `r42-btn-about-p2.png`, `r42-archive-menu.png`, `r42-archive-ctx.png`, `r42-archive-padded.png`, and `r42-lock-popup.png`.
  - Cleanly stopped (0 running emulator processes) — double-click `Start-FlipperZeroEmu.cmd` to launch immediately.

## Workspace Cleanup
- WSL: stale build/backup dirs pruned.
- Windows: kept ONLY `FlipperZeroEmu-Windows-0.2.0-x64\`, `dist\f7-C\emu-mntm-012-i18n-ui-r41\`, `devices\default\`, and `HANDOFF.md`.

---

# Momentum localization handoff

**Current checkpoint** · 2026-12-21 · `mntm-012-i18n-ui-r40`

## r40 release (FusionPixel12 & localization hardening)

| Item | Pin |
| --- | --- |
| Firmware | `aee19e7947e2d95f863abaff1e0e91a52ea33bf0` (built from `8e844d84` + working tree committed here) |
| Momentum Apps | `ace01d1e473fdc4c87bf9c47296543e09126c6ad` (unchanged) |
| Target and SDK | F7, API 87.7 |
| Debian WSL artifacts | `dist/f7-C` (`*-mntm-012-i18n-ui-r40.*`) |
| Windows emulator artifacts | `C:\Users\Eris\Downloads\Flipper\dist\f7-C\emu-mntm-012-i18n-ui-r40` |

This checkpoint replaces the previous proprietary, metric-anomalous BDF with the
cleaned SIL OFL 1.1 / MIT `FusionPixel12.bdf` (derived from Fusion Pixel 12px
Mono `zh_hans` v2026.11.10; 37,935 glyphs; strict 12×12 cell with ascent 10,
descent 2, `x_offset >= 0`; 6 out-of-bounds glyphs removed; `U+2212` added as an
alias copy of `U+002D`). Built-in glyph packing adds lossless tight-bbox
cropping, auto modal `DEFAULT_METRICS`, and trims unused `0xA0..0xFF` and
`EXTRA_CHARACTERS` from flash (all 37,935 glyphs remain on SD).

Hardening fixes cover `locale_pack`, `locale_resource`, `locale.c`, `unicode_font.c`,
`utf8.c`, `text_box.c`, `elements.c`, `scripts/locale_resources.py`,
`scripts/locale_pack.py`, and a new `BORROWING_UI_APIS` static guard in
`scripts/check_locale.py`.

### Sizes and automated verification

- `firmware.bin`: 879,236 / 880,640 bytes (1,404 B free; +1,064 B vs r39b)
- `firmware.dfu`: 879,545 / 880,640 bytes (1,095 B free under C2 radio boundary; vs r39b's 31 B)
- `updater.bin`: 129,237 / 131,072 bytes (1,835 B free; -44 B vs r39b)
- 64 MiB FAT32 `sd.img`: 2,155 release files verified byte-for-byte, 28,343 KiB free
- Python tooling unit tests (BCP 47 singleton casing, `.fapnames` > 8192 B, cyclic include, duplicate JSON key, format/style mismatch, probe doubling): passed
- Host C unit tests (Cygwin GCC 12.4.0 `-Wall -Wextra -Werror -fstack-protector-strong`; ASan/UBSan libs unavailable on Cygwin): 245 assertions + 3 dual-slot boot recovery modes + 15 C-vs-Python format signature parity vectors passed
- `scripts/check_locale.py`: 585 firmware resources, 300 independent catalogs, `BORROWING_UI_APIS` guard (4/4 synthetic self-test): passed
- `scripts/audit_release_locales.py` (baseline `r39b` `layout-final.json`): 259 FAPs, 116 FALs, 235 external FAPs (230 with `zh-CN` pack), 0 candidates, 0 `edge_overflow`, 0 `exceeds_area`
- FlipperEmu disposable profile (`r40-verify-disposable`, cleaned after test; `default` left untouched on `r39b`): booted cleanly with zero `[CRASH]`, SD mounted (FAT32 64,000 KiB total / 28,160 KiB free). Native 128×64 screenshots verified `FusionPixel12` in `zh-CN` (System Settings, Sub-GHz RAW menu, GPIO menu), `en-US` (Sub-GHz RAW menu, `example_locale.fap`), `fr-FR` (`example_locale.fap`: `Langues`, `Bonjour !`, `Fallback label`, `Langue : fr-FR`), Fault A (corrupted `/ext/locales/fr-FR.l10n` handled gracefully with zero crash in both `example_locale` and Archive Info `Back`), and Fault B (deleted `/ext/apps_assets/example_locale/locales/en-US.l10n` auto-restored on relaunch). Note: `11-archive-info-fr.png` stayed on `Browser` due to button timing, so the French `Retour` system button remains verified from `r39b`; `09`/`09b` captured `<English>` before the language row updated visually, though `10-example-fr.png` confirmed `fr-FR` activation.

## r39b release (prior default installation)

**Prior checkpoint** · 2026-12-21 · `mntm-012-i18n-ui-r39b`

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

