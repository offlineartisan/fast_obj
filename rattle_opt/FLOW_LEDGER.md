# Flow Ledger — `thisistherk/fast_obj`

## Step 1: Audit, Oracle & Baseline
- **Upstream HEAD:** `d620667` (`master`)
- **License:** MIT (root + all source files). Permissive; `rattle-opt` may be published.
- **Strict C89/C++17 baseline build:** PASS (`gcc -std=c89 -pedantic -Wall -Wextra -Werror`, `clang -std=c89 -pedantic -Wall -Wextra -Werror`, `g++ -std=c++17 -Wall -Wextra -Werror`, `clang++ -std=c++17 -Wall -Wextra -Werror`).
- **Upstream `fast_obj_test` vs `tiny_obj_loader` on `w0_balanced.obj` (300k v/vt/vn/f):** PASS (0 `CHECK FAILED`).
- **Frozen baseline hashes (unmodified upstream):**
  - `w0_balanced` (300k v/vt/vn/f, 43 MB): `0xe0e33a80`
  - `w1_dense8` (400k v/vt/vn, 100k f, 8-digit decimals, 45 MB): `0x4180cfe0`
  - `w2_varg` (300k v/vt/vn/f, mixed `%g`/`%.0f`/`%.6e`, 42 MB): `0x137f0d59`

## Step 2: Portable Rattle Proofs (`//base`, `//opt`, `//:fast_obj_bridge`)
- **Crates:** `//base:fast_obj_base`, `//opt:fast_obj_opt`, `//:fast_obj_bridge` -> `//:libfast_obj_rattle.so` (`#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, **0 axioms**, **0 `unsafe`**).
- **Reused `@rattle_dsp_proofs//dsp_core`:** `add64`, `div64`, `mul64`, `Canon`, `Fixed24` (`u32_le4`, `bytes3_or_eq_sum`), `IntSimdLanes` (`get_elem_to_get_or`), `Near` / `Estimate` (`scale_mant_f64_near`, `scale_mant_f64_canon_near`).
- **Properties proved:**
  - `swar_is_4_digits_exact`: exact equivalence of `(((w + 0x46464646) | (w - 0x30303030)) & 0x80808080) == 0` with per-byte `'0'..'9'` check over all $2^{32}$ byte quadruples `(b0, b1, b2, b3)`.
  - `swar_parse_4_digits_exact`: exact equivalence of 2-multiply 4-digit SWAR fold with `((d0 * 10 + d1) * 10 + d2) * 10 + d3` over all 10,000 digit quadruples.
  - `parse_decimal_mantissa_opt`: combined integer + 4-digit SWAR fractional + 1-digit tail accumulation equals `combined_mantissa = I * 10^f + F` with zero `u64` overflow for `int_len + frac_len <= 18`.
  - `mantissa_combine_exact_q` & `mantissa_u64_no_overflow`: exact cleared-denominator rational equivalence over `ℚ` and `< 10^18 < 2^64` overflow bound.
  - `scale_mant_f64_canon_near`: Regime C forward-error bound via `dsp_core` `Near`/`Estimate` for single-multiply binary64 scaling.
- **Verification commands & verdicts:**
  - `bazel test --disk_cache="$RATTLE_BAZEL_DISK_CACHE" --jobs=2 --nocache_test_results @rattle_dsp_proofs//dsp_core:dsp_core_test //base:all //opt:all`: **PASS (3/3 tests, 0 axioms)**.
  - `bazel build --disk_cache="$RATTLE_BAZEL_DISK_CACHE" --jobs=2 //:fast_obj_bridge //:libfast_obj_rattle.so`: **PASS**.
  - `dup_scan.py --min 2 --extra rattle_opt`: **0 duplicates of `dsp_core`**.
  - `objdump -d bazel-bin/libfast_obj_rattle.so`: **0 `ud2` traps** in all 6 exported functions.
  - **Planted-bug check (Rattle):** corrupted `0x46464646u32` -> `0x47474747u32` in `opt/src/lib.rt` -> `bazel build //opt:fast_obj_opt` FAILED (caught by `is_4_digits_swar`); restored -> PASS.
  - **Direct C FFI parity (`rattle_opt/harness/test_rattle_ffi.c`):** PASS across 65,536 `is_4_digits` boundary quadruples + 10,000 exhaustive `parse_4_digits` inputs + 100,000 OBJ decimal floats (0 diffs).

## Step 3: Native C89 Backport & Multi-Target Verification
- (To be populated after topic-branch verification.)
