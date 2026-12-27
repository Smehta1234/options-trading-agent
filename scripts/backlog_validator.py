#!/usr/bin/env python3
"""Backlog dependency validator (P01b).

Parses the part tables in docs/TASK_BACKLOG.md and validates the dependency
graph against the canonical approved manifest (APPROVED_GRAPH): unique part
IDs, dependency existence (incl. duplicate prerequisites), strict sequential
ordering, acyclicity, no mandatory-to-optional dependencies, and an exact
match of every part's governance tag, stage and prerequisite set. The
document's declared validation block is mandatory and cross-checked (part
counts, declared path lengths vs declared chains vs computed chains). The
approved graph carries a deterministic fingerprint (sha256 over ID, tag,
stage and prerequisite edges; progress status and prose excluded) so any
roadmap change is visible and requires an explicitly reviewed amendment.

Usage: python3 scripts/backlog_validator.py [path-to-backlog]
Exit codes: 0 = consistent, 1 = validation errors, 2 = usage/IO error.
"""

from __future__ import annotations

import hashlib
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
TAG_TOKENS = {"P1": "P1", "GATE": "GATE", "OPT-R": "OPT"}
MANDATORY_TAGS = frozenset({"P1", "GATE"})
TAG_TITLE_WINDOW = 60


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
    phase1_len: int
    phase1_path: tuple[str, ...]
    all_len: int
    all_path: tuple[str, ...]


def _part(pid: str, tag: str, stage: str, *deps: str) -> Part:
    return Part(pid=pid, tag=tag, stage=stage, deps=deps)


