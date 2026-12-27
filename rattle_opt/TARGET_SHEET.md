# Target Sheet — `thisistherk/fast_obj`

## 1. Repository & Policy Audit
- **Upstream repository:** `thisistherk/fast_obj`
- **Base branch:** `master` (commit `d6206674...`, `Merge pull request #54 from zeux/lines`)
- **License:** MIT (`LICENSE`, `fast_obj.h:6-26`, `fast_obj.c:3-23`, `test/test.cpp:3-23`) — permissive; `rattle-opt` branch may be published after sanitization.
- **AI policy:** None present (no `CONTRIBUTING*`, `AGENTS.md`, `CLAUDE.md`, or `.github/PULL_REQUEST_TEMPLATE*`). Standard AI disclosure will be included in the PR body.
- **CLA / DCO:** None required.
- **CI:** `.github/workflows/cflite_pr.yml` (ClusterFuzzLite ASan fuzzing on `main` PRs using `.clusterfuzzlite/fast_obj_fuzzer.cpp`).
- **Open PRs:** `#52` (support map `'bump'`), `#49` (memory allocator callbacks), `#48` (texture map name & path). None touch `parse_float`, `POWER_10_*`, or buffer padding.
- **Language & standard requirements:** Single-header C89 + C++ library (`README.md`: "should compile without warnings in both C89 or C++"). Must compile with zero warnings under `-std=c89 -pedantic -Wall -Wextra -Werror` (GCC & Clang) and `-std=c++17 -Wall -Wextra -Werror` (g++ & clang++).

## 2. Target Kernel & Shipped Callers
- **Target file & function:** `fast_obj.h:586-666` (`parse_float`) plus buffer tail padding in `fast_obj_read_with_callbacks` (`fast_obj.h:1530`) and `read_mtllib` (`fast_obj.h:1059`).
- **Shipped callers:**
  - `fast_obj_read()` / `fast_obj_read_with_callbacks()` -> `parse_buffer()` -> `parse_vertex()` / `parse_texcoord()` / `parse_normal()` -> `parse_float()`
  - `parse_mtllib()` -> `read_mtllib()` -> `read_mtl_single()` / `read_mtl_triple()` -> `parse_float()`
- **Shipped build configuration:** CMake Release (`-O3 -DNDEBUG`, GCC 16.2.1 & Clang 23.1.5 on x86-64 Linux, AMD Ryzen 9 7900X3D).

## 3. Numerical Contract
- **Integer digit parsing & 4-digit SWAR (Regime A, exact over `ℕ`):**
  - `is_4_digits(b0, b1, b2, b3)` iff each byte is in `48..57` (`'0'..'9'`).
  - `parse_4_digits(b0, b1, b2, b3) == ((d0 * 10 + d1) * 10 + d2) * 10 + d3` for all valid ASCII digit quadruples.
  - Combined integer mantissa accumulation over integer digits `int_digits` and fractional digits `frac_digits` with `int_digits + frac_digits <= 18` fits in `u64` (`< 10^18 < 2^64`) and satisfies `mant / 10^f == int_part + frac_part / 10^f` over `ℚ`.
- **Binary64 scaling & float output (Regime B / C):**
  - Fast path computes `(double)mant * POWER_10_NEG_SIGNED[neg][frac_digits]` (with signed `-0.0` preserved via `-1.0 * 0.0 == -0.0`), then applies any `e`/`E` exponent via `POWER_10_POS`/`POWER_10_NEG` identically to upstream, and narrows to `float`.
  - Fallback path (> `FAST_OBJ_MANT_MAX_DIGITS` digits) reproduces upstream `double` accumulation verbatim.
  - Accuracy vs `strtof`: 0 misses across 933,483 `%.9g` round-trip floats in `[1e-18, 1e18]`, 0 diffs across 4M `%.6f`/`%.8f` OBJ floats, and `<= 1 ULP` across 2M random 1..18-digit decimals with exponents `e-19..e+19`.

## 4. Verification Matrix
- Native x86-64 Linux (AMD Ryzen 9 7900X3D):
  - `gcc -std=c89 -pedantic -Wall -Wextra -Werror -O3`
  - `clang -std=c89 -pedantic -Wall -Wextra -Werror -O3`
  - `g++ -std=c++17 -Wall -Wextra -Werror -O3`
  - `clang++ -std=c++17 -Wall -Wextra -Werror -O3`
  - CMake Release (`-DFAST_OBJ_BUILD_TEST=ON`) + `fast_obj_test` vs `tiny_obj_loader`
  - ASan + UBSan (including ClusterFuzzLite-style edge/truncated inputs)
  - `-fstack-usage` frame audit vs baseline
  - Emulated cross-arch: `zig cc -target aarch64-linux-musl -O3` + `qemu-aarch64-static`, `zig cc -target wasm32-wasi -O3` compile check
  - Rattle proofs (`bazel test //base:... //opt:...` + `@rattle_dsp_proofs//dsp_core:dsp_core_test`, 0 axioms, 0 `dsp_core` duplicates) + direct C FFI parity harness against `libfast_obj_rattle.so`
  - Pinned uncontended core (`taskset -c 20`) interleaved A/B benchmarks (20 rounds after warmup) on both isolated `parse_float` and end-to-end `fast_obj_read`
