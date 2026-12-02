"""Check that the SD font converter applies each kerning pair once."""

from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "lib/EpdFont/scripts"))

try:
    from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
    from fontTools.fontBuilder import FontBuilder
    from fontTools.pens.ttGlyphPen import TTGlyphPen
    from fontTools.ttLib import newTable
    from fontTools.ttLib.tables._k_e_r_n import KernTable_format_0
except ImportError:
    FontBuilder = None

UNITS_PER_EM = 1000
# With this ppem one design unit is one 4.4 fixed-point step.
PPEM = UNITS_PER_EM / 16
PAIR = (ord("A"), ord("V"))


def build_font(path, legacy_kern=None, gpos_kern=None):
    glyphs = [".notdef", "A", "V"]
    builder = FontBuilder(UNITS_PER_EM, isTTF=True)
    builder.setupGlyphOrder(glyphs)
    builder.setupCharacterMap({PAIR[0]: "A", PAIR[1]: "V"})
    pen = TTGlyphPen(None)
    pen.moveTo((0, 0))
    pen.lineTo((0, 500))
    pen.lineTo((500, 0))
    pen.closePath()
    builder.setupGlyf({name: pen.glyph() for name in glyphs})
    builder.setupHorizontalMetrics({name: (600, 0) for name in glyphs})
    builder.setupHorizontalHeader(ascent=800, descent=-200)
    builder.setupNameTable({"familyName": "KernTest", "styleName": "Regular"})
    builder.setupOS2()
    builder.setupPost()
    if gpos_kern is not None:
        addOpenTypeFeaturesFromString(builder.font, f"feature kern {{ pos A V {gpos_kern}; }} kern;")
    if legacy_kern is not None:
        kern = newTable("kern")
        kern.version = 0
        subtable = KernTable_format_0()
        subtable.version = 0
        subtable.coverage = 1
        subtable.format = 0
        subtable.kernTable = {("A", "V"): legacy_kern}
        kern.kernTables = [subtable]
        builder.font["kern"] = kern
    builder.save(path)


@unittest.skipIf(FontBuilder is None, "fontTools is not installed")
class SdFontKerningTest(unittest.TestCase):
    def extract(self, **tables):
        import fontconvert_sdcard

        with tempfile.TemporaryDirectory() as temp:
            path = str(Path(temp) / "kern.ttf")
            build_font(path, **tables)
            return fontconvert_sdcard.extract_kerning_fonttools(path, list(PAIR), PPEM).get(PAIR, 0)

    def test_pair_in_both_tables_uses_gpos_once(self):
        self.assertEqual(self.extract(legacy_kern=-50, gpos_kern=-50), -50)

    def test_gpos_value_wins_over_legacy_table(self):
        self.assertEqual(self.extract(legacy_kern=-20, gpos_kern=-50), -50)

    def test_legacy_table_alone_still_kerns(self):
        self.assertEqual(self.extract(legacy_kern=-50), -50)

    def test_gpos_alone_still_kerns(self):
        self.assertEqual(self.extract(gpos_kern=-50), -50)


if __name__ == "__main__":
    unittest.main()
