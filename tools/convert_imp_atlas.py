"""Package imp animation frames for LVGL (development-only Pillow dependency)."""
import argparse
from pathlib import Path
from PIL import Image


def convert(source, destination, *, animation_frames=()):
    if animation_frames and len(animation_frames) != 3:
        raise ValueError('Provide exactly three animation variants beside the base atlas')
    inputs = [Image.open(p).convert('RGBA') for p in (source, *animation_frames)]
    rows = 2 if animation_frames else 8
    for atlas in inputs:
        if atlas.width % 4 or atlas.height % rows:
            raise ValueError('Expected four equal columns and two or eight equal rows')
    small = Image.new('RGBA', (320, 832))
    frames = []
    for state in range(8):
        for phase in range(4):
            atlas = inputs[phase] if animation_frames else inputs[0]
            width, height = atlas.width//4, atlas.height//rows
            col, row = (state%4, state//4) if animation_frames else (phase, state)
            x, y = col*width, row*height
            frame = atlas.crop((x, y, x+width, y+height)).resize((80, 104), Image.Resampling.NEAREST)
            # Canonicalize invisible RGB bytes; appearance/alpha are unchanged.
            pixels = bytearray(frame.tobytes('raw', 'BGRA'))
            for offset in range(0, len(pixels), 4):
                if pixels[offset+3] == 0:
                    pixels[offset:offset+3] = b'\x00\x00\x00'
            frame = Image.frombytes('RGBA', frame.size, bytes(pixels), 'raw', 'BGRA')
            small.paste(frame, (phase*80, state*104))
            # LVGL ARGB8888 on little-endian ESP32 stores B,G,R,A bytes.
            frames.append(bytes(pixels))
    destination.mkdir(parents=True, exist_ok=True)
    small.save(destination / 'imp-atlas.png')
    (destination / 'imp_frames.bin').write_bytes(b''.join(frames))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='Packed 4x8 atlas, or base 4x2 atlas with three --animation-frame variants')
    parser.add_argument('destination', type=Path)
    parser.add_argument('--animation-frame', type=Path, action='append', default=[])
    args = parser.parse_args()
    convert(args.source, args.destination, animation_frames=args.animation_frame)
