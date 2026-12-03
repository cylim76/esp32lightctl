from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]

REQUIRED_DOCS = (
    "docs/architecture/MODULE_MANAGEMENT.md",
    "docs/guides/SENSOR_WIRING.md",
    "docs/design/ENVIRONMENT_MONITORING.md",
    "docs/design/RAINMAKER_DESIGN.md",
    "docs/guides/RAINMAKER_SETUP.md",
    "docs/testing/RAINMAKER_TEST_PLAN.md",
    "README.md",
    "docs/guides/BUILD.md",
    "docs/testing/QUALITY_TEST_REPORT.md",
    "docs/testing/HARDWARE_TEST_RECORD.md",
    "docs/guides/BACKUP_RESTORE.md",
    "docs/architecture/FIRMWARE_VARIANTS.md",
    "docs/architecture/ROLLBACK.md",
    "docs/architecture/OMISSION_AUDIT.md",
)

for filename in REQUIRED_DOCS:
    assert (ROOT / filename).is_file(), f"missing delivery document: {filename}"

readme = (ROOT / "README.md").read_text(encoding="utf-8")
for filename in REQUIRED_DOCS:
    if filename != "README.md":
        assert f"({filename})" in readme, f"README does not link delivery document: {filename}"

STATUS_CONTRACTS = {
    "docs/architecture/MODULE_MANAGEMENT.md": (
        "IMPLEMENTED", "SOFTWARE TEST PASS", "BUILD PASS", "NOT TESTED"),
    "docs/design/ENVIRONMENT_MONITORING.md": (
        "SOFTWARE TEST PASS", "HARDWARE NOT TESTED"),
    "docs/design/RAINMAKER_DESIGN.md": (
        "IMPLEMENTED", "BUILD PASS", "SOFTWARE", "NOT TESTED"),
    "docs/testing/RAINMAKER_TEST_PLAN.md": (
        "SOFTWARE TEST PASS", "NOT TESTED"),
    "docs/architecture/OMISSION_AUDIT.md": (
        "IMPLEMENTED", "PARTIALLY IMPLEMENTED", "BUILD PASS",
        "SOFTWARE TEST PASS", "NOT TESTED"),
}
for filename, markers in STATUS_CONTRACTS.items():
    text = (ROOT / filename).read_text(encoding="utf-8")
    for marker in markers:
        assert marker in text, f"{filename} does not declare status marker: {marker}"

hardware = (ROOT / "docs/testing/HARDWARE_TEST_RECORD.md").read_text(encoding="utf-8")
rows = [line for line in hardware.splitlines() if line.startswith("| HW-")]
assert rows, "hardware test record has no HW rows"
allowed = {"PASS", "FAIL", "NOT TESTED"}
statuses = []
for row in rows:
    fields = [field.strip() for field in row.split("|")]
    assert len(fields) >= 8, f"malformed hardware row: {row}"
    status = fields[4]
    assert status in allowed, f"invalid hardware status {status!r}: {row}"
    if status in {"PASS", "FAIL"}:
        assert fields[5] not in {"", "—", "-"}, (
            f"hardware {status} requires a dated firmware/test reference: {row}")
        assert fields[6] not in {"", "—", "-"}, (
            f"hardware {status} requires evidence or reproduction notes: {row}")
    statuses.append(status)
assert "NOT TESTED" in statuses, (
    "unverified modules must remain explicitly NOT TESTED")

variants = (ROOT / "docs/architecture/FIRMWARE_VARIANTS.md").read_text(encoding="utf-8")
for variant in ("`CORE`", "`CORE_SENSOR`", "`CORE_CLOUD`", "`FULL`"):
    assert variant in variants, f"missing documented firmware variant: {variant}"

rollback = (ROOT / "docs/architecture/ROLLBACK.md").read_text(encoding="utf-8")
assert "core-stable-v1.0" in rollback
assert "硬件" in rollback and "Tag" in rollback

print(f"DELIVERY_DOCS PASS: {len(REQUIRED_DOCS)} documents, {len(rows)} hardware rows")
