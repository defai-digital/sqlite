# AkiDB fork of SQLite

This branch is the SQLite fork AkiDB maintains under ADR-0004,
https://github.com/defai-digital/akidb/blob/main/docs/adr/0004-maintained-engine-forks.md .
It carries changes AkiDB-S needs before an upstream release contains them.

| | |
| --- | --- |
| Base | SQLite 3.55.0, commit `65ceee7c97b1ec3db2c2e76a78f3c254abc1d473` |
| Branch | `akidb-s/perf` |
| Consumer | AkiDB-S, through `rusqlite` with the `bundled` feature, which today compiles the SQLite source shipped inside `libsqlite3-sys` |
| Status | Not a product dependency. AkiDB-S builds the SQLite bundled with libsqlite3-sys. |

## Rules for a change

1. Record the upstream check-in a change adapts, or state that it is new here.
2. Add a test that fails before the change, or a measurement taken before and after it. Keep the test in this repository.
3. Keep the file format and the C API compatible with 3.55.0.
4. Add a row to the patch list in the same commit series.
5. Offer a new change upstream. Merging here does not wait for that.

## Patch list

| Commit | What changed | Upstream source | Test or measurement |
|---|---|---|---|
| `0e2337b` | The page cache no longer raises its high-water key for the pending-byte page, which is only a temporary key during a page swap. This avoids scanning the whole cache when a commit truncates the page cache. | Backport of SQLite Fossil `98f99051665dd3d3b0a87119b34e38ee9077f8f3231a8d29f68470220353d087` (Git mirror `64d7554ec655383657b1ddacb90945792715dacb`) | Tests added to `test/pcache2.test` |
| `44d0429` | Bulk record transfer requires matching index roles. A WITHOUT ROWID primary key can contain short records left by ALTER TABLE ADD COLUMN; those stay out of ordinary indexes, while compatible primary keys still use the transfer optimization. | Backport of SQLite Fossil `71067bb2e1a6177d00d8824c2e8ada608533ee3782f75406dc27b290312dd9aa` (Git mirror `e51167d4cd529a80984ec46968bc493c94fa0c96`) | Tests added to `test/insert4.test` |
| `ce54e84` | UTF-16 statement tails map back to the same UTF-16 code units, including byte-order marks and surrogate handling. Oversized UTF-16 statements and registration names return SQLITE_TOOBIG, allocation failures are preserved, and null registration names for the function and collation APIs return SQLITE_MISUSE. | Adapted from SQLite Fossil `982dbaaa1aeca699493f77456dd0f037d691cbfc54bebb4cdc28e868a187bdeb` (Git mirror `b0bd9841a570a7548fe027cecb06ade67664dafd`) | New `test/c/utf16-limit.c` and tests added to `test/capi3.test` |
| `5371e3b` | OP_Column record decoding uses the decoded serial type and adjacent column offsets directly in the common record-read path. | Backport of SQLite Fossil `a6a77a6bbae70ed959f796ad68af538d87ac26637b646630f978a012ff3fa418` (Git mirror `2da5f5152a4d240a201b411aec63fa33d56f8ce1`) | None in the commit |
| `185b052` | FULL JOIN USING keeps its value and comparison affinity: mixed-affinity USING values are accounted for when deciding whether HAVING can move into WHERE, and scalar IN affinity is applied to a register copy so later uses observe the original value. | Backport of SQLite Fossil `703546f2fc74cdbc3df40373194ff0bfc2ec5ee5b97a2878da117c2d10862d4d` (Git mirror `7956863473965fc88dfba2d646e7f9d089e46a5b`) | Tests added to `test/misc005.sql` |
| `c43bd89` | The bounded ASCII scan is shared for the start offset and length in `substr()`, preserving scalar UTF-8 and NUL handling, so ASCII blocks are skipped during substring length scans. | Backport of SQLite Fossil `a279c41dd90b7dd1b847d3415df0d845262d8a0b257d297b4fb96c379325f506` (Git mirror `cd088eab336c103e80442386ec6e9f44bde06431`) | Tests added to `test/substr.test` |
| `269b696` | `length()` skips complete ASCII blocks and preserves the existing behavior for NUL and multibyte text. | AkiDB follow-up to `c43bd89` | Boundary and UTF-8 cases in `test/func.test` |
| `43bca70` | The first `EXPLAIN PRAGMA temp.*` opens the TEMP schema before compiling the statement. | Backport of SQLite Fossil `27f573b8d25fbc071d6fbd5c2c1798e48a5e2183de5974a5a64ed943d8da3252` (Git mirror `aaf3117a069287427f3f0e9dec37e7ce07276c2c`) | Fresh-connection cases in `test/misc005.sql` |

## Checks

Run on 2026-12-18 on macOS arm64 with `Apple clang version 21.0.0
(clang-2100.5.3.3)`, at `c43bd89`. `$SRC` is a checkout of this branch and
`$BLD` is an empty build directory outside it. Build commands ran in `$BLD`.
Each test ran in its own empty subdirectory of `$BLD`.

| Command | Result |
|---|---|
| `$SRC/configure` | Passed; warned that `/usr/bin/tclsh` 8.5 is used and no `tclConfig.sh` was found |
| `make sqlite3` | Passed |
| `make testfixture` | Failed: `TCL_CONFIG_SH must be set to point to a "tclConfig.sh"` |
| `make TCL_CONFIG_SH="/Applications/Xcode.app/Contents/Developer/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk/System/Library/Frameworks/Tcl.framework/tclConfig.sh" testfixture` | Passed; built with the macOS SDK Tcl 8.5 headers |
| `$BLD/testfixture $SRC/test/pcache2.test` | Passed: 0 errors out of 8 tests, exit 0 |
| `$BLD/testfixture $SRC/test/insert4.test` | Passed: 0 errors out of 111 tests, exit 0 |
| `$BLD/testfixture $SRC/test/capi3.test` | Passed: 0 errors out of 257 tests, exit 0 |
| `$BLD/testfixture $SRC/test/substr.test` | Passed: 0 errors out of 107 tests, exit 0 |
| `$BLD/sqlite3 --noinit $SRC/test/misc005.sql .q` | Passed: 126 tests run with 0 errors, exit 0 |
| `make sqlite3.o && make AUXTEST=utf16-limit utf16-limit && $BLD/utf16-limit` | Passed: exit 0, no output |

## Not done yet

- Full `make test` / `releasetest` run.
- Builds on Windows x64 and Ubuntu AMD64.
- Building AkiDB-S against this fork (rusqlite needs the amalgamation from this tree).
- `make testfixture` as documented: configure found only `/usr/bin/tclsh` 8.5.9 with no `tclConfig.sh`, so the plain command failed and testfixture plus the Tcl tests ran with the macOS SDK Tcl 8.5 instead of the 8.6+ recommended in `README.md`.
