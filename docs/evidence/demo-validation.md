# Saved interactive exhibit

2026-09-22: UE 5.8.2 Editor build succeeded; saved /Game/Maps/Mycelium and /Game/Materials/M_Mycelium reopen in standalone D3D12 game. Earlier material ComponentMask connection and existing-level generation errors were corrected and every material connection now asserts success. The generator also requires a final success marker.

Real Windows keyboard input through the running JFA window verified Space pause, D view change, J intermediate JFA rounds, V live resize, A continuous inhibitor, arrow movement, 3 preset selection and R reset. Engine screenshots debug-id.png, debug-intermediate.png and interactive-inhibition-baseline.png show those states. Pause retained 37.93 seconds across subsequent screenshots. These baseline visuals precede final polish.

Windows Graphics Capture failed with SetIsBorderRequired / unsupported interface 0x80004002. Accessibility keyboard input worked, but coordinate mouse injection could not acquire geometry. No manual mouse check is claimed. Instead, node scripts/ue.mjs input-audit runs the saved level and sends UE 5.8 CreateSimulated input events through PlayerController; an audit-only screen sample is projected from the actual camera. The regular screen-to-plane-to-cell code and regular WasInputKeyJustPressed / IsInputKeyDown gameplay path execute. It asserts accepted left click, outside rejection, paused clock, reset, debug and resize. Test-only copies read the active persistent GPU coverage buffer before, during and after held right-button inhibition. All eleven assertions pass, exit 0; input-audit.txt records measured coverage.

The initial synthetic screen coordinate contained a fractional numerical remainder, which UE deprojection truncates to a pixel. Snapping the synthetic mouse sample to an integer pixel, as real cursor samples are, fixed the roundtrip without weakening its 0.01-cell tolerance. Observed cell was (96.000000,64.000010).

DemoResolution additionally checks every cell of the actual obstacle preset at 96×64 and 192×128 against Dijkstra, using exactly the runtime iteration bound. No wall or sealed-ring leakage. See demo-resolution-tests.json.
