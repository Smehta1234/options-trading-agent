#!/usr/bin/env python3
"""Backlog dependency validator (P01b).

Parses the part tables in docs/TASK_BACKLOG.md, validates the dependency graph
(unique IDs, dependency existence, strict sequential ordering, acyclicity, no
mandatory-to-optional dependencies) and cross-checks the declared validation
block (part counts and critical paths) against the computed graph.

Usage: python3 scripts/backlog_validator.py [path-to-backlog]
Exit codes: 0 = consistent, 1 = validation errors, 2 = usage/IO error.
"""

from __future__ import annotations

import re
import sys
from dataclasses import dataclass
from pathlib import Path

DEFAULT_BACKLOG = Path("docs/TASK_BACKLOG.md")

PART_ID_RE = re.compile(r"P\d+[a-z]?")
FULL_ID_RE = re.compile(r"^P(\d+)([a-z]?)$")
TAG_RE = re.compile(r"\[(P1|GATE|OPT-R)\]")
STAGE_RE = re.compile(r"^## (S\d+)\b")
DECLARED_PATH_RE = re.compile(
    r"(Phase-1|All-incl-live) critical path \((\d+) parts\): (.*?)(?=All-incl-live|$)"
)

MANDATORY_TAGS = frozenset({"P1", "GATE"})


@dataclass(frozen=True)
class Part:
    """One backlog part: ID, governance tag, dependency IDs, owning stage."""

    pid: str
    tag: str  # P1 | GATE | OPT | LIVE
    deps: tuple[str, ...]
    stage: str


@dataclass(frozen=True)
class Declared:
    """The declared validation block inside the backlog document."""

    total: int
    tags: dict[str, int]
    phase1_path: tuple[str, ...]
    all_path: tuple[str, ...]


@dataclass(frozen=True)
class Expected:
    """Approved backlog shape; update only through an authorized re-plan PR."""

    total: int
    tags: dict[str, int]
    phase1_path: tuple[str, ...]
    all_path: tuple[str, ...]


STANDARD_EXPECTED = Expected(
    total=87,
    tags={"P1": 73, "GATE": 6, "OPT": 3, "LIVE": 5},
    phase1_path=(
        "P01",
        "P01b",
        "P02",
        "P20",
        "P22",
        "P41",
        "P42",
        "P43",
        "P44",
        "P46",
        "P46b",
        "P50",
        "P55",
        "P59",
        "P60",
        "P61",
        "P62",
        "P63",
        "P65",
        "P66",
        "P67",
        "P71",
    ),
    all_path=(
        "P01",
        "P01b",
        "P02",
        "P20",
        "P22",
        "P41",
        "P42",
        "P43",
        "P44",
        "P46",
        "P46b",
        "P50",
        "P54",
        "P70",
        "P72",
        "P74",
        "P75",
        "P76",
        "P77",
        "P78",
        "P79",
        "P80",
        "P81",
        "P83",
        "P84",
    ),
)


def order_key(pid: str) -> tuple[int, int]:
    """Strict ordering key: numeric part, then base before letter-suffixed IDs."""
    match = re.fullmatch(r"P(\d+)([a-z]?)", pid)
    if match is None:  # pragma: no cover - guarded by the ID pattern at parse time
        raise ValueError(f"invalid part id: {pid}")
    return int(match.group(1)), 1 if match.group(2) else 0


def _parse_declared_block(text: str) -> Declared | None:
    """Extract the declared counts/critical paths from the validation section."""
    marker = "## Dependency validation"
    index = text.find(marker)
    if index == -1:
        return None
    section = text[index:]
    start = section.find("```")
    if start == -1:
        return None
    end = section.find("```", start + 3)
    if end == -1:
        return None
    flat = " ".join(section[start + 3 : end].split())

    total_match = re.search(r"total parts: (\d+)", flat)
    tags_match = re.search(r"tags: P1=(\d+), GATE=(\d+), OPT=(\d+), LIVE=(\d+)", flat)
    if total_match is None or tags_match is None:
        return None
    paths: dict[str, tuple[str, ...]] = {}
    for name, _length, chain in DECLARED_PATH_RE.findall(flat):
        paths[name] = tuple(PART_ID_RE.findall(chain))
    if "Phase-1" not in paths or "All-incl-live" not in paths:
        return None
    return Declared(
        total=int(total_match.group(1)),
        tags={
            "P1": int(tags_match.group(1)),
            "GATE": int(tags_match.group(2)),
            "OPT": int(tags_match.group(3)),
            "LIVE": int(tags_match.group(4)),
        },
        phase1_path=paths["Phase-1"],
        all_path=paths["All-incl-live"],
    )


