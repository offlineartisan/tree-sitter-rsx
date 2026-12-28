# Flow Ledger: `tjdevries/tree-sitter-rsx`

## 1. Policy & License Gate

- **Effective license:** MIT (`Cargo.toml:9`; zero copyleft headers in `src/scanner.cc`, `src/tag.h`, or bindings). `rattle-opt` may be pushed publicly to `offlineartisan/tree-sitter-rsx`.
- **AI policy:** None stated in repository.
- **Issue-first rule:** None stated in repository.
- **Base branch & template:** `master` (`ef49a5732b26c1f4bfb1ff6316902041cf26db2d`), no PR template.
- **Required checks:** `cargo test` (debug & release), C++ scanner parity & sanitizer checks, cross-arch emulation (`zig c++ -target aarch64-linux-musl` + `qemu-aarch64-static`, `wasm32-wasi` compile check).
- **Open PRs:** PR #1 (`feat: support rust comments`) touches `grammar.js`, `src/parser.c`, `scan_comment`, and comment dispatch in `src/scanner.cc`. Our optimization avoids all lines touched by PR #1.

## 2. `jev_proof_match` / `dsp_core` Reuse Log

- Ran `python3 /home/offlineartisan/rattle/docs/dsp/tools/jev_proof_match.py match src/tag.h --source "tree-sitter-rsx, C++, -O3"` -> errored locally (`failed to locate body for pub fn load_f64x4`).
- Inspected `/home/offlineartisan/rattle/proofs/dsp_core/specs/SortSearch.antt` directly and imported `IsFirstMatch`, `SortedU32`, `first_match_idx` from `@rattle_dsp_proofs//dsp_core`.
- `dup_scan.py --min 2 --extra rattle_opt`: **0 duplicates of `dsp_core`**.

## 3. Proved Rattle Kernels (`rattle_opt/`)

- All crates `#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, **0 axioms**, **0 `unproved`**:
  - `//base:tree_sitter_rsx_base` (`tree_sitter_rsx_base_test`: PASSED)
  - `//opt:tree_sitter_rsx_opt` (`tree_sitter_rsx_opt_test`: PASSED)
  - `//:tree_sitter_rsx_bridge` + `//:libtree_sitter_rsx_rattle.so`: BUILT (`objdump -d` shows 0 `ud2` instructions inside any exported kernel function; only the 2 runtime `_overflow`/`_panic` stubs exist in the `.so`).
- **Properties proved (Regime A, exact integer/byte equality):**
  1. `can_contain_opt(parent, child) == can_contain_base(parent, child)` for all `127 × 127` `(parent, child)` pairs (128-bit bitmask `(0x7ff320021c000200, 0x0000001002890401)` proved exact against the 26-element `P_DISALLOWED` list via `p_mask_exact`).
  2. `ascii_tag_upper_opt(c) == ascii_tag_upper_base(c)` for all `128` ASCII code points.
  3. `pack_u64_be_opt(bs) == pack_u64_be_base(bs)` for all `1..=8`-byte slices.
  4. `lookup_u64_range_opt(keys, vals, lo, hi, key, def)` satisfies `LookupRangeSpec` (binary search over strictly sorted `keys[lo..hi]` returns the exact same result as linear scan `lookup_u64_range_base`).
- **Planted-bug checks (Rattle prover):**
  1. Corrupted `P_DISALLOWED_LO` (`...0200` -> `...0201`): **REFUSED**
  2. Off-by-one `ascii_tag_upper_opt` (`c - 97 < 26` -> `< 25`): **REFUSED**
  3. Corrupted `pack_u64_be_opt` shift (`<< 8` -> `<< 7` in len 2): **REFUSED**
  4. Corrupted `lookup_u64_range_opt` binary search step (`mid + 1` -> `mid + 2`): **REFUSED**

## 4. Optimization Triage

- **Bucket A (shipped in native C++11 on branch `perf/static-tag-table-scanner`, commit `ea4bea4`):**
  1. Replace `static const std::map<std::string, TagType>` in `src/tag.h` with static length-bucketed sorted packed-`uint64_t` lookup tables (`TAG_KEYS[123]`, `TAG_VALS[123]`, `TAG_LEN_OFFSETS[10]`) + direct length-10 checks for `BLOCKQUOTE`/`FIGCAPTION`, eliminating `<map>` and 125 static heap `std::string` allocations. Verified by `rattle_opt/scripts/gen_tag_tables.py --verify-cpp`.
  2. Replace `std::find` over 26-element `TAG_TYPES_NOT_ALLOWED_IN_PARAGRAPHS` in `Tag::can_contain` with O(1) 128-bit bitmask (`P_DISALLOWED_LO`, `P_DISALLOWED_HI`).
  3. Eliminate per-tag heap allocations in `scan_tag_name` / `scan_start_tag_name` / `scan_end_tag_name` / `scan_implicit_end_tag` via 32-byte stack buffer (`ScannedName`) with `std::string` fallback for custom tags > 32 bytes, zero-allocation `Tag::matches`, and inline ASCII `is_space_fast`/`ascii_tag_upper` fast paths (non-ASCII delegates to `iswspace`/`iswalnum`/`towupper`).
  4. Replace temporary `std::string` and per-byte libc `towupper` in `scan_raw_text` with `const char *` + explicit length and inline ASCII uppercase fast path (also fixing `-Wsign-compare`).
