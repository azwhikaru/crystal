# App localization adaptation guide

Each FAP and independently distributed FAL owns a locale namespace. Its
packages carry the translations in their asset sections. The app follows
the system language and resolves missing entries through the language
fallback chain to the package's English catalog.

## Add the catalog

The [Locale Example](../applications/examples/example_locale/) is a
working starting point. Put the catalog beside `application.fam`.

```text
my_app/
  application.fam
  my_app.c
  locales/
    catalog.json
    en-US.json
    zh-CN.json
    fr-FR.json
```

Use `{"scope": "app"}` in `catalog.json`. Add `fap_locales="locales"`
to the app's manifest. Keep `appid` stable across releases because it
defines the resource namespace.

```python
App(
    appid="my_app",
    name="My App",
    apptype=FlipperAppType.EXTERNAL,
    entry_point="my_app",
    requires=["gui"],
    fap_category="Tools",
    fap_locales="locales",
)
```

Create a complete `en-US.json`.

```json
{
  "language": "en-US",
  "name": "English",
  "messages": {
    "Title": "My App",
    "ActionSave": "Save",
    "FilesFound": "%u files found"
  }
}
```

Add another language in a UTF-8 file named for its canonical tag. This
`fr-FR.json` intentionally relies on English for two messages.

```json
{
  "language": "fr-FR",
  "name": "Français",
  "messages": {
    "ActionSave": "Enregistrer"
  }
}
```

Preserve printf conversions and GUI markers. When an app reads standard
labels from a data file, map its known tokens to locale keys at the UI
boundary. For example, the Infrared app can display a translated label
for `Vol_up` while using the original token to identify the signal.
User-authored names can pass through as text.

## Localize the name in the launcher

Add the optional `AppName` key to `en-US.json` and translate it in
each language catalog. Use a single line of 1 to 95 UTF-8 bytes. The
firmware build and matching SDK place these translations in a
small FAP metadata section. The app browser, Archive, and menu pickers
can display the name before the app loads. The installed path and
manifest name remain the app's identity for launch and existing clients.
The browser checks the system language, its parent tags, and the English
package entry. Packages that predate this metadata keep their normal
name lookup.

Use `L10N(AppName)` when the title inside the app has the same wording.
Keep specific screen titles in their own keys.

## Choose an API by lifetime

```c
#include <locale/locale_strings.h>

submenu_set_header_ref(submenu, L10N_REF(Title));
submenu_add_item_ref(submenu, L10N_REF(ActionSave), 0, on_save, context);
furi_string_printf(summary, L10N(FilesFound), (unsigned)count);
```

- Keep `L10N_REF(Key)` values in persistent UI models and static tables.
  Reference-aware controls resolve the label at display time.
- Consume `L10N(Key)` within the current call for drawing, formatting, or
  a setter that copies bytes. Pack results share a six-entry thread-local
  cache. Make an owned copy before retaining text or passing it across
  a thread or callback.
- For a buffer you own, call
  `locale_resource_read(L10N_REF(ActionSave), label, sizeof(label))`.
  Handle a false result and measure the rendered width.
- Use `locale_get_tag()` for the current language and
  `locale_get_generation()` when caching formatted text. If a running app
  needs an explicit notification, subscribe to `locale_get_language_pubsub()`
  and queue a refresh on the app's event loop. Read the current tag when
  handling the event and unsubscribe on exit.

Use `L10N_VERBATIM("...")` for a reviewed language-independent
identifier, filename or structural symbol that has to remain a compile-time
constant. The macro retains the original bytes. Do not use it for prose
that should follow the system language.

The text-box control also supports `text_box_set_text_ref()` (SDK 87.7)
for retained resource text and resets its wrapping on a language change.
Custom renderers can use `canvas_current_font_ascent()` (SDK 87.7) to
reserve space for the complete glyph above the baseline.

## Build and ship the resources

### FAP

Build with the SDK from the intended firmware release. In the firmware
tree, the following commands validate the catalogs and build the example.

```sh
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt DEBUG=0 COMPACT=1 fap_example_locale
```

The example FAP is `build/f7-firmware-C/.extapps/example_locale.fap`.
Copy it to the SD card and launch it from the app browser. For a
standalone project, activate the matching fork SDK in uFBT and run
`ufbt` from the app directory. The SDK ships the same locale build tools.

