"""Contract-boundary validation for agota contracts (P03, Python side).

Mirrors contracts/cpp/src/validation.cpp rule-for-rule: every rule identifier
is identical, so cross-language tests can assert parity. See
docs/DATA_CONTRACTS.md for the rule table and delivery-class matrix.
"""

from agota_contracts.validation import (
    ValidationIssue,
    ValidationResult,
    is_valid_identifier,
    validate,
    validate_envelope,
)

__all__ = [
    "ValidationIssue",
    "ValidationResult",
    "is_valid_identifier",
    "validate",
    "validate_envelope",
]