# Canonical approved roadmap (decision A-36, as amended through P01b). Any change
# here is a roadmap amendment: it must go through an explicitly reviewed PR that
# updates docs/TASK_BACKLOG.md (tables AND declared block) and this manifest
# together. The fingerprint below makes any divergence visible.
APPROVED_GRAPH: dict[str, Part] = {
    "P01": _part("P01", "P1", "S1"),
    "P01b": _part("P01b", "P1", "S1", "P01"),
    "P02": _part("P02", "P1", "S2", "P01b"),
    "P03": _part("P03", "P1", "S2", "P02"),
    "P04": _part("P04", "P1", "S2", "P02"),
    "P05": _part("P05", "P1", "S2", "P04"),
    "P06": _part("P06", "P1", "S2", "P02"),
    "P07": _part("P07", "P1", "S2", "P03", "P06"),
    "P08": _part("P08", "P1", "S2", "P05", "P07"),
    "P09": _part("P09", "P1", "S3", "P02", "P04", "P05"),
    "P10": _part("P10", "P1", "S3", "P09"),
    "P11": _part("P11", "P1", "S3", "P09"),
    "P12": _part("P12", "P1", "S3", "P03", "P09"),
    "P13": _part("P13", "P1", "S3", "P12"),
    "P14": _part("P14", "P1", "S3", "P07", "P09"),
    "P15": _part("P15", "P1", "S3", "P10", "P14"),
    "P16": _part("P16", "P1", "S3", "P15"),
    "P17": _part("P17", "P1", "S3", "P08", "P14"),
    "P18": _part("P18", "P1", "S3", "P06", "P09", "P11", "P14"),
    "P19": _part("P19", "P1", "S3", "P18"),
    "P19b": _part("P19b", "P1", "S3", "P05", "P18"),
    "P20": _part("P20", "P1", "S4", "P02"),
    "P21": _part("P21", "GATE", "S4", "P01"),
    "P22": _part("P22", "P1", "S4", "P20"),
    "P23": _part("P23", "P1", "S4", "P22"),
    "P24": _part("P24", "P1", "S4", "P23"),
    "P25": _part("P25", "P1", "S4", "P24"),
    "P26": _part("P26", "P1", "S4", "P24"),
    "P27": _part("P27", "P1", "S4", "P26"),
    "P28": _part("P28", "P1", "S4", "P27"),
    "P29": _part("P29", "P1", "S4", "P28"),
    "P30": _part("P30", "GATE", "S4", "P21", "P25", "P29"),
    "P31": _part("P31", "P1", "S5", "P12", "P13", "P26"),
    "P32": _part("P32", "P1", "S5", "P31"),
    "P33": _part("P33", "P1", "S5", "P31", "P05"),
    "P34": _part("P34", "P1", "S5", "P03", "P27"),
    "P35": _part("P35", "P1", "S5", "P29", "P31", "P32", "P34"),
    "P36": _part("P36", "P1", "S5", "P35"),
    "P37": _part("P37", "P1", "S5", "P36"),
    "P38": _part("P38", "P1", "S6", "P27", "P28"),
    "P39": _part("P39", "P1", "S6", "P38"),
    "P40": _part("P40", "P1", "S6", "P34", "P37", "P38", "P39"),
    "P41": _part("P41", "P1", "S7", "P22"),
    "P42": _part("P42", "P1", "S7", "P41"),
    "P43": _part("P43", "GATE", "S7", "P42"),
    "P44": _part("P44", "P1", "S7", "P43"),
    "P45": _part("P45", "P1", "S7", "P20", "P42"),
    "P46": _part("P46", "P1", "S7", "P44", "P45"),
    "P46b": _part("P46b", "P1", "S7", "P46"),
    "P47": _part("P47", "P1", "S8", "P03", "P07"),
    "P48": _part("P48", "P1", "S8", "P43", "P44", "P47", "P19b"),
    "P49": _part("P49", "P1", "S8", "P48", "P19b"),
    "P50": _part("P50", "P1", "S8", "P46", "P46b", "P48", "P49"),
    "P51": _part("P51", "P1", "S8", "P46", "P46b", "P48", "P49"),
    "P52": _part("P52", "P1", "S8", "P48", "P09", "P19b"),
    "P53": _part("P53", "OPT", "S8", "P48"),
    "P54": _part("P54", "P1", "S9", "P50", "P51", "P14", "P15"),
    "P55": _part("P55", "P1", "S9", "P46b", "P50", "P51"),
    "P56": _part("P56", "P1", "S9", "P14", "P45"),
    "P57": _part("P57", "OPT", "S9", "P35", "P54"),
    "P58": _part("P58", "OPT", "S9", "P39", "P40", "P54"),
    "P59": _part("P59", "P1", "S10", "P19b", "P55"),
    "P60": _part("P60", "P1", "S10", "P59"),
    "P61": _part("P61", "P1", "S10", "P60", "P35"),
    "P62": _part("P62", "P1", "S10", "P61"),
    "P63": _part("P63", "P1", "S10", "P62"),
    "P64": _part("P64", "P1", "S10", "P59", "P55"),
    "P65": _part("P65", "P1", "S10", "P63"),
    "P66": _part("P66", "P1", "S10", "P64", "P65"),
    "P67": _part("P67", "P1", "S10", "P66"),
    "P68": _part("P68", "GATE", "S11", "P10", "P31", "P32", "P33", "P30"),
    "P69": _part("P69", "GATE", "S11", "P10", "P31", "P32", "P33", "P30"),
    "P70": _part("P70", "P1", "S11", "P16", "P17", "P52", "P54", "P56", "P68", "P69"),
    "P71": _part("P71", "P1", "S11", "P67", "P70"),
    "P72": _part("P72", "P1", "S11", "P70"),
    "P73": _part("P73", "P1", "S11", "P72"),
    "P74": _part("P74", "P1", "S11", "P72"),
    "P75": _part("P75", "P1", "S11", "P74"),
    "P76": _part("P76", "GATE", "S11", "P75"),
    "P77": _part("P77", "P1", "S11", "P76"),
    "P78": _part("P78", "P1", "S11", "P77"),
    "P79": _part("P79", "P1", "S11", "P78"),
    "P80": _part("P80", "LIVE", "S12", "P79"),
    "P81": _part("P81", "LIVE", "S12", "P80"),
    "P82": _part("P82", "LIVE", "S12", "P80"),
    "P83": _part("P83", "LIVE", "S12", "P81", "P82"),
    "P84": _part("P84", "LIVE", "S12", "P83"),
}


def order_key(pid: str) -> tuple[int, int]:
    """Strict ordering key: numeric part, then base before letter-suffixed IDs."""
    match = re.fullmatch(r"P(\d+)([a-z]?)", pid)
    if match is None:  # pragma: no cover - guarded by the ID pattern at parse time
        raise ValueError(f"invalid part id: {pid}")
    return int(match.group(1)), 1 if match.group(2) else 0


def graph_fingerprint(graph: dict[str, Part]) -> str:
    """Deterministic sha256 over ID | tag | stage | sorted prerequisite edges.

    Progress status and descriptive prose are deliberately excluded: ordinary
    tracker updates never move the fingerprint; any roadmap change does.
    """
    lines = []
    for pid in sorted(graph, key=order_key):
        part = graph[pid]
        edges = ",".join(sorted(part.deps, key=order_key))
        lines.append(f"{pid}|{part.tag}|{part.stage}|{edges}")
    return hashlib.sha256("\n".join(lines).encode("utf-8")).hexdigest()


