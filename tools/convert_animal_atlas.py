"""Mechanically pack a generated 4x8 cartoon atlas for LVGL (Pillow, development only)."""
import argparse
from pathlib import Path
from PIL import Image


def convert(source, destination, name, *, packed=False, row_bands=None):
    if name not in ('goose', 'manul'):
        raise ValueError('Character must be goose or manul')
    atlas = Image.open(source).convert('RGBA')
    if atlas.width < 128 or atlas.height < 256:
        raise ValueError('Expected a four-column, eight-row source atlas')
    if packed and atlas.size != (512,1024):
        raise ValueError('Packed atlas must be 512x1024')
    destination = Path(destination)
    destination.mkdir(parents=True, exist_ok=True)
    output_atlas = Image.new('RGBA', (512, 1024))
    frames = []
    if row_bands is not None:
        if packed or len(row_bands) != 8:
            raise ValueError('Eight source row bands are required for an unpacked atlas')
        for index, (top,bottom) in enumerate(row_bands):
            if not 0 <= top < bottom <= atlas.height or (index and top < row_bands[index-1][1]):
                raise ValueError('Row bands must be ordered, non-overlapping and inside the source')
    # A generated atlas can have uneven row spacing. Explicit bands isolate
    # its real rows; use ONE common square/scale and baseline for all poses.
    side = max((atlas.width+3)//4, max(b-a for a,b in row_bands)) if row_bands else 0
    for row in range(8):
        for col in range(4):
            # Generated canvas dimensions need not be divisible by the grid size.
            bounds = (round(col*atlas.width/4), round(row*atlas.height/8),
                      round((col+1)*atlas.width/4), round((row+1)*atlas.height/8))
            if row_bands:
                bounds = (bounds[0],row_bands[row][0],bounds[2],row_bands[row][1])
            cell = atlas.crop(bounds)
            if row_bands:
                square = Image.new('RGBA',(side,side))
                square.paste(cell,((side-cell.width)//2,side-cell.height))
                cell = square
            # Uniform cell fitting, not independent silhouette fitting: preserve
            # pose size differences and motion. Premultiplied alpha avoids halos.
            if not packed:
                cell.thumbnail((120,120), Image.Resampling.LANCZOS)
            frame = Image.new('RGBA', (128,128))
            frame.paste(cell, ((128-cell.width)//2, (128-cell.height)//2))
            raw = bytearray(frame.tobytes('raw', 'BGRA'))
            for offset in range(0,len(raw),4):
                if raw[offset+3] == 0:
                    raw[offset:offset+3] = b'\0\0\0'
            output_atlas.paste(Image.frombytes('RGBA',(128,128),bytes(raw),'raw','BGRA'), (col*128,row*128))
            frames.append(bytes(raw))
    output_atlas.save(destination / f'{name}-atlas.png')
    (destination / f'{name}_frames.bin').write_bytes(b''.join(frames))


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('destination',type=Path)
    parser.add_argument('--name',required=True,choices=('goose','manul'))
    parser.add_argument('--packed',action='store_true',help='Repack the checked-in 512x1024 atlas without another resize/inset')
    parser.add_argument('--rows',help='Eight source top:bottom bands separated by commas when generated rows are uneven')
    args=parser.parse_args()
    bands=[tuple(map(int,part.split(':'))) for part in args.rows.split(',')] if args.rows else None
    convert(args.source,args.destination,args.name,packed=args.packed,row_bands=bands)
