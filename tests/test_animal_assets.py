import hashlib
from pathlib import Path
import struct
import unittest

ASSETS = Path(__file__).resolve().parents[1] / 'components/pet_ui/assets'

class AnimalAssetsTests(unittest.TestCase):
    def test_each_character_has_32_distinct_complete_frames_with_clear_gutters(self):
        for name in ('goose', 'manul'):
            with self.subTest(character=name):
                data = (ASSETS / f'{name}_frames.bin').read_bytes()
                size = 128*128*4
                self.assertEqual(len(data), 32*size)
                hashes = set()
                for index in range(32):
                    frame = data[index*size:(index+1)*size]
                    alpha = frame[3::4]
                    self.assertGreater(sum(v > 200 for v in alpha), 300, (name,index))
                    self.assertGreater(sum(v == 0 for v in alpha), 1500, (name,index))
                    for y in range(128):
                        for x in (0,1,126,127):
                            self.assertEqual(alpha[y*128+x], 0, (name,index,x,y))
                    self.assertFalse(any(alpha[:256]), (name,index,'top'))
                    self.assertFalse(any(alpha[-256:]), (name,index,'bottom'))
                    hashes.add(hashlib.sha256(frame).digest())
                self.assertEqual(len(hashes), 32, name)
                preview = (ASSETS / f'{name}-preview.gif').read_bytes()
                self.assertGreater(len(preview),1000)
                self.assertEqual(preview[:6],b'GIF89a')
                raw = (ASSETS / f'{name}-atlas.png').read_bytes()
                self.assertEqual(struct.unpack('>II', raw[16:24]), (512,1024))

if __name__ == '__main__':
    unittest.main()