def parse_declared_block(text: str) -> tuple[Declared | None, list[str]]:
    """Extract the mandatory declared validation block (missing/malformed = error)."""
    errors: list[str] = []
    marker = "## Dependency validation"
    index = text.find(marker)
    if index == -1:
        return None, [
            "declared validation block missing (mandatory): add the "
            "'## Dependency validation' section with a ```text block"
        ]
    section = text[index:]
    start = section.find("```")
    end = section.find("```", start + 3) if start != -1 else -1
    if start == -1 or end == -1:
        return None, [
            f"malformed declared validation block: fenced block not found under '{marker}'"
        ]
    flat = " ".join(section[start + 3 : end].split())
    total_match = re.search(r"total parts: (\d+)", flat)
    tags_match = re.search(r"tags: P1=(\d+), GATE=(\d+), OPT=(\d+), LIVE=(\d+)", flat)
    path_matches = DECLARED_PATH_RE.findall(flat)
    if total_match is None or tags_match is None or len(path_matches) != 2:
        return None, [
            "malformed declared validation block: expected 'total parts:', "
            "'tags: P1=…, GATE=…, OPT=…, LIVE=…' and both critical-path lines"
        ]
    paths: dict[str, tuple[int, tuple[str, ...]]] = {
        name: (int(length), tuple(PART_ID_RE.findall(chain)))
        for name, length, chain in path_matches
    }
    if "Phase-1" not in paths or "All-incl-live" not in paths:
        return None, [
            "malformed declared validation block: missing Phase-1 or All-incl-live critical path"
        ]
    declared = Declared(
        total=int(total_match.group(1)),
        tags={
            "P1": int(tags_match.group(1)),
            "GATE": int(tags_match.group(2)),
            "OPT": int(tags_match.group(3)),
            "LIVE": int(tags_match.group(4)),
        },
        phase1_len=paths["Phase-1"][0],
        phase1_path=paths["Phase-1"][1],
        all_len=paths["All-incl-live"][0],
        all_path=paths["All-incl-live"][1],
    )
    return declared, errors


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
        # Stage-specific table shape: S12 rows carry 4 columns (no estimate
        # column); every other stage carries exactly 5. A row with the wrong
        # shape for its stage is rejected outright — it cannot be interpreted
        # unambiguously.
        allowed = 4 if stage == "S12" else 5
        if len(cells) != allowed:
            errors.append(
                f"{pid}: malformed part row ({len(cells)} cells; expected {allowed} in {stage})"
            )
            continue
        part_text, deps_cell = cells[1], cells[2]
        # The governance tag token must sit in the title area; tag-like tokens
        # inside the prose (e.g. referencing P57 `[OPT-R]`) must not retag a row.
        tag_match = TAG_RE.search(part_text[:TAG_TITLE_WINDOW])
        if stage == "S12":
            tag = "LIVE"
        elif tag_match is not None:
            tag = TAG_TOKENS[tag_match.group(1)]
        else:
            tag = "P1"
        deps: list[str] = []
        if deps_cell not in ("", "—", "-"):
            for dep in (d.strip() for d in deps_cell.split(",")):
                if PART_ID_RE.fullmatch(dep) is None:
                    # Malformed IDs are reported AND excluded: they must never
                    # reach the graph (order_key would raise on them).
                    errors.append(
                        f"{pid}: malformed dependency id {dep!r} (must match P<number>[letter])"
                    )
                else:
                    deps.append(dep)
            duplicates = sorted({d for d in deps if deps.count(d) > 1}, key=order_key)
            for dep in duplicates:
                errors.append(f"{pid}: duplicate prerequisite {dep}")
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
    if not subset:
        return 0, ()
    order, remaining = topo_order({pid: parts[pid] for pid in subset})
    if remaining:  # pragma: no cover - validate_backlog skips cyclic graphs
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
    approved: dict[str, Part],
    declared: Declared | None,
    declared_errors: list[str],
) -> list[str]:
    """Full validation against the approved manifest. Returns error strings."""
    errors: list[str] = list(declared_errors)
    if not parts:
        errors.append("backlog contains no parts")
        return errors

    # Exact structural match against the approved manifest.
    for pid in sorted(approved, key=order_key):
        if pid not in parts:
            errors.append(f"approved part {pid} missing from the backlog")
    for pid in sorted(set(parts) - set(approved), key=order_key):
        errors.append(f"{pid} is not in the approved manifest (unauthorized part)")
    for pid in sorted(set(parts) & set(approved), key=order_key):
        found, want = parts[pid], approved[pid]
        if found.tag != want.tag:
            errors.append(f"{pid}: governance tag {found.tag} != approved {want.tag}")
        if found.stage != want.stage:
            errors.append(f"{pid}: stage {found.stage} != approved {want.stage}")
        found_deps, want_deps = set(found.deps), set(want.deps)
        if found_deps != want_deps:
            missing = sorted(want_deps - found_deps, key=order_key)
            extra = sorted(found_deps - want_deps, key=order_key)
            errors.append(
                f"{pid}: dependency set differs from the approved manifest "
                f"(missing: {', '.join(missing) or 'none'}; "
                f"unexpected: {', '.join(extra) or 'none'})"
            )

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
                if dep in parts and parts[dep].tag == "OPT":
                    errors.append(f"{part.pid} ({part.tag}) depends on optional part {dep}")

    computed_tags = {"P1": 0, "GATE": 0, "OPT": 0, "LIVE": 0}
    for part in parts.values():
        computed_tags[part.tag] += 1
    if declared is not None:
        if len(parts) != declared.total:
            errors.append(
                f"part count {len(parts)} != declared {declared.total} "
                "(the document's validation block is stale)"
            )
        for tag in ("P1", "GATE", "OPT", "LIVE"):
            if computed_tags[tag] != declared.tags[tag]:
                errors.append(f"{tag} count {computed_tags[tag]} != declared {declared.tags[tag]}")

    if cyclic or declared is None:
        return errors  # critical paths undefined (cycle) or nothing declared

    phase1 = {pid for pid, part in parts.items() if part.tag != "LIVE"}
    phase1_len, phase1_chain = longest_path(parts, phase1)
    all_len, all_chain = longest_path(parts, set(parts))
    for label, computed_len, computed_chain, declared_len, declared_chain in (
        ("Phase-1", phase1_len, phase1_chain, declared.phase1_len, declared.phase1_path),
        ("All-incl-live", all_len, all_chain, declared.all_len, declared.all_path),
    ):
        if declared_len != len(declared_chain):
            errors.append(
                f"declared {label} critical path length ({declared_len}) does not "
                f"match its own declared chain ({len(declared_chain)} parts)"
            )
        if declared_chain != computed_chain:
            errors.append(
                f"declared {label} critical path does not match the computed graph "
                f"(computed {computed_len} parts: {' -> '.join(computed_chain)})"
            )
    return errors


