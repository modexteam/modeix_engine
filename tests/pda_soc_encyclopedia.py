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

links = ET.parse(configs / "gameplay" / "soc_encyclopedia_links.xml").getroot()
initial = re.search(r"(?m)^initial_info\s*=\s*(\S+)", section)[1]
starter = links.find(f"info_portion[@id='{initial}']")
assert len(starter.findall("article")) == 81
edges = [edge for info in links for edge in info]
assert len(edges) == 187
assert all(edge.tag in ("article", "article_disable") and edge.text in articles for edge in edges)

for lang in ("rus", "eng"):
    strings = ET.parse(configs / "text" / lang / "st_soc_encyclopedia.xml").getroot()
    localized = {node.attrib["id"]: node.findtext("text") for node in strings}
    assert len(localized) == len(strings) == 369
    assert all(key.startswith("soc_enc_") and value for key, value in localized.items())
    for article in articles.values():
        for key in (article.attrib["name"], article.attrib["group"], article.findtext("text")):
            assert not key.startswith("soc_enc_") or key in localized, key

print("187 original articles, 187 info links, and 369 namespaced strings per language verified")
