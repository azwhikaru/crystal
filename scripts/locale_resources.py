"""Read and validate UTF-8 locale catalogs shared by firmware, FAPs and tools."""
import ast
import json
import re
import zlib
from dataclasses import dataclass
from pathlib import Path

C_STRING = r'"(?:\\[\s\S]|[^"\\])*"'
FORMAT = re.compile(
    r"%(?:[1-9]\d*\$)?[-+ #0]*\*?\d*(?:\.\*?\d*)?(?:hh|ll|[hljztL])?[diouxXbBfFeEgGaAcspn%]",
    re.ASCII,
)
STYLE = re.compile(r"\x1b[#*!cr]")
TAG = re.compile(r"[A-Za-z]{2,8}(?:-[A-Za-z0-9]{1,8})*")
KEY = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
DEFAULT_LANGUAGE = "en-US"
CHINESE = "zh-CN"
MAX_TAG_BYTES = 31
MAX_NAME_BYTES = 47
MAX_TEXT_BYTES = 511


def decode_c_string(literal):
    return ast.literal_eval(literal.replace(r"\e", r"\x1b"))


def message_id(key):
    return zlib.crc32(key.encode("ascii")) & 0xFFFFFFFF


def domain_id(name):
    if name == "system":
        return 0
    if not re.fullmatch(r"[a-z0-9_]+", name):
        raise ValueError(f"Invalid catalog domain: {name!r}")
    result = message_id("flipper.locale:" + name)
    if not result:
        raise ValueError("Domain identifier zero is reserved")
    return result


def canonical_tag(tag):
    if not isinstance(tag, str) or len(tag) > MAX_TAG_BYTES or not TAG.fullmatch(tag):
        raise ValueError(f"Invalid language tag: {tag!r}")
    parts = tag.split("-")
    result = [parts[0].lower()]
    extension = False
    for i, part in enumerate(parts[1:], 1):
        if len(part) == 1:
            extension = True
        if not extension and i <= 2 and len(part) == 4 and part.isalpha():
            result.append(part.title())
        elif not extension and i <= 2 and len(part) == 2 and part.isalpha():
            result.append(part.upper())
        else:
            result.append(part.lower())
    return "-".join(result)


def _unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate JSON key: {key}")
        result[key] = value
    return result


def read_json(path):
    try:
        return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=_unique_object)
    except (ValueError, OSError) as error:
        raise ValueError(f"{path}: {error}") from error


def checked_text(value, maximum, context):
    if not isinstance(value, str) or "\0" in value:
        raise ValueError(f"{context}: expected a NUL-free string")
    if len(value.encode("utf-8")) > maximum:
        raise ValueError(f"{context}: exceeds {maximum} UTF-8 bytes")
    return value


@dataclass
class LanguageCatalog:
    tag: str
    name: str
    messages: dict


@dataclass
class Catalog:
    directory: Path
    scope: str
    languages: dict

    @property
    def default(self):
        return self.languages[DEFAULT_LANGUAGE].messages


def check_ids(keys, context):
    identifiers = {}
    for key in keys:
        if not KEY.fullmatch(key):
            raise ValueError(f"{context}: invalid resource key {key!r}")
        identifier = message_id(key)
        if not identifier or identifier in identifiers:
            raise ValueError(f"{context}: resource ID collision: {key}, {identifiers.get(identifier)}")
        identifiers[identifier] = key


def indexed_placeholder_mask(text):
    """Return a bitmask of order-independent {0}..{9} placeholders, skipping {{ / }}."""
    mask = 0
    index = 0
    length = len(text)
    while index < length:
        if index + 1 < length and text[index : index + 2] in ("{{", "}}"):
            index += 2
        elif (
            index + 2 < length
            and text[index] == "{"
            and "0" <= text[index + 1] <= "9"
            and text[index + 2] == "}"
        ):
            mask |= 1 << (ord(text[index + 1]) - ord("0"))
            index += 3
        else:
            index += 1
    return mask


def format_signature(text):
    """Sign printf tokens, literal percent markers, GUI escape commands and {0}..{9} slots."""
    checksum = 0
    position = 0
    while True:
        position = text.find("%", position)
        if position < 0:
            break
        match = FORMAT.match(text, position)
        token = match.group() if match else "%"
        checksum = zlib.crc32(token.encode("ascii") + b"\0", checksum)
        position += len(token)
    for match in STYLE.finditer(text):
        checksum = zlib.crc32(match.group().encode("ascii") + b"\0", checksum)
    slot_mask = indexed_placeholder_mask(text)
    if slot_mask:
        checksum = zlib.crc32(
            bytes([ord("{"), slot_mask & 0xFF, slot_mask >> 8]),
            checksum,
        )
    return checksum & 0xFFFFFFFF


