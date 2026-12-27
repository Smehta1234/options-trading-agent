"""Positive and negative tests for the backlog dependency validator (P01b)."""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path
from typing import Any

import pytest

_REPO_ROOT = Path(__file__).resolve().parents[2]
_SCRIPT = _REPO_ROOT / "scripts" / "backlog_validator.py"
_REAL_BACKLOG = _REPO_ROOT / "docs" / "TASK_BACKLOG.md"


def _load_validator() -> Any:
    spec = importlib.util.spec_from_file_location("backlog_validator", _SCRIPT)
    if spec is None or spec.loader is None:  # pragma: no cover - defensive
        raise RuntimeError(f"cannot load {_SCRIPT}")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


_v = _load_validator()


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


def _declared(
    total: int, tags: dict[str, int], phase1: tuple[str, ...], all_p: tuple[str, ...] | None = None
) -> str:
    all_chain = all_p if all_p is not None else phase1
    return (
        f"total parts: {total}\n"
        f"tags: P1={tags['P1']}, GATE={tags['GATE']}, OPT={tags['OPT']}, "
        f"LIVE={tags['LIVE']}\n"
        f"Phase-1 critical path ({len(phase1)} parts): {' -> '.join(phase1)}\n"
        f"All-incl-live critical path ({len(all_chain)} parts): {' -> '.join(all_chain)}\n"
    )


def _run(md_text: str, approved: dict[str, Any] | None = None) -> list[str]:
    parts, parse_errors = _v.parse_backlog(md_text)
    declared, declared_errors = _v.parse_declared_block(md_text)
    graph = approved if approved is not None else parts
    errors: list[str] = [
        *parse_errors,
        *_v.validate_backlog(parts, graph, declared, declared_errors),
    ]
    return errors


# ---------- positive: the real backlog ----------


def test_real_backlog_matches_approved_manifest() -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8")
    parts, parse_errors = _v.parse_backlog(text)
    assert parse_errors == []
    declared, declared_errors = _v.parse_declared_block(text)
    assert declared is not None and declared_errors == []
    errors = _v.validate_backlog(parts, _v.APPROVED_GRAPH, declared, declared_errors)
    assert errors == []
    # Meaningful approved-ID verification: exactly the manifest's 87 IDs.
    assert set(parts) == set(_v.APPROVED_GRAPH)
    assert len(_v.APPROVED_GRAPH) == 87


def test_fingerprint_binds_parsed_graph_to_approved_graph() -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8")
    parts, _ = _v.parse_backlog(text)
    assert _v.graph_fingerprint(parts) == _v.graph_fingerprint(_v.APPROVED_GRAPH)
    assert len(_v.graph_fingerprint(_v.APPROVED_GRAPH)) == 64  # sha256 hex


def test_real_backlog_tag_breakdown() -> None:
    parts, _ = _v.parse_backlog(_REAL_BACKLOG.read_text(encoding="utf-8"))
    tags = {"P1": 0, "GATE": 0, "OPT": 0, "LIVE": 0}
    for part in parts.values():
        tags[part.tag] += 1
    assert tags == {"P1": 73, "GATE": 6, "OPT": 3, "LIVE": 5}


def test_cli_ok_on_real_backlog(capsys: pytest.CaptureFixture[str]) -> None:
    exit_code = _v.main(["backlog_validator", str(_REAL_BACKLOG)])
    out = capsys.readouterr().out
    assert exit_code == 0
    assert "VALIDATION OK" in out
    assert "approved-graph fingerprint: " in out
    assert "parts: 87" in out


# ---------- negative: individual checks ----------


def test_duplicate_part_id_detected() -> None:
    rows = (
        "| P01 | First `[P1]` | — | 100 | PLANNED |\n| P01 | Second `[P1]` | — | 100 | PLANNED |\n"
    )
    assert any("duplicate part id: P01" in e for e in _run(_md(rows)))