- **Bucket B (Rattle-only):** machine-checked totality and zero-axiom AnTT refinement proofs in `rattle_opt/`.

## 5. Multi-Target Verification & Planted-Bug Checks (Native Backport)

- **Machine & toolchains:** x86-64 Linux, AMD Ryzen 9 7900X3D 12-Core Processor, GCC 16.2.1 (`g++`), Clang 23.1.5 (`clang++`), Zig 0.17.1, `rustc 1.101.0`.
- **Direct FFI parity:** `16,129` `can_contain` pairs + `128` ASCII code points + `141` tag lookups (all 125 HTML tags + 16 boundary/custom misses) = **0 differences** across upstream C++, native C++ backport, `rattle-base` FFI, and `rattle-opt` FFI.
- **Scanner & full-parse parity:** `264` scanner steps + serialized buffers matched bit-for-bit; full `tree-sitter::Parser::parse` S-expressions matched byte-for-byte on all 3 benchmark RSX documents (`35 KB`, `17 KB`, `1.8 KB`).
- **Native test suite (`cargo test` and `cargo test --release`):** 5 unit tests + 1 doc-test PASSED, 0 Rust warnings.
- **Native planted-bug checks (`cargo test`):** all 6 mutations caught (RED):
  1. Cleared `DIV` bit (48) in `P_DISALLOWED_LO` -> RED
  2. Cleared `SECTION` bit (100-64=36) in `P_DISALLOWED_HI` -> RED
  3. Corrupted length-10 `"BLOCKQUOTE"` check -> RED
  4. Corrupted binary search `lo = mid + 1` -> `mid + 2` -> RED
  5. Corrupted `ScannedName` >32-byte stack-to-heap spill -> RED
  6. Disabled ASCII uppercasing in `scan_raw_text` -> RED
- **ASan + UBSan (`clang++ -O1 -g -std=c++11 -fsanitize=address,undefined -Wall -Wextra`):** PASSED, 0 errors, 0 warnings on modified code.
- **ARM64 emulation (`zig c++ -target aarch64-linux-musl -O3`, both default and `-ffp-contract=off`, run under `qemu-aarch64-static`):** PASSED (264 scanner steps + serialize bit-exact).
- **WASM32-WASI (`zig c++ -target wasm32-wasi -O3 -std=c++11`):** Compiled cleanly (`scanner.wasm.o`, 168 KB).
- **Apple Silicon macOS:** Not tested (linked Mac unreachable).

## 6. Pinned CPU-0 Benchmarks & Complete Cost

All benchmarks run on AMD Ryzen 9 7900X3D pinned to CPU 0 (`flock /tmp/rattlecage-bench-cpu0.lock taskset -c 0`), 25 interleaved rounds after warm-up, median timings.

### External scanner workload (264 mixed HTML + `<p>` implicit-end + custom + `<script>`/`<style>` raw-text scans)

| Compiler & Flags | Upstream (`ef49a573`) | Native Backport (`ea4bea4`) | Speedup |
|---|---:|---:|---:|
| GCC 16.2.1 `-O3 -std=c++11` | 71.23 ns/scan | 23.18 ns/scan | **3.07x** |
| Clang 23.1.5 `-O3 -std=c++11` | 88.02 ns/scan | 25.38 ns/scan | **3.47x** |

### End-to-end `tree-sitter::Parser::parse` (Rust release build, GCC 16.2.1 `-O3`)

| Workload | Document Size | Upstream (`ef49a573`) | Native Backport (`ea4bea4`) | Speedup |
|---|---:|---:|---:|---:|
| `mixed-rsx-35KB` (HTML + `<p>` + custom) | 35,117 B | 3.102 ms | 2.805 ms | **1.11x** |
| `custom-rsx-17KB` (component-heavy RSX) | 16,917 B | 0.916 ms | 0.771 ms | **1.19x** |
| `small-rsx-1.8KB` | 1,777 B | 0.159 ms | 0.144 ms | **1.11x** |

*(Note: generated `src/parser.c` + tree-sitter runtime account for ~80–85% of full-document parse time, so the 3.07x–3.47x external scanner speedup translates to 1.11x–1.19x end-to-end parse speedup with zero regressions across all tested workloads.)*

### Complete cost (minimal linked C++ binary, `g++ -O3 -std=c++11`)

| Metric | Upstream (`ef49a573`) | Native Backport (`ea4bea4`) | Delta |
|---|---:|---:|---:|
| Linked `text` | 28,262 B | 15,894 B | **-12,368 B (-43.8%)** |
| Linked `data` | 808 B | 760 B | -48 B |
| Linked `bss` | 80 B | 8 B | -72 B |
| Linked total (`dec`) | 29,150 B | 16,662 B | **-12,488 B (-42.8%)** |
| New undefined runtime helpers (`nm -u`) | — | 0 | 0 |
| `scan` stack frame (`-fstack-usage`) | 208 B | 208 B | 0 B |
| `scan_implicit_end_tag` stack frame | 192 B | 192 B | 0 B |
| Static startup heap allocations (`std::map`) | 125 nodes | 0 | **-125 allocs** |
