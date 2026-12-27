"""Positive and negative tests for the backlog dependency validator (P01b)."""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path
from typing import Any

import pytest

_REPO_ROOT = Path(__file__).resolve().parents[2]
_SCRIPT = _REPO_ROOT / "scripts" / "backlog_validator.py"


def _load_validator() -> Any:
    spec = importlib.util.spec_from_file_location("backlog_validator", _SCRIPT)
    if spec is None or spec.loader is None:  # pragma: no cover - defensive
        raise RuntimeError(f"cannot load {_SCRIPT}")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


_v = _load_validator()


def _expected(
    total: int, tags: dict[str, int], phase1: tuple[str, ...], all_p: tuple[str, ...]
) -> Any:
    return _v.Expected(total=total, tags=tags, phase1_path=phase1, all_path=all_p)


def _md(rows: str, stage: str = "S1", declared: str | None = None) -> str:
    if stage == "S12":
        head = (
            f"## {stage} — Future controlled live trading `[LIVE]`\n\n"
            "| ID | Part | Deps | Status |\n|---|---|---|---|\n"
        )
    else:
        head = (
            f"## {stage} — Test stage\n\n"
            "| ID | Part | Deps | Est. lines | Status |\n|---|---|---|---|\n"
        )
    text = head + rows
    if declared is not None:
        text += "\n## Dependency validation\n\n```text\n" + declared + "\n```\n"
    return text


def _run(md_text: str, expected: Any) -> list[str]:
    parts, parse_errors = _v.parse_backlog(md_text)
    declared = _v._parse_declared_block(md_text)
    errors: list[str] = [*parse_errors, *_v.validate_backlog(parts, declared, expected)]
    return errors


def _small_expected(phase1: tuple[str, ...], all_p: tuple[str, ...] | None = None) -> Any:
    n = len(phase1)
    tags = {"P1": n, "GATE": 0, "OPT": 0, "LIVE": 0}
    return _expected(n, tags, phase1, all_p if all_p is not None else phase1)


def test_real_backlog_is_consistent() -> None:
    text = (_REPO_ROOT / "docs" / "TASK_BACKLOG.md").read_text(encoding="utf-8")
    parts, parse_errors = _v.parse_backlog(text)
    assert parse_errors == []
    declared = _v._parse_declared_block(text)
    assert declared is not None
    errors = _v.validate_backlog(parts, declared, _v.STANDARD_EXPECTED)
    assert errors == []
    assert len(parts) == 87
    tags = {"P1": 0, "GATE": 0, "OPT": 0, "LIVE": 0}
    for part in parts.values():
        tags[part.tag] += 1
    assert tags == {"P1": 73, "GATE": 6, "OPT": 3, "LIVE": 5}
    assert set(parts) == set(_v.STANDARD_EXPECTED.all_path) | {
        pid for pid in parts if pid not in _v.STANDARD_EXPECTED.all_path
    }


def test_duplicate_part_id_detected() -> None:
    rows = (
        "| P01 | First `[P1]` | — | 100 | PLANNED |\n| P01 | Second `[P1]` | — | 100 | PLANNED |\n"
    )
    errors = _run(_md(rows), _small_expected(("P01",)))
    assert any("duplicate part id: P01" in e for e in errors)


def test_missing_dependency_detected() -> None:
    rows = "| P01 | A `[P1]` | P99 | 100 | PLANNED |\n"
    errors = _run(_md(rows), _small_expected(("P01",)))
    assert any("dependency P99 does not exist" in e for e in errors)


def test_ordering_violation_detected() -> None:
    rows = "| P01 | A `[P1]` | P02 | 100 | PLANNED |\n| P02 | B `[P1]` | — | 100 | PLANNED |\n"
    errors = _run(_md(rows), _small_expected(("P01", "P02")))
    assert any("not strictly earlier" in e for e in errors)


def test_cycle_detected() -> None:
    rows = "| P01 | A `[P1]` | P01b | 100 | PLANNED |\n| P01b | B `[P1]` | P01 | 100 | PLANNED |\n"
    errors = _run(_md(rows), _small_expected(("P01", "P01b")))
    assert any("circular dependency" in e for e in errors)


def test_mandatory_depends_on_optional_detected() -> None:
    rows = "| P01 | A `[P1]` | P02 | 100 | PLANNED |\n| P02 | B `[OPT-R]` | — | 100 | PLANNED |\n"
    tags = {"P1": 1, "GATE": 0, "OPT": 1, "LIVE": 0}
    errors = _run(_md(rows), _expected(2, tags, ("P01",), ("P01",)))
    assert any("depends on optional part P02" in e for e in errors)