def test_missing_dependency_detected() -> None:
    rows = "| P01 | A `[P1]` | P99 | 100 | PLANNED |\n"
    assert any("dependency P99 does not exist" in e for e in _run(_md(rows)))


def test_duplicate_prerequisite_detected() -> None:
    rows = "| P01 | A `[P1]` | — | 100 | PLANNED |\n| P02 | B `[P1]` | P01, P01 | 100 | PLANNED |\n"
    errors = _run(_md(rows))
    assert any("duplicate prerequisite P01" in e for e in errors)
    assert not any(
        "differs from the approved manifest" in e and "P02" in e
        for e in errors
        if "duplicate" not in e
    )


def test_malformed_part_row_detected() -> None:
    # A 6-cell row has no valid shape at all.
    rows6 = "| P01 | A `[P1]` | — | 100 | PLANNED | extra |\n"
    assert any("malformed part row (6 cells; expected 5 in S1)" in e for e in _run(_md(rows6)))
    # A 4-cell row outside S12 has the wrong shape for its stage and is
    # rejected outright (it must not be reinterpreted as an S12 row).
    rows4 = "| P01 | A `[P1]` | 100 | PLANNED |\n"
    errors = _run(_md(rows4))
    assert any("malformed part row (4 cells; expected 5 in S1)" in e for e in errors)


def test_s12_four_column_rows_remain_valid() -> None:
    rows = "| P80 | Live authorization `[GATE]` | P79 | PLANNED |\n"
    parts, errors = _v.parse_backlog(_md(rows, stage="S12"))
    assert errors == []
    assert parts["P80"].tag == "LIVE" and parts["P80"].deps == ("P79",)


def test_malformed_dependency_token_detected() -> None:
    rows = "| P01 | A `[P1]` | P02?, P01 | 100 | PLANNED |\n"
    assert any("malformed dependency id" in e for e in _run(_md(rows)))


def test_ordering_violation_detected() -> None:
    rows = "| P01 | A `[P1]` | P02 | 100 | PLANNED |\n| P02 | B `[P1]` | — | 100 | PLANNED |\n"
    assert any("not strictly earlier" in e for e in _run(_md(rows)))


def test_cycle_detected_by_validator() -> None:
    parts, _ = _v.parse_backlog(
        _md(
            "| P01 | A `[P1]` | P01b | 100 | PLANNED |\n| P01b | B `[P1]` | P01 | 100 | PLANNED |\n"
        )
    )
    declared, declared_errors = _v.parse_declared_block("")
    errors = _v.validate_backlog(parts, parts, declared, declared_errors)
    assert any("circular dependency" in e for e in errors)


def test_mandatory_depends_on_optional_detected() -> None:
    rows = "| P01 | A `[P1]` | P02 | 100 | PLANNED |\n| P02 | B `[OPT-R]` | — | 100 | PLANNED |\n"
    assert any("depends on optional part P02" in e for e in _run(_md(rows)))


# ---------- negative: R1/R2/R3 regressions on the real backlog ----------


def test_r1_missing_declared_block_rejected() -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8")
    start = text.find("## Dependency validation")
    end = text.find("## Phase 1 exit criteria")
    stripped = text[:start] + text[end:]
    parts, parse_errors = _v.parse_backlog(stripped)
    declared, declared_errors = _v.parse_declared_block(stripped)
    assert declared is None
    errors = _v.validate_backlog(parts, _v.APPROVED_GRAPH, declared, declared_errors)
    assert any("declared validation block missing (mandatory)" in e for e in errors)


