"""Quantitative research: backtesting analytics, metrics and experiment governance.

Offline only. Reuses production execution and accounting components for final
numbers; never contains a second implementation of financial semantics.
"""

from importlib.metadata import version

__all__ = ["__version__"]

# Single version source: project.version in pyproject.toml.
__version__ = version("agota")
