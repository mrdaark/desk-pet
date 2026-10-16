import csv
from pathlib import Path
import unittest


class OtaPartitionsTests(unittest.TestCase):
    def test_slots_fit_flash_and_preserve_settings_addresses(self):
        root = Path(__file__).resolve().parents[1]
        rows = list(csv.reader(line for line in (root/'partitions.csv').read_text().splitlines()
                               if line and not line.startswith('#')))
        parts = {name: (kind, sub, int(offset, 0), int(size, 0))
                 for name, kind, sub, offset, size in rows}
        self.assertEqual(parts['nvs'], ('data', 'nvs', 0x9000, 0x6000))
        self.assertEqual(parts['phy_init'][2], 0xf000)
        self.assertEqual(parts['otadata'][:2], ('data', 'ota'))
        self.assertEqual(parts['otadata'][3], 0x2000)
        slots = [p for p in parts.values() if p[0] == 'app']
        self.assertEqual({p[1] for p in slots}, {'ota_0', 'ota_1'})
        self.assertEqual(slots[0][3], slots[1][3])
        self.assertGreaterEqual(slots[0][3], 7*1024*1024)
        previous_end = 0x9000
        for _, _, offset, size in sorted(parts.values(), key=lambda p: p[2]):
            self.assertGreaterEqual(offset, previous_end)
            self.assertEqual(offset % 0x1000, 0)
            previous_end = offset + size
            self.assertLessEqual(previous_end, 16*1024*1024)
        for _, _, offset, _ in slots:
            self.assertEqual(offset % 0x10000, 0)


if __name__ == '__main__':
    unittest.main()
