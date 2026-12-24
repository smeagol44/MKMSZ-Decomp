# Delta X compatibility layer and host checks

Synthetic and isolated host code for [Operation Delta X](../../docs/campaigns/delta/delta10.md).
Nothing in `src/`, `byward/`, `absolute-zero/`, `ps1/` or any N64 build includes these files.

| File | Purpose |
|---|---|
| [compat/compat.h](compat/compat.h), [compat/services.c](compat/services.c) | A deterministic, single-threaded host layer for the platform routines recovered C calls, with libultra's names and argument lists |
| [compat/runtime64.c](compat/runtime64.c) | The target's 64-bit division helpers, step by step, including `break 7` and the inexact case |
| [compat/services.tsv](compat/services.tsv) | Platform key, the layer's routine and its model, one row per key. `tools/host_abi.py` binds the labels recovered C uses through it |
| [target_image.h](target_image.h) | Target addresses and byte order over a guest image; `tools/target_records.py` generates the record accessors into the build tree |
| [check_compat.c](check_compat.c) | The layer against oracles, on every host ABI that runs |
| [run.h](run.h), [freestanding.c](freestanding.c) | Output and C runtime for hosted, freestanding i386, x32 and WebAssembly builds |
| [emit_shim.h](emit_shim.h) | Runs Delta VI's production probe unchanged on the same ABIs |

```sh
python3 tools/platform_foundations.py          # the layer and the production probe on every ABI
python3 tools/platform_foundations.py --all    # every Delta X measurement
```

Threads, the context switch and Controller Pak storage are not in the layer.
Replacing or adopting a service in the native runtime is the runtime owner's
decision; the binding table and the checks are written to make either easy.
