# Releasing SPSCring

The rules are **RELEASE-1**, the release base of HQ's bases: its words are in the HQ bases design until kyr-build carries the base as
a rules file (as it carries `share/code_style/CODE-1.json` for CODE). This page does not repeat them; it says only what is SPSCring's
own. The steps of one release are the README's [Release process](README.md#release-process). The two lanes a release can take, and
which one other repositories need, are in the platform's `docs/TEST_AND_DEMO.md` §2 (the kyr repository).

## What is SPSCring's own

| | |
|---|---|
| Version | `VERSION` (1.0.9 today). A version is its own commit: `VERSION` and the README's `History:` line (with its release sentence). |
| Pipeline | `./utils/run_pipeline.sh` from the repository's root: the pinned kyr-build's (3.2.0) `share/pipeline.sh`, GREEN only when no stage failed; the repository's own stage `docs` (`utils/check_docs.sh`) runs among its checks; its stage `reproducible` (`utils/check_reproducible.sh`) builds the debs again in a fresh clone of the commit and wants the same `SHA256SUMS`. |
| Release build | `./utils/deps.sh sysroot`, then `build/sysroot/share/kyr-build/build_root.sh enter --offline -- ./utils/build_deb.sh`, in two clean clones of the commit; `build/debs/SHA256SUMS` and every `.buildinfo` must be equal. |
| What a release holds | `libspscring_<version>_amd64.deb`, `libspscring-dev_<version>_amd64.deb`, one `.buildinfo` per deb, `SHA256SUMS` |
| Release workflow | `.github/workflows/release.yml`, on a `v*.*.*` tag: the Quality gate, then cicd's `c-release.yml@v2.3.3` (kind lib), whose one job verifies the published release (the tag is `v<VERSION>`, every asset at its hash in `SHA256SUMS`). It builds and publishes no deb; by hand (`workflow_dispatch`) it builds twice on two runners and compares, publishing nothing. |
| Publication | by the train: a draft GitHub release with every asset, downloaded back and checked; the SSH-signed annotated tag `v<VERSION>` pushed alone; the draft published and every asset checked again. |
| Signing | every commit and tag SSH-signed with the owner's key, authored by Roman Horshkov, with no AI trailer. Every commit since 8 Nov 2026 is signed; the newest tag (`v1.0.9`) verifies. |
| Branches | the work merged into `together`, `master` fast-forwarded to it, both pushed: `together` = `master` = origin. Quality runs on the push to `master`; Security weekly and on the tag. |
| Who pins it | by exact version and sha256 in their `deps.txt`: kyr (the platform manifest), kyr_host, kyr_server, kyr_rms (for its tests), and kyr_console (1.0.7, a pin left by design: its Quality runs only by hand). |

## Gaps against RELEASE-1

- RELEASE-1 says the release is published before the signed tag is pushed. Here, as in `docs/TEST_AND_DEMO.md` §2, a complete draft
  comes before the tag and is published seconds after it: publishing first would let GitHub make the tag itself, unsigned. The
  Release run waits for the publication (up to about 30 minutes). The rule's words and the practice differ; one of them should move.
