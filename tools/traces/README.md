# Behavioral probes

Run a probe from the repository root with the research dependencies.
`python3 tools/run_trace.py --help` lists short names by area. Pass the
same arguments as the corresponding report. For example, the static
cross-platform projection comparison uses both private inputs.

```sh
python3 tools/run_trace.py projection "$ROM" "$PS1_ZIP"
```

Code lives beside related probes in actors, audio, combat, inventory,
platform, render or stages. Use an existing domain and a unique
`trace_NAME.py` filename. Import helpers by package, for example
`from traces.stages.trace_prison_intro import payload`. Keep imports free
of side effects and private inputs. Put execution behind the main guard.
Keep any adjacent harness files together. Cite the actual module path in
evidence ledgers and the short command in reproduction instructions.
Keep comparators, forced inputs, service substitutions and real runtime
observations distinct. Console emulator work still requires owner approval.
