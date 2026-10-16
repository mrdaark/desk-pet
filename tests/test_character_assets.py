import hashlib
from pathlib import Path
import struct
import unittest

ASSETS = Path(__file__).resolve().parents[1] / 'components/pet_ui/assets'


class CharacterAssetsTests(unittest.TestCase):
    def test_embedded_frames_are_complete_distinct_and_transparent(self):
        path = ASSETS / 'imp_frames.bin'
        self.assertTrue(path.exists(), 'Imp frames must be checked in for builds without asset tooling')
        data = path.read_bytes()
        size = 80 * 104 * 4
        self.assertEqual(len(data), size * 32)
        hashes = set()
        for i in range(32):
            frame = data[i*size:(i+1)*size]
            alpha = frame[3::4]
            self.assertEqual(alpha[0], 0)
            self.assertGreater(sum(v > 200 for v in alpha), 500)
            self.assertGreater(sum(v == 0 for v in alpha), 500)
            hashes.add(hashlib.sha256(frame).digest())
        self.assertEqual(len(hashes), 32)

    def test_waiting_frames_have_clear_gutters(self):
        # A stray red component in waiting phase 2 used to touch the right
        # cell edge and appeared as a floating mark beside the character.
        data = (ASSETS / 'imp_frames.bin').read_bytes()
        size = 80 * 104 * 4
        for phase in range(4):
            frame = data[(8+phase)*size:(9+phase)*size]
            for y in range(104):
                for x in (0, 1, 78, 79):
                    self.assertLessEqual(frame[(y*80+x)*4+3], 128,
                                     f'Waiting phase {phase}: visible edge pixel at {x},{y}')

    def test_reviewable_atlas_matches_frame_geometry(self):
        path = ASSETS / 'imp-atlas.png'
        self.assertTrue(path.exists(), 'Reviewable source atlas must be checked in')
        raw = path.read_bytes()
        self.assertEqual(raw[:8], b'\x89PNG\r\n\x1a\n')
        self.assertEqual(struct.unpack('>II', raw[16:24]), (320, 832))


if __name__ == '__main__':
    unittest.main()