def test_count_mismatch_against_approved() -> None:
    rows = "| P01 | A `[P1]` | — | 100 | PLANNED |\n"
    errors = _run(_md(rows), _small_expected(("P01", "P02")))
    assert any("part count 1 != approved 2" in e for e in errors)


def test_stale_declared_block_detected() -> None:
    declared = (
        "total parts: 5\ntags: P1=5, GATE=0, OPT=0, LIVE=0\n"
        "Phase-1 critical path (1 parts): P01\n"
        "All-incl-live critical path (1 parts): P01\n"
    )
    rows = "| P01 | A `[P1]` | — | 100 | PLANNED |\n"
    errors = _run(_md(rows, declared=declared), _small_expected(("P01",)))
    assert any("declared 5" in e for e in errors)


def test_declared_path_mismatch_detected() -> None:
    declared = (
        "total parts: 2\ntags: P1=2, GATE=0, OPT=0, LIVE=0\n"
        "Phase-1 critical path (2 parts): P02 -> P01\n"
        "All-incl-live critical path (2 parts): P02 -> P01\n"
    )
    rows = "| P01 | A `[P1]` | — | 100 | PLANNED |\n| P02 | B `[P1]` | P01 | 100 | PLANNED |\n"
    errors = _run(_md(rows, declared=declared), _small_expected(("P01", "P02")))
    assert any("does not match the computed graph" in e for e in errors)


def test_s12_rows_tagged_live_and_untagged_default_p1() -> None:
    s12_rows = "| P80 | Live authorization `[GATE]` | P79 | PLANNED |\n"
    parts, errors = _v.parse_backlog(_md(s12_rows, stage="S12"))
    assert errors == []
    assert parts["P80"].tag == "LIVE"
    s1_rows = "| P02 | Plain row without a tag | P01 | 100 | PLANNED |\n"
    parts, errors = _v.parse_backlog(_md(s1_rows + "| P01 | Base `[P1]` | — | 100 | PLANNED |\n"))
    assert errors == []
    assert parts["P02"].tag == "P1"


def test_tag_token_in_prose_is_ignored() -> None:
    rows = (
        "| P67 | Integration mandatory — advanced research remains P57 `[OPT-R]` "
        "| P66 | 100 | PLANNED |\n"
        "| P66 | Base `[P1]` | — | 100 | PLANNED |\n"
    )
    parts, errors = _v.parse_backlog(_md(rows))
    assert errors == []
    assert parts["P67"].tag == "P1"


def test_suffix_ids_order_after_base() -> None:
    rows = (
        "| P01b | Suffix base pair `[P1]` | P01 | 100 | PLANNED |\n"
        "| P01 | Base `[P1]` | — | 100 | PLANNED |\n"
        "| P02 | Depends on suffix `[P1]` | P01b | 100 | PLANNED |\n"
        "| P46 | Base two `[P1]` | — | 100 | PLANNED |\n"
        "| P46b | Suffix two `[P1]` | P46 | 100 | PLANNED |\n"
    )
    parts, errors = _v.parse_backlog(_md(rows))
    assert errors == []
    declared = _v.Declared(
        total=5,
        tags={"P1": 5, "GATE": 0, "OPT": 0, "LIVE": 0},
        phase1_path=("P01", "P01b", "P02"),
        all_path=("P01", "P01b", "P02"),
    )
    expected = _expected(
        5, {"P1": 5, "GATE": 0, "OPT": 0, "LIVE": 0}, ("P01", "P01b", "P02"), ("P01", "P01b", "P02")
    )
    assert _v.validate_backlog(parts, declared, expected) == []


def test_longest_path_prefers_longest_chain() -> None:
    parts, errors = _v.parse_backlog(
        _md(
            "| P01 | A `[P1]` | — | 100 | PLANNED |\n"
            "| P02 | B `[P1]` | P01 | 100 | PLANNED |\n"
            "| P03 | C `[P1]` | P02 | 100 | PLANNED |\n"
            "| P04 | D `[P1]` | P01 | 100 | PLANNED |\n"
        )
    )
    assert errors == []
    length, chain = _v.longest_path(parts, set(parts))
    assert length == 3
    assert chain == ("P01", "P02", "P03")


def test_cli_reports_ok_on_real_backlog(
    capsys: pytest.CaptureFixture[str],
) -> None:
    exit_code = _v.main([_v.__name__, str(_REPO_ROOT / "docs" / "TASK_BACKLOG.md")])
    out = capsys.readouterr().out
    assert exit_code == 0
    assert "VALIDATION OK" in out
    assert "parts: 87" in out
