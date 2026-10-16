# Pixel imp

`imp-atlas.png` contains eight generated 80×104 RGBA cells in a 4×2 grid:

1. idle, 2. working (laptop), 3. waiting, 4. done,
5. happy, 6. alert, 7. sleep, 8. attention (wave).

`imp_frames.bin` stores those cells in row order as tightly packed little-endian
LVGL ARGB8888 (B,G,R,A bytes), 33,280 bytes per frame, 266,240 bytes total.
It is embedded only when `CONFIG_PET_CHARACTER_IMP=y`. The robot build does
not link this asset. No filesystem or PNG decoder is needed at runtime.

The image is displayed at 2× with nearest-neighbour sampling (160×208 pixels).
Pose changes follow existing pet moods; bobbing, movement while typing and a
jump/wave reaction use the existing 40 ms UI timer. These are eight state poses,
not eight full multi-frame animation sequences.

The source artwork was generated using the built-in imagegen tool on 2026-10-16,
using the user's supplied red pixel devil as a visual reference. No external
FreeBSD asset was downloaded. Prompt: see `generation-prompt.txt`.

To regenerate the binary from this checked-in review atlas (development only,
requires Pillow):

```bash
python3 tools/convert_imp_atlas.py \
  components/pet_ui/assets/imp-atlas.png \
  components/pet_ui/assets
```

The converter only packages/resizes the atlas into fixed cells and BGRA bytes;
ordinary ESP-IDF builds consume the checked-in binary and do not need Pillow.
