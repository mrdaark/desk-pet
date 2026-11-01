import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))

@unittest.skipUnless(importlib.util.find_spec('PIL'),'Optional Pillow asset tooling')
class AnimalConverterTests(unittest.TestCase):
    def test_order_bgra_padding_and_bit_exact_repack(self):
        from PIL import Image
        from convert_animal_atlas import convert
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            atlas=Image.new('RGBA',(888,1776))
            for row in range(8):
                for col in range(4):
                    atlas.paste((row+10,col+20,50,255),(col*222,row*222,(col+1)*222,(row+1)*222))
            source=root/'source.png';atlas.save(source)
            convert(source,root/'out','goose')
            data=(root/'out/goose_frames.bin').read_bytes();size=128*128*4
            self.assertEqual(len(data),32*size)
            for row in range(8):
                for col in range(4):
                    frame=data[(row*4+col)*size:(row*4+col+1)*size]
                    self.assertEqual(frame[:4],b'\0\0\0\0')
                    self.assertEqual(frame[(64*128+64)*4:(64*128+64)*4+4],bytes((50,col+20,row+10,255)))
            convert(root/'out/goose-atlas.png',root/'repack','goose',packed=True)
            self.assertEqual((root/'repack/goose_frames.bin').read_bytes(),data)

    def test_uneven_source_rows_do_not_clip_or_capture_neighbouring_poses(self):
        from PIL import Image
        from convert_animal_atlas import convert
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);atlas=Image.new('RGBA',(400,1000));bands=[]
            for row in range(8):
                top=row*120+3;bottom=top+75+row
                bands.append((top,bottom))
                # Distinct opaque rectangles touch both row boundaries. Wrong
                # uniform slicing either clips them or captures a neighbour.
                for col in range(4):
                    atlas.paste((row+10,col+20,50,255),(col*100+20,top,col*100+80,bottom))
            source=root/'source.png';atlas.save(source)
            convert(source,root/'out','manul',row_bands=bands)
            result=Image.open(root/'out/manul-atlas.png').convert('RGBA')
            for row in range(8):
                for col in range(4):
                    frame=result.crop((col*128,row*128,(col+1)*128,(row+1)*128))
                    raw=frame.tobytes()
                    opaque=[tuple(raw[i:i+3]) for i in range(0,len(raw),4) if raw[i+3]>250]
                    self.assertTrue(opaque)
                    self.assertTrue(all(rgb==(row+10,col+20,50) for rgb in opaque))
                    box=frame.getbbox();self.assertGreaterEqual(box[0],4);self.assertLessEqual(box[3],124)