def main(argv: list[str]) -> int:
    path = Path(argv[1]) if len(argv) > 1 else DEFAULT_BACKLOG
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as exc:
        print(f"cannot read {path}: {exc}", file=sys.stderr)
        return 2
    parts, errors = parse_backlog(text)
    declared, declared_errors = parse_declared_block(text)
    errors += validate_backlog(parts, APPROVED_GRAPH, declared, declared_errors)
    if errors:
        print(f"backlog: {path}")
        print(f"VALIDATION FAILED with {len(errors)} error(s):")
        for error in errors:
            print(f"  ERROR: {error}")
        return 1
    computed_tags = {"P1": 0, "GATE": 0, "OPT": 0, "LIVE": 0}
    for part in parts.values():
        computed_tags[part.tag] += 1
    phase1 = {pid for pid, part in parts.items() if part.tag != "LIVE"}
    phase1_len, phase1_chain = longest_path(parts, phase1)
    all_len, all_chain = longest_path(parts, set(parts))
    print(f"backlog: {path}")
    print(f"approved-graph fingerprint: {graph_fingerprint(APPROVED_GRAPH)}")
    print(
        f"parts: {len(parts)} | tags: P1={computed_tags['P1']}, "
        f"GATE={computed_tags['GATE']}, OPT={computed_tags['OPT']}, "
        f"LIVE={computed_tags['LIVE']}"
    )
    print(f"phase-1 critical path ({phase1_len} parts): {' -> '.join(phase1_chain)}")
    print(f"all-incl-live critical path ({all_len} parts): {' -> '.join(all_chain)}")
    print(
        "VALIDATION OK: unique ids, existing earlier-only acyclic deps, no "
        "duplicate or mandatory->optional prerequisites, exact match with the "
        "approved manifest, declared block consistent"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
