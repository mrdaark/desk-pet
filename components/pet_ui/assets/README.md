# Animated pixel imp

`imp-atlas.png` is a 4×8 grid of 80×104 RGBA cells. Each row is one state,
with four animation phases from left to right:

1. idle/blink/tail, 2. typing, 3. waiting, 4. celebration,
5. happy/laugh, 6. alert, 7. sleeping/breathing, 8. waving for attention.

`imp-preview.gif` shows the actual four phases of all eight states at a common
160 ms interval for visual review. Firmware uses state-specific timings:

| State | Timing |
|---|---|
| Idle | 2600 ms open eyes, then three 100 ms blink/reopening phases |
| Working | 120 ms/frame |
| Waiting | 240 ms/frame |
| Done | 120 ms/frame |
| Happy | 160 ms/frame |
| Alert | 180 ms/frame |
| Sleep | 600 ms/frame |
| Attention | 120 ms/frame during the existing 4 s reaction |

Changing states restarts that state's sequence. Attention uses elapsed time
from the notification and returns to the current normal state afterwards.
Urgent alerts keep their frightened/fire sequence and completion keeps its
celebration during attention instead of switching to the friendly wave.
Both sequences continue without restarting when attention ends.
Pose changes and local hand/eye/tail animation are baked into the frames;
whole-character bobbing/jumping still runs as an additional layer.

`imp_frames.bin` stores cells in row order, state then phase, as tightly packed
little-endian LVGL ARGB8888 (B,G,R,A), 33,280 bytes/frame, 1,064,960 bytes total.
Only the imp build embeds it. The image displays at nearest-neighbour 2×
(160×208 pixels). Frames are referenced in flash, not copied into a RAM atlas.
No filesystem, GIF/PNG decoder, or Pillow is needed for ordinary builds.
RGB bytes of fully transparent pixels are zeroed during packaging without
changing their visible appearance or alpha.

The base atlas and three closely matched animation variants were generated
using built-in imagegen from the user's red pixel devil reference. The full
prompts are in `generation-prompt.txt`; no external FreeBSD asset was downloaded.

Regenerate the binary from the checked-in review atlas (development only,
requires Pillow):

```bash
python3 tools/convert_imp_atlas.py \
  components/pet_ui/assets/imp-atlas.png \
  components/pet_ui/assets
```

The converter also accepts a base 4×2 atlas plus three `--animation-frame`
4×2 variants and packs them into the final state-by-phase layout. This is
mechanical asset packaging; it does not synthesize animation poses.

The waiting and alert rows were replaced on 2026-10-16 using built-in imagegen.
Waiting has clear gutters (the original phase 2 had an isolated red edge fragment).
Alert has frightened eyes, an open worried mouth and four flickering flame phases.
The remaining six rows are byte-for-byte unchanged. Generated cells were cropped
to their visible bounds and fitted inside transparent 80×104 cells with nearest
neighbour scaling; the binary and review GIF were repackaged from the atlas.
