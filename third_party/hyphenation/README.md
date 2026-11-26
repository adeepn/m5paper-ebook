# Russian and US-English hyphenation data

Source repository: <https://github.com/hyphenation/tex-hyphen>

Upstream commit: `5684c0f51c0b81133db2efbe60a408b4155a3ff5`

The `.pat.txt` and `.hyp.txt` files are unmodified copies from
`hyph-utf8/tex/generic/hyph-utf8/patterns/txt/`. The corresponding `.tex`
files are unmodified copies from `hyph-utf8/tex/generic/hyph-utf8/patterns/tex/`
and supply the hyphenation minimums and licensing metadata. Every source URL
below starts with:

```text
https://raw.githubusercontent.com/hyphenation/tex-hyphen/5684c0f51c0b81133db2efbe60a408b4155a3ff5/
```

| File | Path below the source URL prefix | SHA256 |
| --- | --- | --- |
| `hyph-ru.pat.txt` | `hyph-utf8/tex/generic/hyph-utf8/patterns/txt/hyph-ru.pat.txt` | `12fa91c83d56ffefa589cf022d9f24ec5a5f4035b4c09484cf4270128c2c162a` |
| `hyph-ru.hyp.txt` | `hyph-utf8/tex/generic/hyph-utf8/patterns/txt/hyph-ru.hyp.txt` | `11b1c36c26bab4770505c2331eb85fb3e13f0c0841a7fa80142aee3be332facb` |
| `hyph-ru.tex` | `hyph-utf8/tex/generic/hyph-utf8/patterns/tex/hyph-ru.tex` | `ce988fcc66e5e29d7474df5ab5b489d3f52a50ebccf570997f992d84221b922a` |
| `hyph-en-us.pat.txt` | `hyph-utf8/tex/generic/hyph-utf8/patterns/txt/hyph-en-us.pat.txt` | `0f57318b878b132547ae92db39a6e1d1cf2a05d9008874955d6ecb910007a463` |
| `hyph-en-us.hyp.txt` | `hyph-utf8/tex/generic/hyph-utf8/patterns/txt/hyph-en-us.hyp.txt` | `5e785c27e151f878c312991d937b5582615b77737ab30bac413d5967d6aa21da` |
| `hyph-en-us.tex` | `hyph-utf8/tex/generic/hyph-utf8/patterns/tex/hyph-en-us.tex` | `f4ffcd96c5cbc886bdad23f95dcae8edc3cd3620eae62f7946eceda97c4e68f8` |
| `LPPL-1.2.txt` | <https://www.latex-project.org/lppl/lppl-1-2.txt> | `62046a75f3ff47f8917e1cf690090b1ea020714937dce4247e715ed83a7f0aa8` |

## License notices

### Russian files

`hyph-ru.pat.txt`, `hyph-ru.hyp.txt`, and `hyph-ru.tex` carry the following
metadata in `hyph-ru.tex`:

```text
title: Hyphenation patterns for Russian
copyright: Copyright (C) 1999-2003 Alexander I. Lebedev
notice:
    This file is part of the hyph-utf8 package.
    See http://www.hyphenation.org/tex for more information.
licence:
    name: LPPL
    version: 1.2
    or_later: true
    url: https://latex-project.org/lppl/
```

The complete LPPL 1.2 license text is vendored verbatim in `LPPL-1.2.txt`;
the upstream declaration also permits any later version. The Russian metadata
specifies `lefthyphenmin=2` and `righthyphenmin=2` under
`hyphenmins.typesetting`.

### US-English files

`hyph-en-us.pat.txt`, `hyph-en-us.hyp.txt`, and `hyph-en-us.tex` carry the
following copyright and license text in `hyph-en-us.tex`:

```text
copyright: Copyright (C) 1990, 2004, 2005 Gerard D.C. Kuiken
This file is part of the hyph-utf8 package.
See http://www.hyphenation.org/tex for more information.

Copying and distribution of this file, with or without modification,
are permitted in any medium without royalty provided the copyright
notice and this notice are preserved.
```

The US-English metadata specifies `lefthyphenmin=2` and `righthyphenmin=3`
under `hyphenmins.typesetting`.

## Generated firmware table

Run `python3 tools/generate_hyphenation.py` after updating the vendored files.
The generator verifies all six upstream SHA256 hashes, reads the minimums from
the `.tex` metadata, and writes `src/book/hyphenation_data.cpp`. Use `--check`
to verify that the committed generated source is current. Pattern keys,
weights, and exceptions are sorted read-only byte records; runtime lookup does
not allocate heap memory.
