"""Financial news and LLM intelligence.

Advisory only: publishes structured signals and proposals through the engine
gateway. Never executes orders and never holds broker credentials.
"""

from importlib.metadata import version

__all__ = ["__version__"]

# Single version source: project.version in pyproject.toml.
__version__ = version("agota")
