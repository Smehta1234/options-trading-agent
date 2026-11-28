"""Experience memory and controlled learning.

Builds the experience store from the append-only event journal, provides the
Gymnasium environment and offline training, and enforces approval-gated model
promotion. No online learning on real capital, ever.
"""

from importlib.metadata import version

__all__ = ["__version__"]

# Single version source: project.version in pyproject.toml.
__version__ = version("agota")
