# SPSCring

[![Quality](https://github.com/RomanHorshkov/SPSCring/actions/workflows/quality.yml/badge.svg?branch=master)](https://github.com/RomanHorshkov/SPSCring/actions/workflows/quality.yml?query=branch%3Amaster)
[![Security](https://github.com/RomanHorshkov/SPSCring/actions/workflows/security.yml/badge.svg?branch=master)](https://github.com/RomanHorshkov/SPSCring/actions/workflows/security.yml?query=branch%3Amaster)
[![Release](https://github.com/RomanHorshkov/SPSCring/actions/workflows/release.yml/badge.svg?branch=master)](https://github.com/RomanHorshkov/SPSCring/actions/workflows/release.yml?query=branch%3Amaster)
![Coverage](.github/badges/coverage.svg)
[![Version](https://img.shields.io/github/v/tag/RomanHorshkov/SPSCring?label=version)](https://github.com/RomanHorshkov/SPSCring/tags)
[![License](https://img.shields.io/github/license/RomanHorshkov/SPSCring)](LICENSE)

Built on: CODE CODE-1 (C coding rules), checked by ./utils/kyr_code_style.sh

Single Producer Single Consumer (SPSC) ring buffer implemented in C11 with lock-free semantics for exactly one producer and one consumer thread. The data type is `int` and is intended for use with socket file descriptors.

Public API documentation is in `app/spscring.h`.

## API contract

The following behaviors are part of the public interface and must remain stable:

- `spsc_ring_push(NULL, ...)` returns `-1`.
- `spsc_ring_pop(NULL, ...)` returns `-1`.
- `spsc_ring_is_empty(NULL)` returns `1`.
- `spsc_ring_is_full(NULL)` returns `0`.
- `spsc_ring_capacity(NULL)` returns `0`.
- `spsc_ring_size(NULL)` returns `0`.
- `spsc_ring_reset(NULL)` is a no-op.
- `spsc_ring_destroy(NULL)` is a no-op.
- Exactly one producer and one consumer are supported.
- `spsc_ring_reset` is not thread-safe and must only be used when threads are stopped or externally synchronized.
- The ring stores `int` values and is intended for socket file descriptors.
- Capacity is fixed after initialization and must be a power of two.
- Empty when `head == tail`, full when `(tail - head) == size`.

## Implementation choices

Key design decisions:

- Single-producer, single-consumer only.
- Capacity must be a power of two; masking is used only for indexing.
- Full capacity is usable. Full when `(tail - head) == size`, empty when `head == tail`.
- Full/empty checks use full counters, not masked indices. This avoids the classic “lost slot” design and stays correct across wrap.
- Indices are 64-bit and monotonic. Wrap is effectively irrelevant for real workloads on 64-bit targets.
- Stored values are `int` and are independent of index width.
- Arithmetic cost is negligible compared to atomic loads/stores; the critical path is memory ordering and cacheline traffic.

## Lock-free target support

SPSCring does not silently use lock-backed atomic operations. At initialization, it checks the two actual `_Atomic uint64_t` counters with C11 `atomic_is_lock_free`; if either check fails, `spsc_ring_init` returns `NULL` before allocating the data buffer. This is the definitive portable check.

The project build and integration-test scripts additionally define `SPSC_REQUIRE_ALWAYS_LOCK_FREE`. On GCC and Clang, the compiler target's same-width atomic lock-free macro is checked during compilation, so unsupported targets fail the build early. This is a compiler/CPU-target property, not an OS macro. Standalone consumers that do not define this macro still receive the runtime refusal rather than a lock-based ring.

## Index width, wrap, and uptime

Wrap means the counter goes back to 0 after hitting its maximum value. Uptime is how long the process runs without restarting.

Why index width matters:

- `uint32_t` is lock-free on most targets but wraps quickly at high throughput.
- `uint64_t` pushes wrap so far out that it is effectively irrelevant for real workloads.
- `uint8_t` is not practical; wrap occurs after 256 increments and masked checks break almost immediately.

Wrap time intuition for a counter of width `N`:

`wrap_time_seconds ≈ 2^N / ops_per_second`

Examples:

- At 1,000,000 ops/s, a `uint32_t` counter wraps in about 71 minutes.
- At 1,000,000 ops/s, a `uint64_t` counter wraps in about 585,000 years.

## Build system

`utils/` holds the pinned kyr-build's wrappers and `utils/spscring_project.sh`, which declares the library, the suites (test seams `-DSPSC_RING_TESTING` in the coverage and sanitizer runs only), the gates and the debs:

- `utils/build_libs.sh [profile …]` builds the static and shared libraries per profile into `build/<profile>/` (release gated by `check_hardening.sh`).
- `utils/build_UTs_release.sh` builds and runs unit tests against the release library.
- `utils/build_UTs.sh` measures line/branch coverage across BOTH `tests/UTs` and `tests/ITs` against one shared instrumented object (100% gate on both dimensions).
- `utils/build_ITs.sh` builds and runs the threaded integration tests against the release archive.
- `utils/build_sanitizer_tests.sh` runs UTs, ITs, and a reduced stress run under ASan, UBSan, and LSan.
- `tests/stress/stress_mt.c` is the large-scale proof: one producer against one consumer for millions of hand-offs, correctness by a consumer-owned per-item bitmap (duplicate or out-of-order delivery aborts immediately). `utils/build_stress.sh` + `utils/run_stress.sh` build and run it (results under `tests/results/stress/`).
- `utils/build_tsan_tests.sh` separately runs ITs and reduced stress under ThreadSanitizer (never mixed with ASan); it runs the binaries under `setarch -R` because ASLR on recent kernels breaks TSan's shadow mapping.
- `utils/build_deb.sh` builds `libspscring` and `libspscring-dev` + `SHA256SUMS` (hardening-checked); `utils/run_pipeline.sh` runs the whole board (deps and tiers, template, the docs gate, ABI, every profile, release UTs, coverage, ITs, sanitizers, stress, TSan in every run (`GCC_BUILD_ENABLE_TSAN=1` in the project file), packaging, the smoke test against the built debs, the reproducible stage (`utils/check_reproducible.sh`: a fresh clone of the commit builds the same debs)).
- `utils/check_docs.sh` (a repository gate, the pipeline's `docs` check): Doxygen over `app/spscring.h` with every warning an error (skipped where doxygen is absent), this README's API contract compiled and run against `app/spscring.c` (every declared function but `spsc_ring_init` must have its line), and its wrap times within 1 % of `2^N / r`.

## Dependencies

Build tools:

- GCC or Clang with C11 support

Test and coverage tools:

- `cmocka` (unit and integration tests)
- `gcovr` (coverage reports for UTs)

Packaging:

- `dpkg-deb` (for `.deb` packaging)

## Tests & coverage

Unit tests live under `tests/UTs` and are powered by [cmocka](https://cmocka.org/). Install `cmocka` before running:

```bash
./utils/build_UTs.sh
```

Release unit tests can be run with:

```bash
./utils/build_UTs_release.sh
```

Integration tests live under `tests/ITs` and can be run with:

```bash
./utils/build_ITs.sh
```

Memory and undefined-behavior checks run both suites with AddressSanitizer, UndefinedBehaviorSanitizer, and LeakSanitizer:

```bash
./utils/build_sanitizer_tests.sh
```

The **Quality** workflow's `sanitizers` and `thread-sanitizer` jobs run on every push and pull request, after `build`, beside the stress job:

```bash
./utils/build_stress.sh && ./utils/run_stress.sh
./utils/build_tsan_tests.sh
```

Coverage artifacts are written to `tests/results/UTs/`. The `unit-tests-coverage` job runs on every push and pull request. It uses the same `gcovr` output generated by `build_UTs.sh` and fails unless both line and branch coverage are 100%; therefore a passing **Coverage** badge reflects the enforced pipeline result, rather than a separately maintained value.

`utils/smoke_test_package.sh` compiles and runs `tests/package/smoke.c` against ONLY the installed package (`/usr/local/include`, `/usr/local/lib`), proving the shipped `.deb` works standalone rather than just that the source builds. The `package-smoke` job runs it right after building and installing the package.

## License

MIT, see `LICENSE`.

## Release process

Releases come from the release train; CI verifies them and publishes nothing. The release line is `together`, fast-forwarded
into `master`. Per version:

1. Run the complete local validation pipeline on the release commit, `VERSION` bumped:

   ```sh
   ./utils/run_pipeline.sh
   ```

2. Build it twice from two clean clones of that commit, each in kyr-build's pinned noble build root
   (`./utils/deps.sh sysroot`, then `build/sysroot/share/kyr-build/build_root.sh enter --offline -- ./utils/build_deb.sh`):
   `SHA256SUMS` and every `.buildinfo` must be equal (`utils/build_deb.sh` strips the staged shared object and verifies that
   exact object with `check_hardening.sh`).
3. Make a draft GitHub release `v<VERSION>` at that commit with both debs, one `.buildinfo` per deb and `SHA256SUMS`; download
   it back and check it.
4. Push the SSH-signed annotated tag at that commit, alone (GitHub's ref must be the tag object), then publish the draft and
   check every asset again. For `VERSION=2.0.0`:

   ```sh
   git tag -s v2.0.0 -m "SPSCring 2.0.0" <commit>
   git push origin refs/tags/v2.0.0
   gh release edit v2.0.0 --draft=false --verify-tag
   ```

The [`Release` workflow](./.github/workflows/release.yml) requires the full
[`Quality` gate](./.github/workflows/quality.yml) to pass, then rejects a tag
that does not equal `v${VERSION}` and verifies the published release (cicd's
`c-release.yml@v2.3.3`): every asset but `SHA256SUMS` and the `.buildinfo`
files is in `SHA256SUMS` at its hash. It waits up to about 30 minutes for the
publication and fails when the release is still missing; it builds and
publishes nothing. Each release carries (no build-provenance attestation):

- `libspscring_<version>_<arch>.deb` — runtime: `/usr/local/lib/libspscring.so.<version>` + soname symlink, `ldconfig` hooks.
- `libspscring-dev_<version>_<arch>.deb` — development: `/usr/local/include/spscring.h`, `/usr/local/lib/libspscring.a`, `libspscring.so` linker symlink. Depends on `libspscring (= <version>)`.
- one `.buildinfo` per deb (the build's record: commit, build root, toolchain, inputs) and `SHA256SUMS` (the debs).

Both replace the former single `spscring` package.

To build and verify the package locally without publishing a release:

```sh
./utils/build_deb.sh
cd build/debs
sha256sum --check SHA256SUMS
sudo apt-get install ./libspscring_<version>_<arch>.deb ./libspscring-dev_<version>_<arch>.deb
```

The workflow can also be run without a tag from the GitHub Actions interface
or with `gh workflow run release.yml`: it then builds the debs twice on two
runners and compares every hash, publishing nothing.

## Continuous integration

Four workflows, a connected graph rather than independent races on every push:

- **Quality** (`.github/workflows/quality.yml`, cicd's `c-quality.yml@v2.3.3`, kind lib) — `build` →
  `compiler-portability`, `unit-tests-coverage`, `integration`, `stress`, `sanitizers` and
  `thread-sanitizer`, beside `dependency-law`, `abi-gate` and `format-check`; `package-smoke` after
  every one of them. Also invocable as a reusable workflow.
- **Security** (`.github/workflows/security.yml`) — CodeQL + GCC's `-fanalyzer`, on release
  tags plus a weekly schedule (Monday 06:00 UTC) and by hand.
- **Release** (`.github/workflows/release.yml`, cicd's `c-release.yml@v2.3.3`) — on a tag, requires
  Quality to pass, then verifies the release the train published before it tagged: the tag equals
  `v<VERSION>`, every asset but `SHA256SUMS` and the `.buildinfo` files is in `SHA256SUMS` at its
  hash; it waits up to about 30 minutes for the publication, fails when it is missing, and builds
  and publishes nothing. The train builds each version twice to one hash in kyr-build's noble build
  root, makes a draft release (the debs, one `.buildinfo` per deb, `SHA256SUMS`), pushes the signed
  tag, then publishes the draft; the consumers pin each deb by sha256 in their `deps.txt`. Run by
  hand, the workflow builds twice on two runners and compares every hash, publishing nothing.
- **Coverage badge** (`.github/workflows/coverage-badge.yml`) — after a successful Quality run on
  master, commits the badge refreshed from its coverage summary.

## Build profiles & hardening

Builds go through `utils/build_libs.sh [profile ...]`, driven by the profile catalog of the pinned `kyr-build` package (`deps.txt`; `utils/gcc_build_profiles.sh` and `utils/check_hardening.sh` are thin wrappers over `build/sysroot/share/kyr-build/`, never copies); artifacts land in `build/<profile>/`; `utils/check_hardening.sh` gates every release artifact.

| Profile | Optimization | Warnings | Instrumentation | Hardened | Use it for |
|---|---|---|---|---|---|
| debug | `-Og -g3` | the whole set, `-Werror` | — | no | day-to-day development |
| audit | `-O1 -g3` | the whole set, `-Werror`, + `-fanalyzer` | — | yes | compiler-driven validation |
| sanitize | `-O1 -g3` | the whole set, `-Werror` | ASan+UBSan+LSan | yes minus FORTIFY — conflicts with ASan | runtime bug hunting |
| release | `-O2 -DNDEBUG` | the whole set, `-Werror` | — | yes — full set below | production / the deb payload |
| native | `-O3 -flto=auto -march=native` | the whole set, `-Werror` | — | yes | benchmarks on the deploy box |
| extreme | `-O3 -flto=auto -march=native` | the whole set, `-Werror` | — | deliberately none | max-perf experiments only |

Release hardening, by stage:

| Flag | Stage | Purpose |
|---|---|---|
| `-fstack-protector-strong` | compile | stack canary on frames with arrays / address-taken locals |
| `-fstack-clash-protection` | compile | page-by-page stack growth — the guard page can't be jumped |
| `-fcf-protection=full` | compile | x86-64 CET: indirect-branch tracking + shadow stack, NOP on older CPUs |
| `-D_FORTIFY_SOURCE=3` | preprocess | checked libc calls with dynamic object sizes |
| `-fPIC` | compile | position-independent code for the .so |
| `-Wl,-z,relro -Wl,-z,now` | link | GOT/PLT read-only after load — full RELRO |
| `-Wl,-z,noexecstack` | link | non-executable stack asserted |
| `-Wl,-z,defs` | link .so | undefined symbols fail the build not the load |

Build from a clean clone: `./utils/deps.sh sysroot && eval "$(./utils/deps.sh env)" && ./utils/run_pipeline.sh` (no sudo; every pin of `deps.txt` lands in `build/sysroot/`). Diagram: `docs/diagrams/tooling_sequence.puml`.

ABI: `abi/layout.txt` is the committed public ABI of `app/spscring.h` (layouts, enumerator values, callbacks, function signatures, numeric constants), checked by kyr-build's gate through `utils/check_abi.sh` (pipeline stages `abi` and `abi-exports`): a changed line needs a raised major, a new public name a raised minor, and `libspscring.so` exports exactly the declared functions as `<name>@@SPSCRING_<major>` (`utils/spscring.map`); `utils/spscring_project.sh` says what is public. Debs through kyr-build's `lib/deb.sh` (`X-Kyr-Tier`, byte-reproducible). Diagram: `docs/diagrams/abi_exports.puml`.

Gates of the pinned kyr-build (3.2.0) in the pipeline: legacy names (`legacy_names.allow` fences history only), pragmas (no diagnostic off-switch outside `pragmas.allow`), tables (the control-table rules), code style (`code_style.cfg`: the base CODE, `./utils/kyr_code_style.sh`) and warnings; every profile builds under the whole warning set and `-Werror`, the tests included.

History: 1.0.9 takes the base CODE (CODE-1, checked by kyr-build 3.2.0's `kyr_code_style.sh` in the pipeline's stage `code-style`, mode gate): both files' cards name their author and date, the sections carry their banners, the private functions are named `_name`, the test seams' variables `g_`, the allocation seam is three private functions; the release object is byte-identical, the API and ABI unchanged.
