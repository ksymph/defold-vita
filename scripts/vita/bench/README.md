# Vita LuaJIT benchmark

Small Defold project that runs the LuaJIT test-suite workloads on hardware and
prints the timings to `ux0:data/Defold/log.txt` as `VITA-BENCH ...` lines.

The workloads are adapted from LuaJIT's `bench/` scripts through
[LuaJITVita](https://github.com/DrakonPL/LuaJITVita)'s `LuaJitBench`, scaled
down for the Vita CPU. Each case runs once to warm the JIT and once timed.
`fib` and `mandelbrot` also run with `jit.off()` at the same size so the log
shows the interpreter-to-JIT ratio.

```sh
export DYNAMO_HOME=<dynamo_home>
export VITASDK=<vitasdk>
scripts/vita/bench/build.sh --engine <path-to-dmengine_release> \
    --output /tmp/vita_luajit_bench.vpk
```

Install the VPK and launch it through VitaShell. Boot, wait for the
`VITA-BENCH done` line, then copy `ux0:data/Defold/log.txt`. The screen stays
dark; the results are only in the log.

Expected lines:

```text
DEBUG:SCRIPT: VITA-BENCH lua=Lua 5.1 jit=on
DEBUG:SCRIPT: VITA-BENCH name=fib n=28 mode=jit ms=... checksum=...
DEBUG:SCRIPT: VITA-BENCH speedup name=fib n=24 x=...
...
DEBUG:SCRIPT: VITA-BENCH done
```

Record the results in `docs/vita/KNOWLEDGE.md`.
