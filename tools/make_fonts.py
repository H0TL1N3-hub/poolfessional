# Makes the two small fonts of the MODS page (src/shared_menu_title.ttf and src/shared_menu_text.ttf) from the original ones.
#   python tools/make_fonts.py BarlowCondensed-Bold.ttf Figtree.ttf        needs: pip install fonttools
# Only the Latin letters stay, the text is a little heavier than regular, and the families get names of their own, so that they never mix with
# the full fonts of another mod. Both are under the SIL Open Font License 1.1: see licenses/.
import os
import sys
from fontTools.subset import Options, Subsetter
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

LETTERS = [*range(0x20, 0x7F), *range(0xA0, 0x180), 0x218, 0x219, 0x21A, 0x21B, 0x1E9E, 0x2013, 0x2014, *range(0x2018, 0x201F), 0x2022, 0x2026, 0x202F, 0x2039, 0x203A, 0x20AC, 0x2122]
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')
for source, name, weight in ((sys.argv[1], 'title', None), (sys.argv[2], 'text', 440)):
    font = TTFont(source, recalcTimestamp=False)
    if weight:
        font = instantiateVariableFont(font, {'wght': weight})
    o = Options(hinting=False, layout_features=[], name_IDs=[0, 1, 2, 3, 4, 5, 6, 13, 14], notdef_outline=True)
    o.drop_tables += ['GDEF', 'GPOS', 'GSUB', 'STAT', 'DSIG', 'gasp', 'GlyphOrder']
    s = Subsetter(o)
    s.populate(unicodes=LETTERS)
    s.subset(font)
    family = 'HM Menu ' + name.capitalize()
    for i, text in ((1, family), (2, 'Regular'), (3, family + ' 1'), (4, family), (6, family.replace(' ', ''))):
        font['name'].setName(text, i, 3, 1, 0x409)
    font['name'].names = [n for n in font['name'].names if n.platformID == 3 and n.langID == 0x409]
    font['OS/2'].usWeightClass = 400
    font['OS/2'].fsSelection = font['OS/2'].fsSelection & ~0x21 | 0x40
    font['head'].macStyle = 0
    out = os.path.join(here, 'shared_menu_' + name + '.ttf')
    font.save(out)
    f = TTFont(out)
    print(os.path.basename(out), os.path.getsize(out), 'bytes,', len(f.getBestCmap()), 'letters, missing', [hex(c) for c in LETTERS if c not in f.getBestCmap()],
          'ascent', f['hhea'].ascent, 'descent', f['hhea'].descent, 'of', f['head'].unitsPerEm)