def validate_translation(default, translations, context):
    for key, value in translations.items():
        if key not in default:
            raise ValueError(f"{context}: unknown resource {key}")
        if FORMAT.findall(default[key]) != FORMAT.findall(value):
            raise ValueError(f"{context}: {key}: printf conversions differ")
        if STYLE.findall(default[key]) != STYLE.findall(value):
            raise ValueError(f"{context}: {key}: GUI style markers differ")
        if indexed_placeholder_mask(default[key]) != indexed_placeholder_mask(value):
            raise ValueError(f"{context}: {key}: indexed placeholders differ")
        if format_signature(default[key]) != format_signature(value):
            raise ValueError(f"{context}: {key}: format signature differs")


def read_language_file(path):
    doc = read_json(path)
    if not isinstance(doc, dict):
        raise ValueError(f"{path}: expected a JSON object")
    tag = canonical_tag(doc.get("language"))
    name = checked_text(doc.get("name"), MAX_NAME_BYTES, f"{path}: name")
    if not name:
        raise ValueError(f"{path}: empty language name")
    raw_messages = doc.get("messages")
    if not isinstance(raw_messages, dict):
        raise ValueError(f"{path}: missing messages object")
    messages = {
        key: checked_text(value, MAX_TEXT_BYTES, f"{path}: {key}")
        for key, value in raw_messages.items()
    }
    check_ids(messages, path)
    return LanguageCatalog(tag, name, messages)


def catalog_definition(directory):
    directory = Path(directory)
    config = read_json(directory / "catalog.json")
    if not isinstance(config, dict):
        raise ValueError(f"{directory}: expected a catalog metadata object")
    scope = config.get("scope")
    if scope not in ("firmware", "app"):
        raise ValueError(f"{directory}: scope must be firmware or app")
    includes = config.get("includes", [])
    if not isinstance(includes, list):
        raise ValueError(f"{directory}: includes must be a list of relative catalog paths")
    children = []
    for name in includes:
        if not isinstance(name, str) or not name or Path(name).is_absolute():
            raise ValueError(f"{directory}: invalid relative catalog path {name!r}")
        children.append((directory / name).resolve())
    return scope, children


def catalog_sources(directory, ancestors=()):
    """Return the direct and included JSON inputs for incremental builds."""
    directory = Path(directory).resolve()
    if directory in ancestors:
        raise ValueError(f"{directory}: cyclic locale catalog include")
    _, children = catalog_definition(directory)
    paths = set(directory.glob("*.json"))
    for child in children:
        paths.update(catalog_sources(child, (*ancestors, directory)))
    return sorted(paths)


def read_catalog(directory, ancestors=()):
    directory = Path(directory).resolve()
    if directory in ancestors:
        raise ValueError(f"{directory}: cyclic locale catalog include")
    scope, children = catalog_definition(directory)
    languages = {}
    for path in sorted(directory.glob("*.json")):
        if path.name == "catalog.json":
            continue
        language = read_language_file(path)
        if language.tag != path.stem or language.tag in languages:
            raise ValueError(f"{path}: use the canonical language tag as the filename")
        languages[language.tag] = language
    if DEFAULT_LANGUAGE not in languages:
        raise ValueError(f"{directory}: {DEFAULT_LANGUAGE}.json is required")
    catalog = Catalog(directory, scope, languages)
    if children:
        included = [read_catalog(child, (*ancestors, directory)) for child in children]
        if any(component.scope != scope for component in included):
            raise ValueError(f"{directory}: included catalogs must use the same scope")
        catalog = Catalog(directory, scope, merge_catalogs([catalog, *included]).languages)
    if not catalog.default:
        raise ValueError(f"{directory}: the default catalog is empty")
    check_ids(catalog.default, directory)
    for language in catalog.languages.values():
        validate_translation(catalog.default, language.messages, f"{directory}/{language.tag}")
    return catalog


def discover_catalogs(root):
    return [read_catalog(path.parent) for path in sorted(Path(root).rglob("locales/catalog.json"))]


def merge_catalogs(catalogs):
    languages = {}
    for catalog in catalogs:
        for tag, language in catalog.languages.items():
            target = languages.setdefault(tag, LanguageCatalog(tag, language.name, {}))
            if target.name != language.name:
                raise ValueError(f"{catalog.directory}: conflicting name for {tag}")
            for key, value in language.messages.items():
                old = target.messages.setdefault(key, value)
                if old != value:
                    raise ValueError(f"{catalog.directory}: conflicting translation for {tag}/{key}")
    if DEFAULT_LANGUAGE not in languages:
        raise ValueError("No default locale catalog found")
    check_ids(languages[DEFAULT_LANGUAGE].messages, "merged catalogs")
    return Catalog(Path("."), "firmware", languages)


def c_literal(value):
    if value is None:
        return "NULL"
    parts = ['"']
    for character in value:
        if character in ('"', "\\"):
            parts.append("\\" + character)
        elif character == "\n":
            parts.append(r"\n")
        elif character == "\r":
            parts.append(r"\r")
        elif character == "\t":
            parts.append(r"\t")
        elif ord(character) < 32 or ord(character) == 127:
            parts.append(f"\\{ord(character):03o}")
        else:
            parts.append(character)
    return "".join(parts) + '"'
