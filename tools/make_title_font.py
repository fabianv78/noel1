# SPDX-License-Identifier: MPL-2.0
"""The songs' title font: fm1-base's bold 15-dot face (FONT_B) with the umlauts and the sharp s, which FONT_B does not
have (it stops at "~"). The build runs it (fm1.toml, gen); it uses the platform's font tool and changes nothing there."""
import os
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str((HERE / os.environ.get("FM1_BASE", "../goa1") / "tools").resolve()))
sys.dont_write_bytecode = True
import gen_font  # noqa: E402

gen_font.chr = lambda c: "?" if 127 <= c < 160 else chr(c)      # (control codes: nothing to draw)
gen_font.SIZES = [("TITLE", "BarlowSemiCondensed-Bold.ttf", 15, 1, False, 32, 252)]
gen_font.main(sys.argv[1])
