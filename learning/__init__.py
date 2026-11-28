"""Experience memory and controlled learning.

Builds the experience store from the append-only event journal, provides the
Gymnasium environment and offline training, and enforces approval-gated model
promotion. No online learning on real capital, ever.
"""

__all__ = ["__version__"]

__version__ = "0.1.0"
