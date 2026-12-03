---
name: kicad-crash-debug
description: Diagnose and fix KiCad crashes (segfault, SIGABRT, uncaught C++ exceptions) on this Linux source build. Use when the user reports KiCad "非正常退出/崩溃/段错误", when syslog or journalctl shows a kicad segfault line, or when analyzing core dumps, addr2line offsets, or gdb backtraces for kicad/libkigal/*kiface binaries.
---

# KiCad Crash Debugging

Debug workflow for the KiCad source tree at this repo, built with `RelWithDebInfo`
(debug symbols present) into `build/` and installed to `/usr/local`.

## When NOT to use

- Build failures or CMake configure errors (not crashes) — fix deps directly.
- The crash is in the GitHub Actions CI runners — reproduce locally first.

## Inputs required

- Which binary crashed and how it was launched (`build/kicad/kicad`, installed
  `/usr/local/bin/kicad`, or a `pcbnew`/`eeschema` editor process — they are
  **separate processes**, gdb follows only the one you start).

## Workflow

### 1. Get the crash record

```bash
grep -E 'kicad|segfault' /var/log/syslog | tail            # kernel one-liner
journalctl -k --no-pager --since '2 hours ago' | grep -iE 'segfault|kicad'
```

The kernel line carries everything:

```
kicad[PID]: segfault at <addr> ip <pc> sp <stack> error <code> in <module>[<off>, <base>+<size>]
```

Decode `error` code: bit0=0 read / 1 write, bit1=user/supervisor, bit2=NX.
`at 0` or a small address = null deref; a polluted value like `0x579600000002`
= freed-and-reused memory (use-after-free), not a null deref.

### 2. Resolve the offset to source

Use the binary the crashing process **actually loaded** — verify by md5 against
`build/` first (stale `/usr/local` installs silently break symbol resolution):

```bash
md5sum /usr/local/lib/libkigal.so.10.99.0 build/common/gal/libkigal.so.10.99.0
addr2line -e <loaded-binary> -f -C -i 0x<offset>
gdb -batch -ex "disassemble /s 'Namespaced::Symbol'" <loaded-binary>   # exact faulting instruction
```

### 3. Classify before fixing

- **Null/empty container deref** (e.g. `Outline(0)` on an empty poly set):
  guard the call site AND find why the data was empty — often a field-name or
  format mismatch in an importer (compare the importer's `inner.value("key")`
  against the actual file, e.g. `"path"` vs `"points"` in EasyEDA `.elibz2`).
- **C++ exception** (`terminate called after throwing 'std::out_of_range'`):
  grep the message text for the single throw site, then work out why the index
  is invalid (duplicated/degenerate vertices, wrong count math).
- **Polluted-pointer write in libkigal/kiface**: use-after-free of a
  VIEW_ITEM/board item. Needs the caller stack (step 4) — the faulting frame
  is only the victim.

### 4. Capture the caller stack

Live reproduction (preferred, symbols are fresh in `build/`):

```bash
gdb -q -batch \
  -ex 'set follow-fork-mode parent' \
  -ex 'set detach-on-fork on' \
  -ex run -ex 'bt 30' \
  --args ./build/kicad/kicad
```

- KiCad forks helper processes (bwrap, network probes). With the default
  follow-fork mode gdb walks into the child and loses the main process —
  always pin `follow-fork-mode parent`. `detach-on-fork off` floods the
  session and the main inferior gets detached mid-run; do not use it here.
- For editor-process crashes, run the editor binary directly:
  `gdb --args ./build/eeschema/eeschema <project>.kicad_sch`.
- A C++ exception prints `terminate called after throwing ...` and dies with
  SIGABRT; after `run` stops, `bt` still shows the throw site.

Passive capture (crash is not reproducible on demand): install
`systemd-coredump`, then `coredumpctl gdb kicad`. Check `coredumpctl list` —
`Storage: none` means nothing was kept (fix `/etc/systemd/coredump.conf`).

### 5. Fix, rebuild, verify

```bash
cd build && ninja <affected-kiface-target>     # e.g. eeschema_kiface / pcbnew_kiface
```

Re-run the exact reproduction from step 4 and confirm the faulting frame is
gone before claiming the fix. Install only on request:
`cd build && sudo ninja install` (needs an interactive password).

## Recurring KiCad-specific failure patterns

- **Importer field-name mismatch**: EasyEDA Pro symbol graphics use `"path"`
  while some code paths read `"points"`; `.elibz2` device libraries are zip
  (`.elibu` JSON-lines + `device2.json`) and can be inspected with plain
  `unzip` + `python3` when a crash happens during import.
- **Degenerate outlines** (duplicated vertices, closing vertex == first):
  these make `SHAPE_POLY_SET` global vertex indexing throw; drop duplicates
  when building outlines from imported data.
- **Long sessions + multi-GB memory peaks** amplify stale-pointer crashes;
  note session age when triaging.

## Examples

- `segfault at 10 ... in _pcbnew.kiface[224ed2a,...]` + `addr2line` →
  `LIB_TREE_NODE_ITEM::Update` → fixed by switching the importer cache to
  `shared_ptr` ownership (use-after-free, allocator-cleared vptr read).
- `segfault at 57960000000e ... error 6 ... in libkigal.so.10.99.0` +
  disassembly showing `or DWORD PTR [rax+0xc], edx` right after reading
  `viewPrivData()` → polluted `VIEW_ITEM_DATA*` from a stale `VIEW_ITEM`.
- `terminate called after throwing 'std::out_of_range': aGlobalIndex-th
  vertex does not exist` → `SHAPE_POLY_SET::Vertex` on a degenerate outline
  imported by the EasyEDA symbol parser (duplicated points + closing
  duplicate; also a `"path"` vs `"points"` field mismatch).
