# Portable Chinese PDF fallback fonts

Derived from Noto Sans SC and Noto Serif SC variable TrueType fonts, from the
official notofonts/noto-cjk repository, commit
`f8d157532fbfaeda587e826d4cd5b21a49186f7c`.

- https://github.com/notofonts/noto-cjk/blob/f8d157532fbfaeda587e826d4cd5b21a49186f7c/Sans/Variable/TTF/Subset/NotoSansSC-VF.ttf
- https://github.com/notofonts/noto-cjk/blob/f8d157532fbfaeda587e826d4cd5b21a49186f7c/Serif/Variable/TTF/Subset/NotoSerifSC-VF.ttf

Both fonts are instantiated at regular weight 400 using fontTools 4.60.1,
without glyph subsetting, and renamed PDFBoardCJKSans / PDFBoardCJKSerif.
This avoids the variable sources' default thin weights (100 / 200) and avoids
requiring variable-font support in consumers. These are PDFBoard derivatives,
not an official Noto release. Reproduction: scripts/prepare-cjk-fonts.py.

Each family's original OFL-1.1 text is included alongside the fonts. Original
copyright notices remain inside the font metadata and COPYRIGHT.txt. No font
is installed into Windows. Source and derived SHA256, byte sizes, and character
coverage counts are recorded in manifest.json. The source commit above is the
source entry for the upstream fonts; the script is the complete modification.

The SC distributions provide Chinese fallback; they do not promise every rare
character or the appearance of the original Song/Kai/FangSong font. Poppler's
embedded-font and exact system-font matching remain in place. Only absent
Windows CID defaults (SimSun, MingLiU, ArialUnicode) are supplied by this package.
