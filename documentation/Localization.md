# Localization

This firmware provides a UTF-8 resource framework for the firmware itself,
native applications (FAPs), and independently distributed native plugins
(FALs). English (`en-US`) is the required source language for every catalog.
The firmware also includes Simplified Chinese (`zh-CN`) and starts in that
language on a fresh installation.

For step-by-step workflows, see the
[Firmware localization adaptation guide](FirmwareLocalization.md) and the
[App localization adaptation guide](AppLocalization.md).

## Architecture

- Firmware and statically linked application resources are compiled into a
  deduplicated, read-only flash catalog for English and Simplified Chinese.
  Their source catalogs remain in the directories owned by their applications.
  The RAM-resident updater links only the resource literals it references.
- Each FAP or independently distributed FAL owns its own resource namespace
  and language files. FBT compiles these files into compact indexed packs and
  includes them in the application's existing non-loadable `.fapassets`
  section. Application text is therefore versioned together with the app.
  Shared application labels may be duplicated in different app catalogs.
- The loader binds the pack namespace to the application's actual asset
  directory for the lifetime of the loaded executable. A renamed FAP still
  finds its resources. Native plugins can use their own packs independently of
  the host application. The firmware validates the installed packaged locale
  headers and restores missing assets. It also verifies the packaged English
  fallback when reusing installed resources.
- The locale API owns language selection, name discovery, fallback and text
  resolution. APPs use the same current language as the system and have no
  separate language preference.
- Additional firmware languages are installed under `/ext/locales/`.
  A preference is a canonical BCP 47 language tag. Built-in languages use the
  existing RTC preference field. Other tags are saved in alternating internal
  storage slots. The RTC selector is changed only after the written slot has
  been verified, so an interrupted write preserves the previous preference.
  The selected tag is restored after reboot. Choose a language under Settings →
  System → Language. Left and Right cycle languages, and OK opens a list of
  installed languages.

The resolver tries the requested language and successively less specific
language tags in the relevant namespace before using its English default.
Simplified Chinese tags also fall back to the provided `zh-CN` resources.
Missing entries are permitted in translations. A missing or malformed
translation uses the next fallback. Built-in firmware defaults remain
available with the SD card removed.

## Source catalog convention

Place a catalog next to the application code.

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

The catalog metadata declares the ownership scope.

```json
{
  "scope": "app"
}
```

Use `"firmware"` for statically linked applications and firmware services.
Use `"app"` for FAPs and FALs. The required `en-US.json` declares semantic,
stable resource keys and their source values.

```json
{
  "language": "en-US",
  "name": "English",
  "messages": {
    "AppTitle": "My application",
    "ActionSave": "Save",
    "FilesFound": "Found %u files"
  }
}
```

Translations use identical keys. The `name` field contains the language's
display name. A missing key automatically falls back to the default language.

```json
{
  "language": "zh-CN",
  "name": "中文",
  "messages": {
    "AppTitle": "我的应用",
    "ActionSave": "保存",
    "FilesFound": "找到 %u 个文件"
  }
}
```

Keep resource keys stable when either translation changes. Use the canonical
language tag as the filename. Resource keys are ASCII identifiers. Resource
values are UTF-8, NUL-free strings of at most 511 bytes. Each application's
manifest ID determines its independent namespace. The build checks for key
collisions within a catalog and conflicting definitions within the firmware
namespace. The same resource key may have different values in different apps.

The source and translated format strings must preserve printf conversion
specifiers in the same order, including lengths, flags and widths, along with
GUI escape markers. This keeps format arguments valid for every translation.
For messages where translations need to reorder arguments safely, use
`locale_format()` with order-independent `{0}`..`{9}` placeholders (and `{{` /
`}}` for literal braces); the format signature tracks the placeholder set
independently of order. For grammatical plurals, use `locale_plural_category()`,
`locale_resource_plural()`, or `locale_resource_plural_ex()`.
Keep menu labels concise for the 128 × 64 display. Chinese text uses spaces
between adjacent Chinese and Latin text or numbers when they are mixed.
Loader names, file formats, command tokens, protocol identifiers, JavaScript
API names, and card or file data retain their original values.

## Native application API

Declare the catalog in the application's manifest.

```python
App(
    appid="my_app",
    name="My application",
    apptype=FlipperAppType.EXTERNAL,
    entry_point="my_app",
    fap_locales="locales",
    fap_category="Tools",
)
```

