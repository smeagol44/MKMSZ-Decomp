"""Boundary evidence for uncalled empty returns, on synthetic code. No media."""
import unittest

from empty_entries import CODE, RETURN, boundaries

BASE = CODE[1]
WORK = 0x24420001                       # addiu v0, v0, 1


class BoundaryTests(unittest.TestCase):
    """A 16-byte function, one free empty return, then another function."""

    def setUp(self):
        self.words = [WORK, WORK, RETURN, 0, RETURN, 0, WORK, WORK, RETURN, 0]
        self.before = {BASE: BASE + 16, BASE + 24: BASE + 40}
        self.runs = [(BASE + 16, 1, None, "neighbours")]

    def check(self):
        return boundaries(lambda a: self.words[(a - BASE) // 4], self.words, self.before, self.runs,
                          BASE + 4 * len(self.words))

    def test_free_extent(self):
        self.assertEqual(self.check(), [(BASE + 16, 1, 1, "neighbours", BASE, BASE + 16, BASE + 24)])

    def test_way_in(self):
        for index, word in ((0, 0x10400003),                                # branch to the return
                            (0, 0x10400004),                                # branch to its delay slot
                            (6, 0x1040FFFD),                                # the next function, backward
                            (0, 0x0C000000 | (BASE + 16 & 0xFFFFFFF) >> 2),  # call
                            (1, BASE + 20)):                                # stored address
            with self.subTest(word=hex(word)):
                self.setUp()
                self.words[index] = word
                with self.assertRaises(ValueError):
                    self.check()

    def test_unfinished_neighbour(self):
        self.words[2] = WORK
        with self.assertRaises(ValueError):
            self.check()

    def test_extent_known_before(self):
        for extents in ({BASE: BASE + 24, BASE + 24: BASE + 40}, {BASE: BASE + 16, BASE + 20: BASE + 40}):
            self.before = extents
            with self.assertRaises(ValueError):
                self.check()

    def test_called_entry_in_the_run(self):
        self.before[BASE + 16] = BASE + 24
        self.words[0] = 0x0C000000 | (BASE + 16 & 0xFFFFFFF) >> 2
        self.assertEqual(self.check()[0][2], 0)


if __name__ == "__main__":
    unittest.main()
