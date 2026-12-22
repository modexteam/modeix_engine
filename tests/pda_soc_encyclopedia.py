"""Validate the imported SoC article and info XML independently of Windows."""
from pathlib import Path
from xml.etree import ElementTree as ET
import re

configs = Path(__file__).resolve().parents[1] / "gamedata" / "configs"
settings = (configs / "system.ltx").read_bytes().decode("cp1251")
section = settings.split("[encyclopedia]", 1)[1].split("[", 1)[0]
files = re.search(r"(?m)^files\s*=\s*(.+)$", section)[1].split(", ")
articles = {}
for name in files:
    root = ET.parse(configs / "gameplay" / f"{name.strip()}.xml").getroot()
    for entry in root.findall("article"):
        key = entry.attrib["id"]
        assert key not in articles, key
        assert entry.get("article_type", "encyclopedia") == "encyclopedia", key
        articles[key] = entry
assert len(articles) == 187

assert "initial_info" not in section and "info_files" not in section
assert not (configs / "gameplay" / "soc_encyclopedia_links.xml").exists()
assert all(not (entry.get("unlock_info") or entry.get("disable_info")) for entry in articles.values())
info_section = settings.split("[info_portions]", 1)[1].split("[", 1)[0]
for name in re.search(r"(?m)^files\s*=\s*(.+)$", info_section)[1].split(", "):
    # Imported IDs must never occur as visibility gates in active info files.
    data = (configs / "gameplay" / f"{name.strip()}.xml").read_bytes().decode("cp1251")
    gates = re.findall(r"<article(?:_disable)?>\s*([^<]+?)\s*</article(?:_disable)?>", data)
    assert not articles.keys() & set(gates), name

for lang in ("rus", "eng"):
    strings = ET.parse(configs / "text" / lang / "st_soc_encyclopedia.xml").getroot()
    localized = {node.attrib["id"]: node.findtext("text") for node in strings}
    assert len(localized) == len(strings) == 369
    assert all(key.startswith("soc_enc_") and value for key, value in localized.items())
    for article in articles.values():
        for key in (article.attrib["name"], article.attrib["group"], article.findtext("text")):
            assert not key.startswith("soc_enc_") or key in localized, key

print("187 ungated articles and 369 namespaced strings per language verified")