Include the SDK's resource header in the application.

```c
#include <locale/locale_strings.h>

// Immediately consume a translated format.
furi_string_printf(result, L10N(FilesFound), count);

// Persistent UI models store a reference instead of a borrowed string.
submenu_set_header_ref(submenu, L10N_REF(AppTitle));
submenu_add_item_ref(submenu, L10N_REF(ActionSave), index, callback, context);
```

`L10N_REF(Key)` produces a `LocaleResource` value containing a namespace,
stable resource ID and a format signature. These values may be retained in
models and static arrays. Resource-aware menu, submenu, variable-item,
popup, text/byte/number input, button, dialog and widget APIs keep the reference
and resolve it when needed. The legacy GUI APIs and `LocaleText` pair type remain available.

`L10N(Key)` is for immediate use, including formatting, drawing, or APIs
which copy the contents synchronously. Flash-resident strings have static
lifetime. Strings from SD packs are borrowed from a six-entry cache on the
calling thread. A borrowed pointer can be invalidated by six subsequent
distinct pack lookups, the thread exiting, or the owning native application unloading. Keep the resource reference
for longer-lived UI text, or copy it into owned storage.

```c
char label[64];
if(locale_resource_read(L10N_REF(ActionSave), label, sizeof(label))) {
    // label belongs to the caller.
}
```

`locale_get_tag()` returns the selected language. The generation counter
returned by `locale_get_generation()` changes on language or pack availability
changes. An application which caches formatted text can use this counter to
rebuild its owned strings. Usually an application is reopened after changing
the system language. For a running application which initiates a language
change itself, retain references or refresh any cached formatted text.

Subscribe to `locale_get_language_pubsub()` when an application needs an
explicit notification. A `LocaleLanguageChange` event contains the selected
tag and generation. Deliver the refresh through the app's event loop and
unsubscribe before the app exits. The callback runs in the task which
changed the preference. A repeated selection refreshes cached pack lookups.

An application which requires a stable default value may use
`locale_resource_default()`. File keys and application identities should
normally use explicit nonlocalized identifiers. The firmware exposes the
locale resource APIs in its SDK.

## Building language resources

FBT automatically compiles and packages `fap_locales`.

A reusable C component can own a catalog of its own. Other catalogs
may include it by listing relative catalog directories in
`catalog.json`, for example:

```json
{
  "scope": "app",
  "includes": ["../shared_render/locales"]
}
```

The compiler resolves these includes recursively, rejects cycles, scope
mismatches, duplicate IDs and conflicting translations, and generates a
pack under the consuming application's domain. FBT tracks all included
files as build dependencies. An independent app or plugin can use the
component catalog directly or include it in a larger catalog. This keeps
resources with their reusable source component and removes duplicate
translation maintenance across apps.

An embedded plugin (FAL) may share the host's private locale domain. Set
`fap_locales` to the same catalog directory used by the host and
`fal_locale_parent` to the host app ID. FBT requires an embedded
plugin with a declared dependency on that host. It generates the same
resource IDs and domain for both binaries, packaging the translations
once in the host's assets. Independently distributed plugins should
declare their own `fap_locales` without a parent so their translations
travel with the plugin and cannot collide with the host's resources.

The same builder and Python tools are distributed in the SDK for uFBT.
A conventional asset build also works with an SDK that supports the resource
API but lacks the new manifest field.

```sh
python3 scripts/locale_pack.py app \
  --source locales --domain my_app --output files --header locale_app_ids.h
```

For the conventional asset build, declare `fap_file_assets="files"` and
`cdefines=["LOCALE_APP_CATALOG"]` in the manifest, and make the generated
header available in the application source directory. The generated asset
subdirectory `locales/` is reserved for the compiler's language packs. Do
not include a second copy of the same packs in other app assets.

The locale compiler writes a versioned little-endian pack. Its index is an
open-addressed hash table of stable 32-bit unsigned resource IDs, offsets and
lengths. Each message has a content checksum. The firmware also compares
the message's format signature against the compiled resource reference before
using it. It validates file bounds, tag, namespace, UTF-8 and the message
terminator. A lookup reads one index entry at a time and the requested string.
The entire index and catalog stay on SD. Empty hash slots and bounded probes
terminate missing-key lookups.

