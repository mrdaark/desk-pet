import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))


@unittest.skipUnless(importlib.util.find_spec('PIL'), 'Optional Pillow asset tooling')
class ImpConverterTests(unittest.TestCase):
    def test_state_then_phase_order_and_bgra_export(self):
        from PIL import Image
        from convert_imp_atlas import convert
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            paths = []
            for phase in range(4):
                atlas = Image.new('RGBA', (320, 208))
                for state in range(8):
                    cell = Image.new('RGBA', (80, 104), (state+1, phase+2, 40, 255))
                    atlas.paste(cell, ((state%4)*80, (state//4)*104))
                path = root / f'phase{phase}.png'
                atlas.save(path)
                paths.append(path)
            convert(paths[0], root/'out', animation_frames=paths[1:])
            data = (root/'out/imp_frames.bin').read_bytes()
            self.assertEqual(len(data), 80*104*4*32)
            for state in range(8):
                for phase in range(4):
                    offset = (state*4+phase)*80*104*4
                    self.assertEqual(data[offset:offset+4], bytes((40, phase+2, state+1, 255)))
            convert(root/'out/imp-atlas.png', root/'repacked')
            self.assertEqual((root/'repacked/imp_frames.bin').read_bytes(), data)


if __name__ == '__main__':
    unittest.main()
