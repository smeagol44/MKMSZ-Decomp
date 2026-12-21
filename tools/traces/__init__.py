"""Find a probe by its stable short name, independent of its research domain."""
from pathlib import Path


def catalog():
    modules = {}
    for path in sorted(Path(__file__).parent.glob("*/trace_*.py")):
        name = path.stem.removeprefix("trace_")
        if name in modules:
            raise ValueError(f"ambiguous trace name {name}")
        modules[name] = f"traces.{path.parent.name}.{path.stem}"
    return modules