The packed format is independent of the firmware build system and
translations can be compiled by the Python standard-library tool on any host.

### Add a system language without rebuilding firmware

Export the current firmware's English resource template.

```sh
python3 scripts/locale_pack.py export-system \
  --root applications --output system-en-US.json
```

Create a translation document, for example `fr-FR.json`, with the keys from
that template. It may contain only the messages being translated. Build and
install it on the SD card.

```sh
python3 scripts/locale_pack.py translation \
  --base system-en-US.json --source fr-FR.json --output fr-FR.l10n
```

Copy `fr-FR.l10n` into `/ext/locales/` and select the language in System
settings. A FAP with its own `fr-FR.json` will follow that preference.
Other FAPs use their own available fallback language. When a translation
is added to a firmware-scope source catalog, FBT automatically packages
the additional language for the SD card.

To add a translation to an application package, add the corresponding JSON
file to its catalog, then build and distribute that FAP or FAL. Applications
do not require a change to the system's message catalog.

## Font and Unicode

FusionPixel12 (derived from Fusion Pixel 12px Mono zh_Hans v2026.11.10, SIL OFL 1.1) is the primary system font. The build embeds glyphs from the
default shipped languages and installs the original BDF and its index under
`/ext/fonts/`. Additional glyphs are read on demand into a bounded cache.
FusionPixel12 uses a 12-pixel line box with a 10-pixel ascent and a 2-pixel descent.
Its bitmaps are drawn one row per pixel, including when an app selects
`FontCompact` to use FusionPixel12 with an active asset pack. Keep at least 12 pixels
for the text itself, then allow space for frames, icons, and adjacent rows.
Set the baseline using the selected font's ascent. See the [upstream font documentation](../assets/fonts/FusionPixel12-LICENSE.txt).

The base firmware embeds the glyphs from its own default English and
Chinese resource catalogs and printable ASCII (remaining glyphs load from the SD font). APP-only glyphs
are available from the indexed indexed FusionPixel12 font on the SD card, which
is also where native APP packages reside. The RAM updater retains a
smaller independently generated subset. Built-in glyphs share metric records
and omit padding bits between bitmap rows. Each glyph is decoded directly
into the existing draw buffer. This limits flash consumption and keeps
the core language selection available without an external font.

If a language uses characters outside FusionPixel12, an optional BDF fallback font
can be provided with the same small-screen metrics.

```sh
python3 scripts/locale_pack.py font \
  --source my-language.bdf --language ko-KR --output locale-assets
```

Copy the generated `fonts/` directory into `/ext/locales/`. The renderer first
uses FusionPixel12, then the selected language's fallback font and its parent tags.
A font named `und` supplies additional shared glyphs regardless of language.
It reads glyphs by offset and never loads an entire BDF into RAM. Glyphs
must fit the supported bitmap metrics (up to 24 pixels wide and 16 high,
with an ascent no greater than 11 and a descent no greater than 2).

UTF-8 text decoding, wrapping, scrolling, cursor movement and deletion
operate at Unicode scalar boundaries. FAT paths use UTF-8 at the storage API
and are converted to UTF-16 at the filesystem boundary. The CLI also accepts
UTF-8 input.

The text, byte and numeric keyboards resolve the short confirmation label
`GuiKeyboardSave` through the same resources. A check mark fits the fixed-size key when a translation
is wider than the available pixels.

The renderer still uses scalar-based left-to-right bitmap text. Optional
fallback fonts extend glyph coverage for scripts with independently rendered
characters. Full bidirectional layout, contextual glyph shaping, grapheme
cluster editing, and locale-specific plural grammar are future extensions.
For a device of this size, these should be implemented without loading
large Unicode tables or entire language/font packs into the application heap.

## Upstream maintenance

1. Keep the owned source catalogs and semantic keys when merging firmware
   updates. Update source values and translations where the upstream message
   changes. Extract any new user-facing literals into the relevant catalog.
2. Keep native application IDs stable and rebuild their FAPs with their own
   language packs. Rebuild separately distributed FALs as well. Old
   applications from the previous fork which looked up app-specific strings
   in the firmware's catalog need to be rebuilt with the new convention.
