# Target Sheet: `tjdevries/tree-sitter-rsx`

## 1. Repository & upstream policy

- **Upstream:** `https://github.com/tjdevries/tree-sitter-rsx` (default branch: `master`, head at audit: `ef49a5732b26c1f4bfb1ff6316902041cf26db2d`)
- **Fork:** `https://github.com/offlineartisan/tree-sitter-rsx`
- **License audit:**
  - Root `Cargo.toml`: `license = "MIT"`
  - Root `package.json`: no `license` field; no root `LICENSE` file
  - Per-file headers in `src/scanner.cc`, `src/tag.h`, `src/tree_sitter/parser.h`, `bindings/rust/build.rs`, `bindings/rust/lib.rs`: zero copyleft headers (no GPL/LGPL/AGPL/MPL). Derived from `tree-sitter-html` (MIT).
  - Effective license: **Permissive (MIT)** — standard `rattlecage` workflow applies; `rattle-opt` branch may be pushed publicly to fork.
- **Policy & tooling:**
  - No `CONTRIBUTING.md`, no `.github/` workflows or PR templates, no AI-policy restriction, no formatter config file.
  - Coding conventions in `src/scanner.cc` / `src/tag.h`: 2-space indentation, C++11-compatible standard library, `enum TagType`, `struct Tag`, `extern "C"` tree-sitter scanner entry points.
- **Work in flight (open PRs):**
  - **PR #1** (`feat: support rust comments`, by `seblyng`): modifies `grammar.js`, `src/grammar.json`, `src/node-types.json`, `src/parser.c`, `test/corpus/example.txt`, and in `src/scanner.cc` removes `scan_comment`, adds `scan_block_comment`, and modifies `TokenType::COMMENT` -> `BLOCK_COMMENT` and the `'<'`/`'/'` branches of `scan()`.
  - **Conflict avoidance:** Do NOT modify `grammar.js`, `src/parser.c`, `scan_comment`, `TokenType`, or the comment dispatch lines of `scan()`. Restrict optimization strictly to `src/tag.h` and the tag-scanning / raw-text helpers in `src/scanner.cc`.

## 2. Intended execution environments & build matrix

| Target / Preset | Hot-Path Backend | Compiler / Arch | Default FP Contraction | Stack Constraints | Verification Method |
|---|---|---|---|---|---|
| Rust crate (`cargo test` / `cargo build --release`) | `cc` crate compiles `src/parser.c` + `src/scanner.cc` | GCC 16.2.1 / Clang 23.1.5, x86-64 Linux | N/A (integer/byte scanner, no FP) | Standard host thread stack | **Native (run)** |
| Direct C++ scanner (`g++ -O3`, `clang++ -O3`) | `src/scanner.cc` + `src/tag.h` | GCC 16.2.1, Clang 23.1.5, x86-64 Linux | N/A (integer/byte) | Standard host thread stack | **Native (run)** |
| ASan + UBSan (`clang++ -O1 -fsanitize=address,undefined`) | `src/scanner.cc` + `src/tag.h` | Clang 23.1.5, x86-64 Linux | N/A (integer/byte) | Standard host thread stack | **Native (run)** |
| ARM64 Linux (`zig cc -target aarch64-linux-musl -O3`) | `src/scanner.cc` + `src/tag.h` | Zig/Clang 0.17.1, aarch64 | Checked both default and `-ffp-contract=off` (no FP) | Standard thread stack | **Emulated (`qemu-aarch64-static`, run)** |
| WebAssembly (`zig cc -target wasm32-wasi -O3`) | `src/scanner.cc` + `src/tag.h` | Zig/Clang 0.17.1, wasm32 | N/A (integer/byte) | Small WASM linear stack (keep frames < 4 KB) | **Compiled only** |
| Apple Silicon macOS | `src/scanner.cc` + `src/tag.h` | Apple Clang, arm64 | N/A | Standard thread stack | **Not tested** (linked Mac unreachable) |

## 3. Configuration options

| Option | Default | Effect on output | Effect on speed or memory | Upstream tests that build it |
|---|---|---|---|---|
| `cargo test` (debug) | Default dev profile | None | Unoptimized C++ scanner | `bindings/rust/lib.rs` |
| `cargo test --release` | `-O3` via `cc` crate | None | Optimized C++ scanner | `bindings/rust/lib.rs` |
| C++ standard (`-std=c++11` / default) | Compiler default (C++17) | None | Must remain C++11-clean | `bindings/rust/build.rs` |

## 4. Shipped-build impact truth table

- **Executed by all shipped builds:** `src/tag.h` and `src/scanner.cc` are compiled unconditionally by `bindings/rust/build.rs` and linked into every `tree-sitter-rsx` parser instance. Every start tag, end tag, implicit end tag, and raw text block executes `Scanner::scan_tag_name`, `Tag::for_name`, `Tag::can_contain`, and `Scanner::scan_raw_text`.
- **Not touched:** generated `src/parser.c`, `grammar.js`, `scan_comment`.

## 5. Numerical & cross-backend API contract

- **Regime A (Exact integer / byte equivalence, 0 drift):**
  - **Compatibility reference:** unmodified upstream `src/scanner.cc` + `src/tag.h` (`ef49a573`). Every `TagType` classification, `Tag::can_contain(parent, child)` boolean, scanner token symbol, end-mark offset, serialized byte stream, and full `tree-sitter` parse S-expression must match byte-for-byte (`0` differences).
  - **Independent reference:** exact Python reference generated directly from the upstream `enum TagType`, 125 `TAG(...)` declarations, and 26 `TAG_TYPES_NOT_ALLOWED_IN_PARAGRAPHS` entries.
  - **Non-ASCII preservation:** ASCII (`c < 128`) uses inline branchless classification/uppercasing identical to C-locale `iswalnum`/`towupper`; non-ASCII (`c >= 128`) delegates directly to `iswalnum`/`towupper`.

## 6. Stack frame budget

Baseline `g++ -O3 -Isrc -fstack-usage -c src/scanner.cc` frames:
- `tree_sitter_rsx_external_scanner_scan`: `208` bytes
- `Scanner::scan_implicit_end_tag`: `192` bytes
- `tree_sitter_rsx_external_scanner_deserialize`: `112` bytes
- `get_tag_map()`: `96` bytes (+ `std::_Rb_tree` static init/destroy helpers up to `112` bytes)
- `tree_sitter_rsx_external_scanner_serialize`: `24` bytes
- Budget: hard fail if any function frame grows by `> 32 KB` or any scanner entry exceeds `4 KB`; warn if growth `> 8 KB`.

## 7. Role of Rattle on each target

- **x86-64 Linux (`rattle-opt` branch only):** Proved Rattle kernels (`#![total]`, `proved = True`, 0 axioms) for:
  1. `can_contain_base` vs `can_contain_opt` (128-bit bitmask equivalence across all `127 × 127` `(parent, child)` tag pairs),
  2. `ascii_tag_upper_base` vs `ascii_tag_upper_opt` (branchless ASCII classification & uppercasing equivalence across all `128` ASCII code points),
  3. `sorted_u64_lookup_base` vs `sorted_u64_lookup_opt` (binary search over strictly-sorted packed `u64` tag keys equivalence to linear scan), plus `pack_u64_be`.
  Exported via `libtree_sitter_rsx_rattle.so` and verified via direct C++ FFI parity and pinned CPU-0 benchmarks.
- **All shipped targets (x86-64, ARM64, WASM, macOS):** Clean C++11 backport in `src/tag.h` and `src/scanner.cc` with zero Rattle dependencies.
