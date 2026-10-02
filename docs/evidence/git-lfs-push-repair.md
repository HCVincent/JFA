# 2026-10-02 — GitHub push size repair

## Diagnosis

GitHub Desktop's 2026-10-02 production log records three failed pushes of
`codex/natural-ivy` at 11:41:59, 11:49:11 and 12:03:58 UTC. Each transmitted
approximately 2.50 GiB and ended with `fatal: the remote end hung up unexpectedly`.
GitHub's single-push limit is 2 GiB. The unpublished objects also included nine
ordinary Git blobs larger than 100 MiB, all `.umap` files; the largest was
`Plugins/LivingVines/Content/Examples/CinematicStudy/LV_ClimbingSupports.umap`
at approximately 351.85 MiB. Splitting the push alone cannot address that file limit.

Official sources:

- https://docs.github.com/en/get-started/using-git/troubleshooting-the-2-gb-push-limit
- https://docs.github.com/en/repositories/working-with-files/managing-large-files/about-large-files-on-github
- https://github.com/git-lfs/git-lfs/blob/main/docs/man/git-lfs-migrate.adoc

The user explicitly authorized applying the verified migration and uploading this
branch. The remote did not contain `codex/natural-ivy` before publication.

## Migration and preservation

Only the 17 unpublished commits were rewritten, using LFS patterns
`*.uasset,*.umap,*.png,*.jpg,*.mp4`. Published commits were excluded using
`origin/main`, `origin/codex/plant-quality` and `origin/codex/surface-growth`.
The migration changes the Git representation of assets and `.gitattributes`;
it preserves source, document and asset contents.

- Original head: `c2c4877b9baf1ba9477a23af39e71c9a3f03aa64`.
- Migrated head: `3c7ef0d0b1ba9a1c12edeffb42d7c870de0481c5`.
- Original history retained locally at `codex/natural-ivy-before-lfs-20261002`.
- Commit mapping: [git-lfs-commit-map.csv](git-lfs-commit-map.csv).
- 51 dirty tracked/untracked files were copied to ignored local backups and
  SHA256-checked before and after integration. They were not staged or committed.
- Integration used `git update-ref` with an expected old head and `git read-tree`
  without a work-tree checkout, keeping active user files in place.
- Refreshing the index revealed CRLF-only differences in four historical build
  logs (`cinematic-build`, `final-build`, `launcher-build`, `surface-build`).
  Normalized text matched the committed versions exactly. Their pre-refresh
  bytes were backed up locally, then the committed raw bytes were restored.
- Existing local tags and other branches retain their original identities.
  This operation publishes only `codex/natural-ivy`, without force push or tags.

## Verification

- `init.cmd`: exit 0, 26 features and 5 harness tests passed. This is not product acceptance.
- `node scripts/ue.mjs doctor`: exit 0, UE 5.8.3 CL 58210709, Win64 VALID.
- Isolated migration: exit 0, 17 commits rewritten.
- All 17 before/after trees were compared. Outside `.gitattributes`, every
  difference was an expected binary-to-LFS-pointer conversion.
- 17,131 converted pointer references were checked across those trees. All
  1,458 unique LFS objects have exactly the original Git blob contents, checked
  using Git's SHA1 blob header and the full resource bytes.
- `git lfs fsck --objects --pointers HEAD`: exit 0, `Git LFS fsck OK`, both
  in the isolated repository and after integration into the main repository.
- Remaining unpublished ordinary Git blobs above 100 MiB: 0.
- Measured unpublished Git pack: 5,599,755 bytes (5.34 MiB).
- LFS objects: 1,458, approximately 6.55 GiB across the rewritten history.
- `git lfs push --dry-run origin codex/natural-ivy`: exit 0, 1,458 objects listed.
- Independent remote readback during upload: fetched `Content/Art/M_ForestFloor.uasset`
  from `origin` into a separate empty LFS cache, exit 0. The returned 16,514 bytes
  have SHA256 `2fcb328e8aa68b007d50525ea2e3f7143db59c76005a5275f7f8a529e1241da0`,
  matching the local pointer and original asset. This verifies actual server
  storage/download rather than merely inspecting local upload candidates.

Publication command:

```powershell
git -c push.followTags=false push --set-upstream origin codex/natural-ivy --progress
```

Publication succeeded with exit 0. The upload log reports
`Uploading LFS objects: 100% (1458/1458), 7.3 GB | 16 MB/s, done.` and creation
of `codex/natural-ivy` with upstream `origin/codex/natural-ivy`. The logged transfer
quantity is reported as emitted by Git LFS; the unique stored object sizes sum
to approximately 6.555 GiB.

An independent read-only Git LFS batch download-availability check returned
download actions for all 1,458 objects (6.555 GiB), with zero missing objects.
This checks all rewritten-history LFS objects without downloading the entire
collection a second time. The separate material readback above additionally
checks actual downloaded bytes.

`git ls-remote --heads origin refs/heads/codex/natural-ivy` was checked against
the migrated local head `3c7ef0d0b1ba9a1c12edeffb42d7c870de0481c5` after publication.
The documentation checkpoint is subsequently published through a normal push
on the same branch. Final push output, exit codes and remote/local head comparison
are retained in the ignored local recovery directory.

## Local recovery records

Ignored directory `.harness/push-repair-20261002` contains `diagnosis.json`,
`byte-validation.json`, `working-manifest.json`, `working-backup/`,
`pre-index-refresh-logs/`, `commit-map.csv`, `status-before.txt`,
`status-after.txt` and push logs/exit codes. The isolated rehearsal repository
uses Git alternates pointing at the primary repository and is not an independent
backup. The primary repository now stores its own migrated Git objects and LFS
objects; its original-history backup ref prevents original commits from being lost.

No UE product behavior was changed by this repair. Product tests were not rerun;
M2/feat-025 remains in progress and the existing art rejection remains effective.
Future clones need Git LFS; run `git lfs install` and `git lfs pull` if asset
files have been left as pointers. GitHub Desktop already supports Git LFS.
