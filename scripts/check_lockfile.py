#!/usr/bin/env python3
"""Structurally validate uv.lock against the approved public-source allowlist.

Every package source type must be `registry` (pointing at an approved URL),
or a local project source (editable/directory/virtual). Every sdist/wheel URL
must live on an approved host. Any other source type (git, url, path, ...) is
rejected. Rejected URLs are reported by HOST ONLY - full URLs (which may embed
credentials) are never printed.

Usage: check_lockfile.py [path/to/uv.lock]
"""

from __future__ import annotations

import sys
import tomllib
from urllib.parse import urlsplit

APPROVED_HOSTS = {"pypi.org", "files.pythonhosted.org"}
APPROVED_REGISTRY_URLS = {"https://pypi.org/simple"}
LOCAL_SOURCE_TYPES = {"editable", "directory", "virtual"}


def host(url: str) -> str:
    # .hostname strips credentials and port - full URLs (which may embed
    # credentials) are never printed.
    return urlsplit(url).hostname or "<no-host>"


def main() -> int:
    lock_path = sys.argv[1] if len(sys.argv) > 1 else "uv.lock"
    try:
        with open(lock_path, "rb") as f:
            data = tomllib.load(f)
    except (OSError, tomllib.TOMLDecodeError) as exc:
        print(f"FAIL: cannot read {lock_path}: {exc}")
        return 1

    problems: list[str] = []
    packages = data.get("package", [])
    for pkg in packages:
        name = pkg.get("name", "?")
        source = pkg.get("source") or {}
        if not source:
            problems.append(f"{name}: package has no source table (unexpected)")
            continue
        kind = next(iter(source))
        value = source[kind]
        if kind == "registry":
            if value not in APPROVED_REGISTRY_URLS:
                problems.append(f"{name}: unapproved registry (host: {host(value)})")
        elif kind in LOCAL_SOURCE_TYPES:
            pass  # the project's own package(s)
        else:
            problems.append(
                f"{name}: rejected source type '{kind}' (host: {host(str(value))})"
            )
        sdist = pkg.get("sdist") or {}
        if "url" in sdist and host(sdist["url"]) not in APPROVED_HOSTS:
            problems.append(f"{name}: sdist host rejected: {host(sdist['url'])}")
        for wheel in pkg.get("wheels", []):
            if "url" in wheel and host(wheel["url"]) not in APPROVED_HOSTS:
                problems.append(f"{name}: wheel host rejected: {host(wheel['url'])}")

    if problems:
        print(f"FAIL: {len(problems)} non-allowlisted source(s) in {lock_path}:")
        for p in problems:
            print(f" - {p}")
        return 1
    print(f"ok: {len(packages)} packages in {lock_path}, all sources allowlisted "
          f"({', '.join(sorted(APPROVED_HOSTS))})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