3. Run the resource validator. It checks namespace ownership, missing keys,
   printf and GUI formatting, Chinese spacing, built-in FusionPixel12 coverage and
   literals passed to known UI calls. It also follows simple assignments,
   indexed text tables, and formatted buffers within a source file. Review
   text supplied across files, application assets, and rendered layouts in
   each supported language. Momentum's bundled first-run and post-update
   slides keep artwork in the package and draw their captions from the
   firmware catalog at runtime. Bundled desktop animations resolve captions
   from the desktop catalog. Custom slides and animations can carry their
   own text.
4. Build the firmware and SDK, install the matching SD resources, and test
   language selection, fallback and the application's entry points.

```sh
python3 scripts/check_locale.py
FBT_NO_SYNC=1 ./fbt DEBUG=0 COMPACT=1 updater_package
FBT_NO_SYNC=1 ./fbt DEBUG=0 COMPACT=1 fap_example_locale
```

The [Locale Example](../applications/examples/example_locale/) includes
English, Simplified Chinese and French. Its French catalog intentionally
omits one resource to demonstrate per-message English fallback.

To port the framework to another compatible firmware tree, carry the locale
service, resource compiler and manifest integration, loader binding and asset
validation, the small thread-owned cache hook, and the resource-aware GUI
and UTF-8/font adapters. The JSON catalogs, binary pack compiler and
application-facing resource API can be reused. The actual integration and
UI call sites should be checked against the target upstream's SDK and layout
changes.

| Layer | Files and integration points |
| --- | --- |
| Source resources | Each owner's `locales/catalog.json` and language JSON files |
| Compiler and validator | `scripts/locale_resources.py`, `scripts/locale_pack.py`, `scripts/generate_locale_catalog.py`, `scripts/check_locale.py` |
| Firmware resource API | `applications/services/locale/locale_resource.h`, the locale service implementation and generated catalog |
| Native app build | `fap_locales` in the app manifest, FBT's app-asset builder and matching uFBT SDK |
| Native app loading | `lib/flipper_application/` asset extraction and namespace registration |
| GUI integration | Resource-aware controls in `applications/services/gui/` and the thread-owned resource cache |
| Unicode rendering | `lib/toolbox/utf8.*`, GUI canvas and text layout, the FusionPixel12 generator, compact sorted `UFN2` font indexes, 16-slot LRU and missing-font caches, and optional fallback font packs |

An upstream port can keep the resource keys, application namespaces, pack
format and app API unchanged. Rebuild the SDK against that upstream, retest
its loader and filesystem behavior, and extract any new interface text.
Both firmware and app packs can then be distributed through their normal
update paths.

## Resource use and trade-offs

Compact Momentum releases retain informational, warning and error logs in
the base image. Debug and trace logging sites remain available in debug
builds. External apps retain their own logging levels.

The default firmware catalog uses flash and does not require a resident heap
index. A FAP's language packs increase its SD package size while the
non-loadable section stays out of its execution memory. The loader reads fast
ELF relocations through a 128-byte buffer. This leaves the relocation
tables on the card while it allocates RAM for the app's code and data.
The FAP/FAL binary format is unchanged. The lookup index
uses a deliberately sparse hash table, trading inexpensive SD storage for
bounded random lookup without an in-RAM index.

For external text, each participating thread keeps a six-entry LRU cache.
Each entry holds at most one 512-byte NUL-terminated message. App threads
allocate exact-sized text lazily and release it at thread exit. A long-lived
plugin host releases its own entries for the plugin when detaching it.
The permanent GUI task reserves one reusable cache at startup, preferably
in the spare SRAM pool. Its six fixed text slots avoid persistent small heap
allocations between the large FAP execution sections. Cache misses read
directly into the reusable slots. This keeps the application heap available
as contiguous blocks when switching between apps.

Persistent GUI models keep resource references and avoid duplicating
localized labels. The maximum text payload remains 3 KiB per participating
thread, with small metadata and transient I/O allocations. The GUI cache
reserves this capacity once, while app thread allocations follow actual
message lengths.

Uncached SD lookups cost more than direct flash reads. The cache and indexed
format reduce repeated operations, but large dynamic text views can still
perform multiple storage reads. The English app pack is verified when the
installed asset signature is reused, so application launch also performs
bounded streaming I/O. If an SD card becomes unreadable while a FAP is
running, resources already resolved may still be visible for a short time.
Uncached app messages depend on its packaged SD resources; reloading the
application restores a missing extracted asset if the source FAP is intact.
The firmware's built-in defaults do not depend on the SD card.
