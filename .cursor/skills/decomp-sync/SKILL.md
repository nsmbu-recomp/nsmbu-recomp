---
name: decomp-sync
description: Pull nsmbu and Abood upstream into vendor/decomp (headers and vendored libs). Invoke as /decomp-sync.
disable-model-invocation: true
---

# Decomp sync

User-invoked only.
Updates `vendor/decomp` from upstream forks listed in `tools/decomp/sources.toml`.
The parent repo keeps a single `vendor/decomp` submodule gitlink on branch **master** (see `.gitmodules`).

Useful upstream for this port is usually **not** a blind `game` sync.
`--preset port` pulls `include/` and every `lib/*` tree from the **nsmbu** Clang forks, plus Abood **ninTexUtils**.
Add `game` only when you intentionally want `src/` and `include/` from `nsmbu/decomp` or `aboood40091/red-pro2`.

## Run

1. Ensure the submodule is present.

```bash
git submodule update --init vendor/decomp
git -C vendor/decomp checkout master
git -C vendor/decomp pull --ff-only
```

After a fresh clone, `submodule update` leaves a detached HEAD at the parent gitlink.
`checkout master` tracks `origin/master` for commits in `vendor/decomp`.

2. Preview the default port pull.

```bash
python3 tools/decomp/sync_upstream.py --dry-run --preset port
```

3. Apply it.

```bash
python3 tools/decomp/sync_upstream.py --preset port
```

4. Review changes inside the decomp repo.

```bash
git -C vendor/decomp status
git -C vendor/decomp diff --stat
```

Keep port-only edits.
Drop or rework files that only belong on Abood's mirror when the nsmbu fork is the source of truth.
When `include/` changed, refresh extracted names.

```bash
python3 recomp/names.py
```

5. Run the catalog test.

```bash
python3 tools/decomp/test_sync_upstream.py
```

6. Leave the diff uncommitted for human review.
Append a short note to `vendor/decomp/CHANGELOG.md` under today's `## YYYY-MM-DD` when the sync kept meaningful tree changes.
Add that date heading at the top when it is missing.
Record decomp sync notes only there.
Commit inside `vendor/decomp` and bump the parent gitlink only when the user asks.

Done when the diff is ready for review and `recomp/headers_names.txt` matches any `include/` update you kept.

## Presets and remotes

| Preset | Trees | Typical use |
| --- | --- | --- |
| `port` | `headers` + all `lib.*` + `lib_nintex` | Default port maintenance |
| `libs` | Same libs as `port`, no `headers` | Library-only refresh |
| `headers` | `include/` only | Name and declaration updates |
| `game` | `src/` and `include/` from fork | Rare, can overwrite port decomp |

```bash
python3 tools/decomp/sync_upstream.py --list
python3 tools/decomp/sync_upstream.py --preset libs
python3 tools/decomp/sync_upstream.py headers lib.Eft
python3 tools/decomp/sync_upstream.py --source abood headers
python3 tools/decomp/sync_upstream.py --source upstream game
```

`--source` applies to each tree that defines `fork` / `abood` in `sources.toml`.
`lib_nintex` always uses Abood's `ninTexUtils` (`python` branch).
Syncing `lib.Eft` also refreshes `lib/sead/packages/nw_ptcl/library/addins/Eft`.

## After a large import

When `src/` or many headers changed, spot-check symbols you rely on in `vendor/decomp`.

```bash
python3 tools/decomp/inventory.py
python3 tools/decomp/decomp_index.py vendor/decomp
```

Run the `decomp-build` skill on any body you touched or that moved under `tools/decomp_build/drop.txt`.
More analysis commands: `decomp-tools` skill and `tools/decomp/README.md`.

## Nested submodules (recovery)

If `vendor/decomp/lib/*` are gitlinks again:

```bash
git submodule update --init vendor/decomp
python3 tools/decomp/inline_vendor_libs.py
```

Leave that diff uncommitted.
Commit inside `vendor/decomp` and bump the parent gitlink only when the user asks.