def parse_backlog(text: str) -> tuple[dict[str, Part], list[str]]:
    """Parse part tables into {id: Part}. Returns (parts, parse_errors)."""
    parts: dict[str, Part] = {}
    errors: list[str] = []
    stage = ""
    for raw_line in text.splitlines():
        line = raw_line.rstrip()
        stage_match = STAGE_RE.match(line)
        if stage_match is not None:
            stage = stage_match.group(1)
            continue
        if not line.startswith("| P"):
            continue
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        pid = cells[0]
        if FULL_ID_RE.match(pid) is None:
            continue  # table header rows or non-part rows
        if pid in parts:
            errors.append(f"duplicate part id: {pid}")
            continue
        if len(cells) not in (4, 5):
            errors.append(f"{pid}: unexpected table row shape ({len(cells)} cells)")
            continue
        part_text, deps_cell = cells[1], cells[2]
        # The governance tag token must sit in the title area (first 60 chars);
        # tag-like tokens inside the prose (e.g. referencing P57 `[OPT-R]`)
        # must not retag the row.
        tag_match = TAG_RE.search(part_text[:60])
        if stage == "S12":
            tag = "LIVE"
        elif tag_match is not None:
            tag = {"P1": "P1", "GATE": "GATE", "OPT-R": "OPT"}[tag_match.group(1)]
        else:
            tag = "P1"
        deps: list[str] = []
        if deps_cell not in ("", "—", "-"):
            deps = [dep.strip() for dep in deps_cell.split(",")]
            for dep in deps:
                if PART_ID_RE.fullmatch(dep) is None:
                    errors.append(f"{pid}: malformed dependency id {dep!r}")
        parts[pid] = Part(pid=pid, tag=tag, deps=tuple(deps), stage=stage)
    return parts, errors


def topo_order(parts: dict[str, Part]) -> tuple[list[str], list[str]]:
    """Kahn topological order. Returns (order, remaining-if-cyclic)."""
    indegree: dict[str, int] = dict.fromkeys(parts, 0)
    successors: dict[str, list[str]] = {pid: [] for pid in parts}
    for part in parts.values():
        for dep in part.deps:
            if dep in parts:
                indegree[part.pid] += 1
                successors[dep].append(part.pid)
    ready = sorted((pid for pid, deg in indegree.items() if deg == 0), key=order_key)
    order: list[str] = []
    while ready:
        current = ready.pop(0)
        order.append(current)
        for succ in successors[current]:
            indegree[succ] -= 1
            if indegree[succ] == 0:
                ready.append(succ)
                ready.sort(key=order_key)
    remaining = sorted((pid for pid, deg in indegree.items() if deg > 0), key=order_key)
    return order, remaining


def longest_path(parts: dict[str, Part], subset: set[str]) -> tuple[int, tuple[str, ...]]:
    """Longest dependency chain within `subset` (deterministic tie-break:
    first maximal-depth predecessor in the part's own dependency order)."""
    order, remaining = topo_order({pid: parts[pid] for pid in subset})
    if remaining:
        raise ValueError("cannot compute longest path over a cyclic subset")
    depth: dict[str, int] = {}
    parent: dict[str, str | None] = {}
    for pid in order:
        part = parts[pid]
        best_depth, best_pred = 0, None
        for dep in part.deps:
            if dep in subset and depth[dep] > best_depth:
                best_depth, best_pred = depth[dep], dep
        depth[pid] = best_depth + 1
        parent[pid] = best_pred
    end = max(order, key=lambda pid: depth[pid])
    chain: list[str] = []
    cursor: str | None = end
    while cursor is not None:
        chain.append(cursor)
        cursor = parent[cursor]
    return depth[end], tuple(reversed(chain))


