# Firmware localization adaptation guide

Use this workflow for services, the updater, and statically linked
applications. A built-in menu app that builds to a FAP uses the
[App localization adaptation guide](AppLocalization.md).

## Adapt a screen

1. Find the code and assets that supply visible text. Check menu tables,
   formatted buffers, nested scenes, empty states, dialogs, and artwork.
2. Extend the owning catalog under the component's `locales/` directory.
   A new firmware catalog needs `catalog.json` with
   `{"scope": "firmware"}` and an `en-US.json` source catalog.
   Include the corresponding `zh-CN.json` entries for shipped screens.
3. Keep semantic resource keys stable across wording changes. Match an
   existing shared key when its meaning and layout requirements agree.
   Keep identifiers used by loaders, files, CLI commands, and protocols
   in their stored form.
4. Update the display call and test the scene in both shipped languages
   with long titles, narrow buttons, and representative values.

For example, add the source messages to the owner's `en-US.json`.

```json
{
  "language": "en-US",
  "name": "English",
  "messages": {
    "HealthTitle": "Device health",
    "HealthFilesFound": "%u files found"
  }
}
```

Add the translated values under the same keys in `zh-CN.json`.

```json
{
  "language": "zh-CN",
  "name": "中文",
  "messages": {
    "HealthTitle": "设备状态",
    "HealthFilesFound": "找到 %u 个文件"
  }
}
```

Use references in persistent controls and immediate lookups for formatting.

```c
#include <locale/locale_strings.h>

submenu_set_header_ref(submenu, L10N_REF(HealthTitle));
furi_string_printf(summary, L10N(HealthFilesFound), (unsigned)count);
```

For a legacy control that needs a longer-lived string, use
`locale_resource_read()` with caller-owned storage or copy into a
`FuriString`. Check the setter's ownership contract. See the
[API reference](Localization.md#native-application-api) for lifetime and
change-notification details.

## Check layout and assets

- Check the 128 × 64 landscape display and any 64 × 128 portrait views.
  Measure text in pixels with the selected font. Reserve room for icons,
  scrollbars, selection frames, and soft keys.
- Pass the complete label to the control. Selected menu items and settings
  values scroll through whole glyphs inside their allotted width. An
  unselected row previews the leading characters. Verify the last glyph
  and the reset when focus moves. Reserve the icon, arrow, and scrollbar
  columns before passing a width to the renderer.
- For your own one-line field, use `elements_draw_fitted_text()` with an
  explicit pixel budget or `elements_scrollable_text_line()` with
  `ELEMENTS_TEXT_SCROLL_AUTO`. The GUI refreshes while displayed text
  needs animation. For multiline dialogs, use a bounded text area and
  allow overflow to advance through complete pages. Shared locked-item
  and validation notices support Up and Down when a scrollbar is shown.
  Press OK or Back to close a notice. Use `FontCompact` to select FusionPixel12
  even when an asset pack supplies other fonts.
  Give FusionPixel12 12 pixels for the line plus any space needed around the text.
  Standard settings and submenus use 16-pixel rows in every language.
  Check the first row, last visible row, and selection after scrolling.
  Leave at least two clear pixels beneath an icon before its caption.
  Check these gaps against an unscaled screenshot from the emulator.
- Use `elements_button_bounded()` for custom rows with multiple soft keys.
  Budget the label, icon, and frame together and leave a gap between
  adjacent buttons. Any text that exceeds the budget scrolls through
  complete glyphs.
- Give text next to artwork its own column. Measure across that column
  after reserving the picture, the gutter and the screen margin. Use a
  separate baseline for each status line. Test the first and last
  glyphs, and check that the artwork and adjacent controls stay fixed
  during scrolling.
- Keep captions separate from image data. The bundled desktop animations
  use `Text: @i18n:DesktopBubbleWavesFarewell` in `meta.txt` and resolve
  the caption in `applications/services/desktop/locales/`. Use a plain
  resource for these captions. Custom animations can use literal `Text:`
  values. Distribute the bundled metadata with its matching firmware.
- Preserve printf conversions and GUI style markers. For Simplified
  Chinese, use spaces at boundaries with Latin letters and numbers.
- Put updater messages in the updater's firmware catalog. The RAM
  updater builds a minimal glyph set and embeds English and Simplified
  Chinese. Verify its progress and confirmation screens
  with the updater image.

## Add an optional system language

Add a canonical language-tag file to each firmware catalog you translate.
It can omit untranslated keys. Use the same language name across the
catalogs for that tag. FBT emits additional system languages into the
SD resource directory `locales/`.

You can also translate against an existing release. Export the matching
English template before creating the translation.

```sh
python3 scripts/locale_pack.py export-system \
  --root applications --output /tmp/system-en-US.json
```

For example, save this partial translation as `/tmp/fr-FR.json`.

```json
{
  "language": "fr-FR",
  "name": "Français",
  "messages": {
    "CommonSettings": "Réglages"
  }
}
```

Build the pack and copy it to `/ext/locales/fr-FR.l10n`.

```sh
python3 scripts/locale_pack.py translation --base /tmp/system-en-US.json \
  --source /tmp/fr-FR.json --output /tmp/fr-FR.l10n
```

Reopen **Settings → System → Language** and select the language. Return to
the launcher to check the translated Settings label and the English fallback
for an omitted message. Reboot to check
persistence. For characters outside FusionPixel12, use the
[indexed BDF fallback workflow](Localization.md#font-and-unicode).

## Upgrade or port the fork

1. Review changes between the old and target upstream releases under
   `applications/`, `assets/`, and the build scripts. Carry resource
   catalogs with their owning screens. Keep existing keys when their
   semantics survive the merge.
2. Reapply the integration layers against the target release. The
   [framework reference](Localization.md#upstream-maintenance) lists the
   locale service, builder, loader, thread cache, GUI, and font entry
   points to check.
3. Adapt new UI and asset captions. Check the SDK exports and rebuild
   affected apps and plugins. Use the updater and SD resources from the
   same revision as the DFU.
4. Boot a clean emulator device and upgrade a copy of an older device.
   Compare the clean card to the update archive before launch. Save the
   booted commit and capture evidence against the firmware and card used.
   Check startup, language changes, persistence, partial translations,
   core screens with the card removed, and the rebuilt app packages.
   Check the LCD in both languages and record any hardware-only paths.
   Include firmware shortcuts into bundled apps and exercise each visible
   control in its different states.
5. Run the release package audit from the
   [App localization adaptation guide](AppLocalization.md#audit-the-shipped-sd-card).
   Compare the new report against the preceding release. Record the UI
   states exercised, measured positions, and fixtures used. Keep a separate
   record of paths that require hardware or runtime data. The package audit
   can validate resources while an individual screen still needs review.

```sh
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt -j8 DEBUG=0 COMPACT=1 updater_package sdk_tree
```

Keep backups of the existing emulator card and internal state. For an
update, stage the managed files on a copy of the existing card. Use a
standalone SD image for a fresh test device.
