# Flow Ledger: `tjdevries/tree-sitter-rsx`

## 1. Policy & License Gate

- **Effective license:** MIT (`Cargo.toml:9`; zero copyleft headers in `src/scanner.cc`, `src/tag.h`, or bindings). `rattle-opt` may be pushed publicly to `offlineartisan/tree-sitter-rsx`.
- **AI policy:** None stated in repository.
- **Issue-first rule:** None stated in repository.
- **Base branch & template:** `master` (`ef49a5732b26c1f4bfb1ff6316902041cf26db2d`), no PR template.
- **Required checks:** `cargo test` (and `cargo test --release`), C++ scanner parity & sanitizer checks, cross-arch emulation (`zig cc -target aarch64-linux-musl` + `qemu-aarch64-static`, `wasm32-wasi` compile check).
- **Open PRs:** PR #1 (`feat: support rust comments`) touches `grammar.js`, `src/parser.c`, `scan_comment`, and comment dispatch in `src/scanner.cc`. Our optimization avoids all lines touched by PR #1.

## 2. `jev_proof_match` / `dsp_core` Reuse Log

- Ran `python3 /home/offlineartisan/rattle/docs/dsp/tools/jev_proof_match.py match src/tag.h --source "tree-sitter-rsx, C++, -O3"` -> errored locally (`failed to locate body for pub fn load_f64x4`).
- Inspected `/home/offlineartisan/rattle/proofs/dsp_core/specs/SortSearch.antt` directly: reused `SortedU32`, `first_match_idx`, `IsFirstMatch` concepts from `@rattle_dsp_proofs//dsp_core` without duplicating them.

## 3. Optimization Triage

### Bucket A (portable to C++11 in `src/tag.h` & `src/scanner.cc`)
1. Replace `static const std::map<std::string, TagType> TAG_TYPES_BY_TAG_NAME` (red-black tree of 125 heap-allocated `std::string` nodes) with a static length-bucketed sorted packed-`uint64_t` lookup table (123 tags of length 1..8 + 2 tags of length 10: `BLOCKQUOTE`, `FIGCAPTION`), eliminating `<map>`, static heap construction/destruction, and O(log N) pointer chasing.
2. Replace `std::find` linear scan over 26-element `TAG_TYPES_NOT_ALLOWED_IN_PARAGRAPHS` in `Tag::can_contain` with an O(1) 128-bit bitmask (`P_DISALLOWED_LO`, `P_DISALLOWED_HI`).
3. Eliminate per-tag heap allocations in `scan_tag_name` / `scan_start_tag_name` / `scan_end_tag_name` / `scan_implicit_end_tag` using a small stack buffer (`char[32]`) with `std::string` fallback only for custom tags > 32 bytes, plus zero-allocation tag comparison against the `tags` stack and inline ASCII `iswalnum`/`towupper` fast path (with `iswalnum`/`towupper` fallback for `c >= 128`).
4. Replace temporary `std::string` construction and libc `towupper` per ASCII byte in `scan_raw_text` with `const char *` + explicit length and inline ASCII uppercase fast path (also fixing `-Wsign-compare`).

### Bucket B (Rattle-only)
- Machine-checked totality (`#![total]`), zero-axiom AnTT refinement proofs in `rattle_opt/base/` and `rattle_opt/opt/`.

## 4. Proofs, Verification & Benchmarks

*(Populated after Step 2–5 runs.)*
