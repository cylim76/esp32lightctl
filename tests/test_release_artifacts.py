from pathlib import Path
import hashlib


ROOT = Path(__file__).resolve().parents[1]


def verify_manifest(path: Path) -> int:
    checked = 0
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        expected, relative = line.split(maxsplit=1)
        artifact = path.parent / relative.strip().lstrip("*")
        assert artifact.is_file(), f"missing release artifact: {artifact.relative_to(ROOT)}"
        actual = hashlib.sha256(artifact.read_bytes()).hexdigest()
        assert actual == expected, (
            f"SHA-256 mismatch for {artifact.relative_to(ROOT)}: {actual} != {expected}")
        checked += 1
    return checked


assert not any((ROOT / "firmware" / f"stage{stage}").exists() for stage in range(1, 5))
for directory in ("stage5", "full", "router"):
    assert (ROOT / "firmware" / directory).is_dir()

count = verify_manifest(ROOT / "firmware/SHA256SUMS.txt")
count += verify_manifest(ROOT / "firmware/stage5/SHA256SUMS.txt")
count += verify_manifest(ROOT / "firmware/full/SHA256SUMS.txt")
count += verify_manifest(ROOT / "firmware/router/SHA256SUMS.txt")
count += verify_manifest(ROOT / "hardware_backups/ir/SHA256SUMS.txt")

print(f"RELEASE_ARTIFACTS PASS: {count} SHA-256 entries")
