# Harness execution — 2026-09-22 Asia/Taipei

init.cmd and node scripts/verify.mjs --harness: exit 0; 3/3 behavioral gate tests passed. The tests reject zero/failing/incomplete Automation reports, missing groups, cycles, WIP conflicts, unproved completion, path escape and stale evidence.
node scripts/ue.mjs doctor: exit 0, UE 5.8.2 CL 56702186, Win64 VALID.
Full verify before product creation: exit 1, missing JFA.uproject (expected; product cannot pass).
Course validator: exit 0, 88/100. Instructions 5, state 5, verification 3, scope 5, lifecycle 4 (out of 5 each). All three lost checks hardcode init.sh. Windows init.cmd was actually executed successfully; no dummy shell entrypoint added.
Raw results: harness-results.json. These results establish harness readiness for first use, not a working UE product.
Review fixed a Windows case-insensitivity bug: fingerprint included Scripts which matched harness scripts despite no product; product fingerprint now only includes actual product directories. Run directories include UUID suffix to prevent concurrent timestamp collisions.
