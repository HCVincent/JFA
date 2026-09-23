# Runtime capacity — actual UE visual review

PASS after inspection of current D3D12 captures. Source fingerprint: 421d111906c7f7a786db555994952effb11d6e8980247dd69cd7964ffa770234.

- Reviewed the ten capacity-* interaction captures: mature field, held removal, separate held island, young/mature replant, two random recoveries, repeated hold, eight roots and maximum 32 roots. Held regions stay open; replants grow rather than restoring instantly. Runtime ROOTS / LIMIT is readable at the upper right, including 32 / 32.
- Reviewed all nine art-scenario-* and nine cinema-scenario-* frames in 3×3 contact sheets. Growth, retreat/recovery and passage remain visibly distinct; no missing-material checkerboard or all-black output. Three Understory captures preserve the forest lighting and composition. The mature macro frame cinema-camera-1-1-2.png was inspected at full output size.
- Original nine planar scenario images are byte-identical to HEAD 585d4b3, verified with git show versus freshly captured files.
- Maximum-capacity stress intentionally stacks roots at one origin: dense, elevated interwoven geometry is expected. It verifies available rendering capacity, not a curated new composition.

Evidence command batch and exact logs: capacity-runs.json. Raw screenshots are real UE output; QA contact sheets in .harness are only scaled arrangements for inspection.