The builder adds the packs to `.fapassets`. Distribute the rebuilt FAP
when an app translation changes. SDK headers and generated packs are
build outputs.

### FAL

For a separately installed native plugin, declare `fap_locales` on its
`FlipperAppType.PLUGIN` manifest with its own `appid` and catalog.

For an embedded plugin sharing a host catalog, set `fal_embedded=True`,
include the host ID in `requires`, and set `fal_locale_parent` to the
host ID. Both manifests point `fap_locales` to the same catalog directory.
The host embeds one copy of the packs and the plugin uses its namespace.

### Component catalogs and conventional asset builds

Set `"includes": ["../common/locales"]` in `catalog.json` to include a
component catalog of the same scope. The builder tracks the included
files and rejects cycles and conflicting messages.

With an SDK that exposes the locale API and uses a conventional asset
builder, generate the packs and ID header from the app directory.

```sh
python3 /path/to/firmware/scripts/locale_pack.py app --source locales \
  --domain my_app --output files --header locale_app_ids.h
```

Declare `fap_file_assets="files"` and `cdefines=["LOCALE_APP_CATALOG"]`
in the manifest. Keep `locale_app_ids.h` on the app's include path. The
generated `files/locales/` directory goes into the package.

## Fit localized text on the LCD

Pass the complete UTF-8 label to menus and widgets so the shared controls
can reveal overflow. Focus a list item to read the rest of a long label.
Use `elements_draw_fitted_text()` with SDK 87.5 or later for a
custom single-line label. Reserve a pixel rectangle for the label
after allocating space for icons, neighboring fields, and scrollbars.
The helper consumes UTF-8 text during the call and scrolls overflow on
the shared GUI timer. It requires no temporary string allocation.

```c
canvas_set_font(canvas, FontSecondary);
elements_draw_fitted_text(canvas, 4, 3, AlignLeft, AlignTop, 78, L10N(Title));
elements_draw_fitted_text(canvas, 124, 3, AlignRight, AlignTop, 36, value);
```

Use `elements_button_bounded()` with SDK 87.6 or later when a row has
multiple soft keys. Include the directional icon and frame in each width
budget. Give neighboring buttons disjoint regions.

The GUI timer handles standard views and viewports that request automatic
scrolling. Some controls, including the main menu and file browser,
pass their own scroll position to the same renderer. A screen using
`gui_direct_draw_acquire()` has its own drawing loop and must redraw
to advance its text. A standard viewport can participate in the shared
timer.

Older SDKs expose `elements_scrollable_text_line()` and its centered
variant. Pass `ELEMENTS_TEXT_SCROLL_AUTO` to enable the same scrolling
behavior. Reuse a `FuriString` for those APIs when drawing formatted
values. The ellipsis argument is reserved for compatibility.

Keep names embedded in artwork and data tables in the app's catalog.
The Resistance Calculator draws its readout labels and color names around
the resistor graphic. The Pomodoro guide draws localized copy beside the
QR code. Tuning Fork stores instrument and tuning resource references
alongside the pitch data. Keep scale names, frequencies, or other data
needed by the program in their native representation and format a
separate display string.

Build the text budget around the longest expected formatted value.
Check sign, precision, units, maximum counts, and late-arriving data.
For a dashboard, budget each value and heading independently. Keep
artwork and text in separate regions. Use a fixed header and a scroll
widget for long About text. Give the widget an explicit margin and a
scrollbar column.

Use `widget_add_text_box_element()` with pagination enabled for
multiline text that can exceed its region. Leave room for captions
when placing text beside artwork. Use a text-scroll widget for longer
copy that needs manual navigation. Scroll to the last line with a
fixture that mixes fonts and includes characters with descenders. Keep
paragraph breaks in the catalog and let the widget measure line breaks.

When upstream stores a label in a bitmap, keep the artwork and draw the
localized label in its own region. Minesweeper covers two title
rectangles shared by every animation frame before drawing the resource.
Check every frame for artwork under those rectangles. Map packaged
names to stable resources and display custom filenames as entered.
Give a selected filename time to scroll from its first glyph through
its final glyph. Flizzer Tracker preserves the QR code and renders
the help instructions in a separate column. Its grid keeps compact
tracker notation with a localized caption for the selected field.

Use a text resource with a field-specific width for each caption.
Chess uses FusionPixel12 for localized status and smaller ASCII for standard
move notation in separate rows with a clear pixel gutter. Keep fixed
quantities, units, and move notation readable at their maximum lengths.
For settings, keep the shared 16-pixel rows and exercise selection
with both a label and its longest value.

