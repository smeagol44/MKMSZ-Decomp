"""Run one N64 research probe from the repository root, passing its arguments unchanged."""
import runpy
import sys

from traces import catalog


def main():
    probes = catalog()
    if len(sys.argv) < 2 or sys.argv[1] in ("-h", "--help"):
        print("Usage: python3 tools/run_trace.py NAME [arguments ...]")
        for name, module in probes.items():
            print(f"{module.split('.')[1]:12} {name}")
        return
    name = sys.argv.pop(1)
    if name not in probes:
        raise SystemExit(f"Unknown trace {name!r}. Use --help to list probes.")
    runpy.run_module(probes[name], run_name="__main__", alter_sys=True)


if __name__ == "__main__":
    main()