def test_r1_cli_missing_block_exits_1(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8")
    start = text.find("## Dependency validation")
    end = text.find("## Phase 1 exit criteria")
    broken = tmp_path / "no-block.md"
    broken.write_text(text[:start] + text[end:], encoding="utf-8")
    exit_code = _v.main(["backlog_validator", str(broken)])
    out = capsys.readouterr().out
    assert exit_code == 1
    assert "declared validation block missing (mandatory)" in out


def test_r2_declared_length_mismatch_detected() -> None:
    text = (
        _REAL_BACKLOG.read_text(encoding="utf-8")
        .replace("Phase-1 critical path (22 parts):", "Phase-1 critical path (999 parts):")
        .replace(
            "All-incl-live critical path (25 parts):", "All-incl-live critical path (999 parts):"
        )
    )
    parts, _ = _v.parse_backlog(text)
    declared, declared_errors = _v.parse_declared_block(text)
    errors = _v.validate_backlog(parts, _v.APPROVED_GRAPH, declared, declared_errors)
    assert any(
        "declared Phase-1 critical path length (999) does not match its own "
        "declared chain (22 parts)" in e
        for e in errors
    )
    assert any(
        "declared All-incl-live critical path length (999) does not match its "
        "own declared chain (25 parts)" in e
        for e in errors
    )


def test_r3_removing_p17_from_p70_rejected() -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8").replace(
        "| P70 | Multi-market session orchestration: sequential IST sessions, startup "
        "gates, overnight carry, shutdown; thesis monitoring in the loop; **kill-state "
        "integration (P17) and cost modelling (P32) prerequisites** (review correction "
        "3). Reuse: M7.T1.S2 revised | P16, P17, P52, P54, P56, P68, P69 |",
        "| P70 | Multi-market session orchestration | P16, P52, P54, P56, P68, P69 |",
    )
    assert text != _REAL_BACKLOG.read_text(encoding="utf-8"), "mutation did not apply"
    parts, _ = _v.parse_backlog(text)
    declared, declared_errors = _v.parse_declared_block(text)
    errors = _v.validate_backlog(parts, _v.APPROVED_GRAPH, declared, declared_errors)
    assert any(
        "P70: dependency set differs from the approved manifest" in e and "missing: P17" in e
        for e in errors
    )
    # The fingerprint must move: silent dependency changes are impossible.
    assert _v.graph_fingerprint(parts) != _v.graph_fingerprint(_v.APPROVED_GRAPH)


def test_r3_tag_change_rejected() -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8").replace(
        "| P53 | Bull/bear debate `[OPT-R]`:", "| P53 | Bull/bear debate `[P1]`:"
    )
    parts, _ = _v.parse_backlog(text)
    declared, declared_errors = _v.parse_declared_block(text)
    errors = _v.validate_backlog(parts, _v.APPROVED_GRAPH, declared, declared_errors)
    assert any("P53: governance tag P1 != approved OPT" in e for e in errors)


# ---------- negative: R4 CLI failure paths ----------


def test_r4_cli_cycle_fails_cleanly(tmp_path: Path, capsys: pytest.CaptureFixture[str]) -> None:
    cyclic = tmp_path / "cyclic.md"
    cyclic.write_text(
        _md(
            "| P01 | A `[P1]` | P01b | 100 | PLANNED |\n"
            "| P01b | B `[P1]` | P01 | 100 | PLANNED |\n",
            declared=_declared(2, {"P1": 2, "GATE": 0, "OPT": 0, "LIVE": 0}, ("P01", "P01b")),
        ),
        encoding="utf-8",
    )
    exit_code = _v.main(["backlog_validator", str(cyclic)])
    out = capsys.readouterr().out
    assert exit_code == 1
    assert "circular dependency" in out
    assert "Traceback" not in out