Count glyph advances before dividing a single row into fields. Include
the actual unit glyph, signs, spaces, and the largest values the control
can display. In the Scorched Tanks HUD, two digits and the degree sign
need 24 pixels with FusionPixel12. The four fields have separate widths and
pixel gutters.

## Verify a release

1. Build with the release SDK and launch the FAP in English and
   Simplified Chinese. Open the nested scenes and error states. Check
   labels from data and artwork along with direct GUI text. Reserve a
   12-pixel line for FusionPixel12. Check the first and last pixel rows of the
   text, and leave at least two clear rows below an icon before drawing
   its caption. Measure the layout on the emulator's LCD at native size.
   Check the beginning and the end of a scrolling label, the initial
   position after changing selection, and the final page of a notice.
2. Install a matching test system pack on an emulator card, select its
   language in **Settings → System → Language**, and reopen the app.
   Check its translations and English fallback. The Locale Example has
   a partial French catalog for this test.
3. Rename a test copy of the package and launch it. Confirm that the
   application still resolves its own resources. Upgrade from the
   previous package and confirm the new strings. For FALs, exercise
   the host while loading and unloading the plugin.
4. Rebuild and test against the target SDK after a firmware port.
   Ship the package with its firmware API compatibility.

## Audit the shipped SD card

Run the audit against the completed update archive. It includes every
packaged FAP and FAL, including applications from the Momentum Apps
submodule.

```sh
python3 scripts/audit_release_locales.py path/to/update.tgz app-locales.json
python3 scripts/audit_release_locales.py path/to/new-update.tgz \
  new-app-locales.json --baseline app-locales.json
```

The report maps each package to its manifest, compares declared language
packs with the packaged data, and lists literal-text and layout candidates.
A missing or stale declared pack fails the audit. The baseline check
also rejects new raw overflows that the static measurement recognizes.
Each candidate needs review in context. Dynamic values, text baked
into artwork, orientation, and overlap between independently drawn
controls require LCD checks.

Record the exact package, entry route, language, and states exercised.
Distinguish an entry-screen capture from a run that exercises settings,
input, results, and error paths. Link each run to screenshots at LCD
resolution and to the package hash. Carry an earlier run forward only
when the package is byte-identical and the shared renderer, fonts, and
resources used by that run still match. Reproduce hardware-dependent
screens with a fixture where the emulator can model the device and
record which behavior still needs hardware.

Use a disposable emulator profile for synthetic data. A prepared save,
table, or input sequence can exercise the shipped FAP through its normal
entry point. If a rare layout needs a fixture build, record that evidence
as fixture evidence and also run the controls of the shipped FAP.
Verify that the release archive and SD image contain only the intended
packages.

Open an app through the routes people use, including firmware shortcuts.
For Nightstand Clock, short-press Left on the desktop. Press OK to start
and stop the stopwatch, press OK again to resume, and press Left to
reset. Check English and Simplified Chinese with both time formats and
exercise the morning and afternoon labels.

## Restore and port the bundled Momentum Apps changes

The firmware pins a local Momentum Apps revision. The incremental
bundle at `patches/momentum-apps-i18n.bundle` carries the app changes
above the upstream base. On a new checkout with an empty
`applications/external` directory, import the base and bundle before
the first full build.

```sh
repo=$(git rev-parse --show-toplevel)
apps="$repo/applications/external"
git init "$apps"
git -C "$apps" fetch --depth=1 \
  https://github.com/Next-Flip/Momentum-Apps.git \
  85b0cdb4e7dec08d16db6ceea3ec3fc5078bedb4
git -C "$apps" fetch "$repo/patches/momentum-apps-i18n.bundle" \
  refs/heads/fork/i18n-mntm-012
git -C "$apps" checkout --detach FETCH_HEAD
git -C "$repo" submodule init applications/external
git -C "$repo" submodule absorbgitdirs applications/external
git -C "$repo" submodule update --no-fetch applications/external
git -C "$repo" submodule update --init --recursive
```

For a new upstream revision, inspect or cherry-pick the app commits
above the listed base, rebuild the FAPs, and run the package and emulator
checks. Keep each app's manifest ID, locale directory, and resources
together. Update the firmware's submodule pin and incremental bundle
when recording the port.
