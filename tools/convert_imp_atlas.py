"""Package a generated 4x2 sprite atlas for LVGL (development-only Pillow dependency)."""
import argparse
from pathlib import Path
from PIL import Image


def convert(source, destination):
    atlas = Image.open(source).convert('RGBA')
    if atlas.width % 4 or atlas.height % 2:
        raise ValueError('Expected four columns and two rows of equal cells')
    width, height = atlas.width // 4, atlas.height // 2
    small = Image.new('RGBA', (320, 208))
    frames = []
    for i in range(8):
        x, y = (i % 4) * width, (i // 4) * height
        frame = atlas.crop((x, y, x+width, y+height)).resize((80, 104), Image.Resampling.NEAREST)
        small.paste(frame, ((i % 4)*80, (i // 4)*104))
        # LVGL ARGB8888 on little-endian ESP32 stores B,G,R,A bytes.
        frames.append(frame.tobytes('raw', 'BGRA'))
    destination.mkdir(parents=True, exist_ok=True)
    small.save(destination / 'imp-atlas.png')
    (destination / 'imp_frames.bin').write_bytes(b''.join(frames))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    convert(args.source, args.destination)
