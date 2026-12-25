"""Copies code/*.tsv and tools/fm/emu2413.wasm into explorer/index.html, which stays a single self-contained file.

Usage: python3 tools/build.py          updates the page
       python3 tools/build.py --check  fails if the page is out of date"""
import base64
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def rows(name):
    text = (ROOT / "code" / name).read_text(encoding="utf-8")
    return [l.split("\t") for l in text.splitlines() if l and l[0] != "#"]


data = {
    "routines": rows("routines.tsv"),
    "notes": rows("notes.tsv"),
    "memory": rows("memory.tsv"),
    "addresses_jp": rows("addresses_jp.tsv"),
    "routines_jp": rows("routines_jp.tsv"),
}
page = ROOT / "explorer" / "index.html"
old = html = page.read_text(encoding="utf-8")
bodies = {key: "\n".join("\t".join(r) for r in table) for key, table in data.items()}
bodies["emu2413"] = base64.b64encode((ROOT / "tools/fm/emu2413.wasm").read_bytes()).decode()
for key, body in bodies.items():
    assert "</script" not in body
    html = re.sub(r'(<script type="text/plain" id="d-%s">\n).*?(</script>)' % key,
                  lambda m: m[1] + body + "\n" + m[2], html, flags=re.S)
if "--check" in sys.argv:
    sys.exit("The page is out of date: python3 tools/build.py" if html != old else 0)
page.write_text(html, encoding="utf-8")
print(", ".join("%d %s" % (len(t), k) for k, t in data.items()))