def validate_backlog(
    parts: dict[str, Part],
    declared: Declared | None,
    expected: Expected,
) -> list[str]:
    """Full validation. Returns the list of error strings (empty = consistent)."""
    errors: list[str] = []

    for part in parts.values():
        for dep in part.deps:
            if dep not in parts:
                errors.append(f"{part.pid}: dependency {dep} does not exist")
            elif order_key(dep) >= order_key(part.pid):
                errors.append(
                    f"{part.pid}: dependency {dep} is not strictly earlier "
                    "(sequential ordering violated)"
                )

    _order, remaining = topo_order(parts)
    cyclic = bool(remaining)
    if cyclic:
        errors.append(f"circular dependency involving: {', '.join(remaining)}")

    for part in parts.values():
        if part.tag in MANDATORY_TAGS:
            for dep in part.deps:
                dep_tag = parts[dep].tag if dep in parts else None
                if dep_tag == "OPT":
                    errors.append(f"{part.pid} ({part.tag}) depends on optional part {dep}")

    computed_tags = {"P1": 0, "GATE": 0, "OPT": 0, "LIVE": 0}
    for part in parts.values():
        computed_tags[part.tag] += 1
    computed_total = len(parts)
    if computed_total != expected.total:
        errors.append(
            f"part count {computed_total} != approved {expected.total} "
            "(update Expected only through an authorized re-plan PR)"
        )
    for tag in ("P1", "GATE", "OPT", "LIVE"):
        if computed_tags[tag] != expected.tags[tag]:
            errors.append(f"{tag} count {computed_tags[tag]} != approved {expected.tags[tag]}")
    if declared is not None:
        if computed_total != declared.total:
            errors.append(
                f"part count {computed_total} != declared {declared.total} "
                "(the document's validation block is stale)"
            )
        for tag in ("P1", "GATE", "OPT", "LIVE"):
            if computed_tags[tag] != declared.tags[tag]:
                errors.append(f"{tag} count {computed_tags[tag]} != declared {declared.tags[tag]}")

    phase1 = {pid for pid, part in parts.items() if part.tag != "LIVE"}
    if cyclic:
        # A cyclic graph has no critical path; the cycle error above is the
        # actionable finding. Skip path computation and declared-path checks.
        return errors
    phase1_len, phase1_chain = longest_path(parts, phase1)
    all_len, all_chain = longest_path(parts, set(parts))
    for label, computed_len, computed_chain, expected_len, expected_chain, declared_path in (
        (
            "Phase-1",
            phase1_len,
            phase1_chain,
            len(expected.phase1_path),
            expected.phase1_path,
            declared.phase1_path if declared else None,
        ),
        (
            "All-incl-live",
            all_len,
            all_chain,
            len(expected.all_path),
            expected.all_path,
            declared.all_path if declared else None,
        ),
    ):
        if computed_len != expected_len or computed_chain != expected_chain:
            errors.append(
                f"{label} critical path drifted from the approved graph: computed "
                f"{computed_len} parts {' -> '.join(computed_chain)}"
            )
        if declared_path is not None and declared_path != computed_chain:
            errors.append(
                f"{label} critical path in the document does not match the computed "
                f"graph (declared {' -> '.join(declared_path)})"
            )
    return errors


def main(argv: list[str]) -> int:
    path = Path(argv[1]) if len(argv) > 1 else DEFAULT_BACKLOG
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as exc:
        print(f"cannot read {path}: {exc}", file=sys.stderr)
        return 2
    parts, parse_errors = parse_backlog(text)
    declared = _parse_declared_block(text)
    errors = parse_errors + validate_backlog(parts, declared, STANDARD_EXPECTED)
    computed_tags = {"P1": 0, "GATE": 0, "OPT": 0, "LIVE": 0}
    for part in parts.values():
        computed_tags[part.tag] += 1
    phase1_len, phase1_chain = longest_path(
        parts, {pid for pid, part in parts.items() if part.tag != "LIVE"}
    )
    all_len, all_chain = longest_path(parts, set(parts))
    print(f"backlog: {path}")
    print(
        f"parts: {len(parts)} | tags: P1={computed_tags['P1']}, "
        f"GATE={computed_tags['GATE']}, OPT={computed_tags['OPT']}, "
        f"LIVE={computed_tags['LIVE']}"
    )
    print(f"phase-1 critical path ({phase1_len} parts): {' -> '.join(phase1_chain)}")
    print(f"all-incl-live critical path ({all_len} parts): {' -> '.join(all_chain)}")
    if errors:
        print(f"VALIDATION FAILED with {len(errors)} error(s):")
        for error in errors:
            print(f"  ERROR: {error}")
        return 1
    print(
        "VALIDATION OK: unique ids, existing earlier-only deps, acyclic, "
        "no mandatory->optional deps, counts and critical paths as approved"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
