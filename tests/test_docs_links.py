from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
LINK_PATTERN = re.compile(r"\[[^\]]*\]\(([^)]+)\)")
failures: list[str] = []

for document in [ROOT / "README.md", *sorted((ROOT / "docs").rglob("*.md"))]:
    text = document.read_text(encoding="utf-8")
    for target in LINK_PATTERN.findall(text):
        target = target.strip().strip("<>")
        if not target or target.startswith(("http://", "https://", "mailto:", "#")):
            continue
        path_text = target.split("#", 1)[0]
        if not path_text:
            continue
        resolved = (document.parent / path_text).resolve()
        if not resolved.exists():
            failures.append(f"{document.relative_to(ROOT)} -> {target}")

if failures:
    raise SystemExit("Broken documentation links:\n  " + "\n  ".join(failures))

print("DOC_LINKS PASS")
