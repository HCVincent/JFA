# UE 5.8 baseline — 2026-09-22

Build succeeded using UE 5.8.2, MSVC 14.44.35221 and Windows SDK 10.0.22621.0 (46.34 s first successful build). Source/Targets/Config and saved /Game/Maps/Mycelium with top-down player-0 camera exist.
Actual D3D12 initialization selected NVIDIA RTX 4060 Ti (16107 MB), driver 591.74; CPU Ryzen 9 7900X, 64 GB system memory. No NullRHI.
Python map creation executed JFA_BASELINE_MAP_SAVED and saved the package. Commandlet exit=1 because UE emits an outdated VC runtime preflight error; this run is NOT recorded as passing.
JFA.Runtime.Baseline Automation ran and passed (1 test), asserting initialized hardware RHI and not NullRHI. UE exited 0. Initial wrapper then rejected missing UE.log because -log does not honor an absolute destination the way -abslog does. Corrected wrapper uses -abslog; rerun pending below.

Known environmental issue: VC runtime 14.44.35211.0 vs engine-requested 14.50.35719.0; bundled installer exits 0x80070003 without logs. Actual engine execution is possible but the warning/error must not be hidden. No engine, registry or security configuration altered.

Corrected wrapper rerun: node scripts/ue.mjs test --filter JFA.Runtime, exit 0, 1/1 Success, D3D12. Report baseline-tests.json. Saved map loaded by Editor default startup.