def test_r4_cli_empty_backlog_fails_cleanly(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    empty = tmp_path / "empty.md"
    empty.write_text("# Empty\n", encoding="utf-8")
    exit_code = _v.main(["backlog_validator", str(empty)])
    out = capsys.readouterr().out
    assert exit_code == 1
    assert "backlog contains no parts" in out
    assert "Traceback" not in out


def test_r4_cli_missing_file_exit_2(
    capsys: pytest.CaptureFixture[str],
) -> None:
    exit_code = _v.main(["backlog_validator", "/nonexistent/backlog.md"])
    capsys.readouterr()
    assert exit_code == 2


# ---------- positive details ----------


def test_s12_rows_tagged_live_and_untagged_default_p1() -> None:
    s12_rows = "| P80 | Live authorization `[GATE]` | P79 | PLANNED |\n"
    parts, errors = _v.parse_backlog(_md(s12_rows, stage="S12"))
    assert errors == []
    assert parts["P80"].tag == "LIVE"
    s1_rows = (
        "| P02 | Plain row without a tag | P01 | 100 | PLANNED |\n"
        "| P01 | Base `[P1]` | — | 100 | PLANNED |\n"
    )
    parts, errors = _v.parse_backlog(_md(s1_rows))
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
        "| P01 | Base `[P1]` | — | 100 | PLANNED |\n"
        "| P01b | Suffix `[P1]` | P01 | 100 | PLANNED |\n"
        "| P02 | Depends on suffix `[P1]` | P01b | 100 | PLANNED |\n"
        "| P46 | Base two `[P1]` | — | 100 | PLANNED |\n"
        "| P46b | Suffix two `[P1]` | P46 | 100 | PLANNED |\n"
    )
    parts, errors = _v.parse_backlog(_md(rows))
    assert errors == []
    approved = {pid: parts[pid] for pid in ("P01", "P01b", "P02", "P46", "P46b")}
    declared, declared_errors = _v.parse_declared_block(
        _md(
            "",
            declared=_declared(
                5, {"P1": 5, "GATE": 0, "OPT": 0, "LIVE": 0}, ("P01", "P01b", "P02")
            ),
        )
    )
    assert declared is not None and declared_errors == []
    assert _v.validate_backlog(parts, approved, declared, declared_errors) == []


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
    assert _v.longest_path(parts, set()) == (0, ())


# ---------- negative: final-review regressions (CLI, real backlog) ----------


def test_cli_malformed_dependency_id_fails_without_traceback(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8").replace(
        "| P16, P17, P52, P54, P56, P68, P69 | 700–1,000 | PLANNED |",
        "| P16, INVALID, P52, P54, P56, P68, P69 | 700–1,000 | PLANNED |",
    )
    assert text != _REAL_BACKLOG.read_text(encoding="utf-8"), "mutation did not apply"
    broken = tmp_path / "invalid-dep.md"
    broken.write_text(text, encoding="utf-8")
    exit_code = _v.main(["backlog_validator", str(broken)])
    out = capsys.readouterr().out
    assert exit_code == 1
    assert "malformed dependency id 'INVALID' (must match P<number>[letter])" in out
    assert "Traceback" not in out and "ValueError" not in out


def test_cli_missing_status_column_fails_without_traceback(
    tmp_path: Path, capsys: pytest.CaptureFixture[str]
) -> None:
    text = _REAL_BACKLOG.read_text(encoding="utf-8").replace(
        "| P16, P17, P52, P54, P56, P68, P69 | 700–1,000 | PLANNED |",
        "| P16, P17, P52, P54, P56, P68, P69 | 700–1,000 |",
    )
    assert text != _REAL_BACKLOG.read_text(encoding="utf-8"), "mutation did not apply"
    broken = tmp_path / "no-status.md"
    broken.write_text(text, encoding="utf-8")
    exit_code = _v.main(["backlog_validator", str(broken)])
    out = capsys.readouterr().out
    assert exit_code == 1
    assert "malformed part row (4 cells; expected 5 in S11)" in out
    assert "Traceback" not in out


def test_cli_real_backlog_still_ok_after_shape_hardening(
    capsys: pytest.CaptureFixture[str],
) -> None:
    exit_code = _v.main(["backlog_validator", str(_REAL_BACKLOG)])
    out = capsys.readouterr().out
    assert exit_code == 0
    assert "VALIDATION OK" in out
