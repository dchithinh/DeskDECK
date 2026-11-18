#!/usr/bin/env python3
"""Check FeatureFlow folders: required files, unique IDs, leftover proposals."""

from __future__ import annotations

import re
import sys
from pathlib import Path

REQUIRED = ("spec.md", "design.md", "plan.md")
ID_LINE = re.compile(r"^## Feature ID\s*$", re.MULTILINE)


def repo_root() -> Path:
    here = Path(__file__).resolve()
    for p in [here] + list(here.parents):
        features = p / "docs" / "features"
        if features.is_dir():
            return p
        if (p / "skills" / "featureflow").is_dir() and p != here.parent.parent:
            return p
    return Path.cwd()


def feature_id(spec: Path) -> str | None:
    text = spec.read_text(encoding="utf-8")
    m = re.search(r"^## Feature ID\s*\n\s*(.+)\s*$", text, re.MULTILINE)
    if not m:
        return None
    value = m.group(1).strip()
    if value.lower() == "not yet specified":
        return None
    return value


def main() -> int:
    root = repo_root()
    features = root / "docs" / "features"
    if not features.is_dir():
        print(f"No docs/features directory at {root}")
        return 0

    errors: list[str] = []
    seen_ids: dict[str, Path] = {}

    for folder in sorted(p for p in features.iterdir() if p.is_dir()):
        for name in REQUIRED:
            path = folder / name
            if not path.is_file():
                errors.append(f"{folder.name}: missing {name}")
        proposal = folder / ".proposal.md"
        spec = folder / "spec.md"
        if spec.is_file():
            text = spec.read_text(encoding="utf-8")
            if re.search(r"^## Status\s*\n\s*approved\s*$", text, re.IGNORECASE | re.MULTILINE):
                if proposal.is_file():
                    errors.append(f"{folder.name}: approved spec still has .proposal.md")
            fid = feature_id(spec)
            if fid:
                if fid in seen_ids:
                    errors.append(f"duplicate Feature ID {fid}: {seen_ids[fid]} and {folder}")
                else:
                    seen_ids[fid] = folder

    if errors:
        print("FeatureFlow validation failed:")
        for e in errors:
            print(f"  - {e}")
        return 1

    count = len(list(features.iterdir())) if features.exists() else 0
    print(f"FeatureFlow validation ok ({count} feature folder(s) under {features})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
