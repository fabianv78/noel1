#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""NOEL-1's songs: thirty-three public-domain Christmas melodies with their chords, written out here and turned into
noel1/songs.h (python3 noel1/tools/songs.py). Every melody is a traditional tune or was published before 1929;
the chords and the accompaniment are NOEL-1's own simple arrangement.

Notation: a melody is notes "NAME:BEATS" (G4:1.5, F#4:.5, Bb4:1; R a rest; ~ holds the note before), bars between "|". A chord line is
"CHORD:BEATS" (G, Am, D7). The script checks that every bar but the first (a pickup) and the last is full,
and that the chords last exactly as long as the melody."""
import sys
from pathlib import Path

TPB = 12                                   # ticks a beat (a quarter note)
NAMES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
KIND = {"": 0, "m": 1, "7": 2}


def note(tok):
    if tok == "R":
        return 0
    n = NAMES[tok[0]]
    i = 1
    while tok[i] in "#b":
        n += 1 if tok[i] == "#" else -1
        i += 1
    return n + 12 * (int(tok[i:]) + 1)    # C4 = 60


def ticks(b):
    t = float(b) * TPB
    if abs(t - round(t)) > 1e-6:
        raise SystemExit(f"{b} beats: not a whole number of ticks")
    return int(round(t))


def melody(text, meter, title):
    bars = [b.split() for b in text.split("|") if b.strip()]
    out = []
    for i, bar in enumerate(bars):
        bt = 0
        for tok in bar:
            name, beats = tok.split(":")
            t = ticks(beats)
            bt += t
            if name == "~":                    # the note before goes on, across the bar line
                out[-1] = (out[-1][0], out[-1][1] + t)
            else:
                out.append((note(name), t))
        if 0 < i < len(bars) - 1 and bt != meter * TPB:
            raise SystemExit(f"{title}: bar {i + 1} has {bt / TPB} beats, not {meter}: {' '.join(bar)}")
    for p, _ in out:
        if p and not 53 <= p <= 81:
            raise SystemExit(f"{title}: note {p} outside the keys")
    return out


def chords(text):
    out = []
    for tok in text.replace("|", " ").split():
        name, beats = tok.split(":")
        root = name[0]
        rest = name[1:]
        pc = NAMES[root]
        if rest[:1] in ("#", "b"):
            pc += 1 if rest[0] == "#" else -1
            rest = rest[1:]
        out.append((((KIND[rest] << 4) | (pc % 12)), ticks(beats)))
    return out


SONGS = []


def song(title, credit, bpm, meter, mel, chd):
    m = melody(mel, meter, title[0] + " " + title[1])
    c = chords(chd)
    tm, tc = sum(t for _, t in m), sum(t for _, t in c)
    if tm != tc:
        raise SystemExit(f"{title}: melody {tm / TPB} beats, chords {tc / TPB}")
    first = [b for b in mel.split("|") if b.strip()][0]
    pickup = sum(ticks(t.split(":")[1]) for t in first.split())
    if pickup == meter * TPB:
        pickup = 0
    SONGS.append(dict(title=title, credit=credit, bpm=bpm, meter=meter, pickup=pickup, mel=m, chd=c))


# 1 -------------------------------------------------------------------------------------------------------------
JB_V = """D4:1 B4:1 A4:1 G4:1 | D4:3 D4:.5 D4:.5 | D4:1 B4:1 A4:1 G4:1 | E4:4 |
E4:1 C5:1 B4:1 A4:1 | F#4:4 | D5:1 D5:1 C5:1 A4:1 | B4:4 |
D4:1 B4:1 A4:1 G4:1 | D4:4 | D4:1 B4:1 A4:1 G4:1 | E4:3 E4:1 |
E4:1 C5:1 B4:1 A4:1 | D5:1 D5:1 D5:1 D5:1 | E5:1 D5:1 C5:1 A4:1 | G4:2 R:2 |"""
JB_C = """B4:1 B4:1 B4:2 | B4:1 B4:1 B4:2 | B4:1 D5:1 G4:1.5 A4:.5 | B4:4 |
C5:1 C5:1 C5:1.5 C5:.5 | C5:1 B4:1 B4:1 B4:.5 B4:.5 | B4:1 A4:1 A4:1 B4:1 | A4:2 D5:2 |
B4:1 B4:1 B4:2 | B4:1 B4:1 B4:2 | B4:1 D5:1 G4:1.5 A4:.5 | B4:4 |
C5:1 C5:1 C5:1.5 C5:.5 | C5:1 B4:1 B4:1 B4:.5 B4:.5 | D5:1 D5:1 C5:1 A4:1 |"""
JB_VC = "G:4 G:4 G:4 C:4 Am:4 D7:4 D7:4 G:4 G:4 G:4 G:4 C:4 Am:4 D7:4 D7:4 G:4"
JB_CC = "G:4 G:4 G:4 G:4 C:4 G:4 A7:4 D7:4 G:4 G:4 G:4 G:4 C:4 G:4 D7:4"
song(("Jingle Bells", ""), "James Lord Pierpont, 1857", 138, 4,
     JB_V + JB_C + "G4:4 |" + JB_V + JB_C + "G4:4",
     " ".join([JB_VC, JB_CC, "G:4", JB_VC, JB_CC, "G:4"]))

# 2 -------------------------------------------------------------------------------------------------------------
SN = """G4:1.5 A4:.5 G4:1 | E4:3 | G4:1.5 A4:.5 G4:1 | E4:3 | D5:2 D5:1 | B4:3 | C5:2 C5:1 | G4:3 |
A4:2 A4:1 | C5:1.5 B4:.5 A4:1 | G4:1.5 A4:.5 G4:1 | E4:3 | A4:2 A4:1 | C5:1.5 B4:.5 A4:1 | G4:1.5 A4:.5 G4:1 | E4:3 |
D5:2 D5:1 | F5:1.5 D5:.5 B4:1 | C5:3 | E5:3 | C5:1.5 G4:.5 E4:1 | G4:1.5 F4:.5 D4:1 |"""
SN_C = ("C:3 C:3 C:3 C:3 G:3 G:3 C:3 C:3 F:3 F:3 C:3 C:3 F:3 F:3 C:3 C:3 "
        "G:3 G7:3 C:3 C:3 C:3 G7:3")
song(("Silent Night", "Stille Nacht"), "Franz Xaver Gruber, 1818", 92, 3,
     SN + "C4:3 |" + SN + "C4:3",
     " ".join([SN_C, "C:3", SN_C, "C:3"]))

# 3 -------------------------------------------------------------------------------------------------------------
OT_A = "F4:.75 F4:.25 F4:1.5 G4:.5 | A4:.75 A4:.25 A4:1.5 A4:.5 | G4:.5 A4:.5 Bb4:1 E4:1 |"
OT_B = ("C5:.5 A4:.5 D5:1.5 C5:.5 | C5:.75 Bb4:.25 Bb4:1.5 Bb4:.5 | Bb4:.5 G4:.5 C5:1.5 Bb4:.5 | "
        "Bb4:.75 A4:.25 A4:1 R:.5 C4:.5 |")
OT_TO_B = "G4:1 F4:1 R:.5 C5:.5 |"
OT_TO_A = "G4:1 F4:1 R:.5 C4:.5 |"
OT_AC = "F:3 F:3 C7:3"
OT_BC = "F:1 Bb:2 C7:3 Gm:1 C7:2 F:3"
song(("O Tannenbaum", "O Christmas Tree"), "German folk tune, words 1824", 92, 3,
     "C4:.5 |" + OT_A + OT_TO_B + OT_B + OT_A + OT_TO_A + OT_A + OT_TO_B + OT_B + OT_A + "G4:1 F4:2",
     " ".join(["F:.5", OT_AC, "C7:1 F:2", OT_BC, OT_AC, "C7:1 F:2",
               OT_AC, "C7:1 F:2", OT_BC, OT_AC, "C7:1 F:2"]))

# 4 -------------------------------------------------------------------------------------------------------------
WW = """G4:1 G4:.5 A4:.5 G4:.5 F#4:.5 | E4:1 E4:1 E4:1 | A4:1 A4:.5 B4:.5 A4:.5 G4:.5 | F#4:1 D4:1 D4:1 |
B4:1 B4:.5 C5:.5 B4:.5 A4:.5 | G4:1 E4:1 D4:.5 D4:.5 | E4:1 A4:1 F#4:1 | G4:2 D4:1 |
G4:1 G4:1 G4:1 | F#4:2 F#4:1 | G4:1 F#4:1 E4:1 | D4:2 A4:1 | B4:1 A4:1 G4:1 | D5:1 D4:1 D4:.5 D4:.5 |
E4:1 A4:1 F#4:1 |"""
WW_C = "G:3 C:3 A7:3 D:3 B7:3 Em:3 C:1 D7:2 G:3 G:3 D:3 A7:3 D:3 G:3 D:3 C:1 D7:2"
song(("We Wish You a", "Merry Christmas"), "English traditional", 144, 3,
     "D4:1 |" + WW + "G4:2 D4:1 |" + WW + "G4:3",
     " ".join(["D:1", WW_C, "G:3", WW_C, "G:3"]))

# 5 -------------------------------------------------------------------------------------------------------------
DH_A = """C5:1.5 Bb4:.5 A4:1 G4:1 | F4:1 G4:1 A4:1 F4:1 | G4:.5 A4:.5 Bb4:.5 G4:.5 A4:1.5 G4:.5 | F4:1 E4:1 F4:2 |"""
DH = (DH_A + DH_A + """G4:1.5 A4:.5 Bb4:1 G4:1 | A4:1.5 Bb4:.5 C5:1 G4:1 | A4:.5 B4:.5 C5:1 D5:.5 E5:.5 F5:1 |
E5:1 D5:1 C5:2 | C5:1.5 Bb4:.5 A4:1 G4:1 | F4:1 G4:1 A4:1 F4:1 | D5:.5 D5:.5 D5:.5 D5:.5 C5:1.5 Bb4:.5 |""")
DH_AC = "F:4 F:4 C7:2 F:2 C7:2 F:2"
DH_C = " ".join([DH_AC, DH_AC, "C7:4 F:2 C:2 F:2 G7:2 C:4 F:4 F:4 Bb:2 F:2"])
song(("Deck the Halls", ""), "Welsh traditional", 120, 4,
     DH + "A4:1 G4:1 F4:2 |" + DH + "A4:1 G4:1 F4:2",
     " ".join([DH_C, "C7:2 F:2", DH_C, "C7:2 F:2"]))

# 6 -------------------------------------------------------------------------------------------------------------
JW = """D5:2 C#5:1.5 B4:.5 | A4:3 G4:1 | F#4:2 E4:2 | D4:3 A4:1 | B4:3 B4:1 | C#5:3 C#5:1 | D5:3 D5:1 |
D5:1 C#5:1 B4:1 A4:1 | A4:1.5 G4:.5 F#4:1 D5:1 | D5:1 C#5:1 B4:1 A4:1 | A4:1.5 G4:.5 F#4:1 F#4:1 |
F#4:1 F#4:1 F#4:1 F#4:.5 G4:.5 | A4:3 G4:.5 F#4:.5 | E4:1 E4:1 E4:1 E4:.5 F#4:.5 | G4:3 F#4:.5 E4:.5 |
D4:1 D5:2 B4:1 | A4:1.5 G4:.5 F#4:1 G4:1 | F#4:2 E4:2 |"""
JW_C = ("D:4 D:3 G:1 D:2 A7:2 D:4 G:4 A:4 D:4 D:4 D:4 D:4 D:4 D:4 D:4 A7:4 A7:4 "
        "D:3 G:1 D:3 A7:1 D:2 A7:2")
song(("Joy to the World", ""), "arr. Lowell Mason, 1839", 112, 4,
     JW + "D4:4 |" + JW + "D4:4",
     " ".join([JW_C, "D:4", JW_C, "D:4"]))

# 7 -------------------------------------------------------------------------------------------------------------
OC = """G4:2 D4:1 G4:1 | A4:2 D4:2 | B4:1 A4:1 B4:1 C5:1 | B4:2 A4:1 G4:1 | G4:2 F#4:1 E4:1 |
F#4:1 G4:1 A4:1 B4:1 | F#4:2 E4:1.5 D4:.5 | D4:4 |
D5:2 C5:1 B4:1 | C5:2 B4:2 | A4:1 B4:1 G4:1 A4:1 | F#4:1.5 E4:.5 D4:1 G4:1 |
G4:1 F#4:1 G4:1 A4:1 | G4:2 D4:1 B4:1 | B4:1 A4:1 B4:1 C5:1 | B4:2 A4:1 B4:1 |
C5:1 B4:1 A4:1 G4:1 | F#4:2 G4:1 C5:1 | B4:2 A4:1.5 G4:.5 |"""
OC_C = ("G:2 D:1 G:1 D:4 G:2 C:2 G:2 D:1 G:1 Em:3 C:1 D:1 G:1 D:1 G:1 D:2 A7:2 D:4 "
        "G:2 C:1 G:1 Am:2 G:2 D:2 Em:1 D:1 D:3 G:1 "
        "G:1 D:1 G:1 D:1 G:2 D:1 G:1 G:1 D:1 G:1 C:1 G:2 D:1 G:1 "
        "C:1 G:1 D:1 Em:1 D:2 G:1 C:1 G:2 D:2")
song(("O Come, All", "Ye Faithful"), "John Francis Wade, c. 1751", 100, 4,
     "G4:1 |" + OC + "G4:3 G4:1 |" + OC + "G4:4",
     " ".join(["G:1", OC_C, "G:4", OC_C, "G:4"]))

# 8 -------------------------------------------------------------------------------------------------------------
HH = """D4:1 G4:1 G4:1.5 F#4:.5 | G4:1 B4:1 B4:1 A4:1 | D5:1 D5:1 D5:1.5 C5:.5 | B4:1 A4:1 B4:2 |
D4:1 G4:1 G4:1.5 F#4:.5 | G4:1 B4:1 B4:1 A4:1 | D5:1 A4:1 A4:1.5 F#4:.5 | F#4:1 E4:1 D4:2 |
D5:1 D5:1 D5:1 G4:1 | C5:1 B4:1 B4:1 A4:1 | D5:1 D5:1 D5:1 G4:1 | C5:1 B4:1 B4:1 A4:1 |
E5:1 E5:1 E5:1 D5:1 | C5:1 B4:1 C5:2 | A4:1 B4:.5 C5:.5 D5:1.5 G4:.5 | G4:1 A4:1 B4:2 |
E5:1 E5:1 E5:1 D5:1 | C5:1 B4:1 C5:2 | A4:1 B4:.5 C5:.5 D5:1.5 G4:.5 |"""
HH_C = ("G:4 G:3 D:1 G:4 G:1 D:1 G:2 G:4 G:3 D:1 D:4 D:1 A7:1 D:2 "
        "G:4 C:1 G:2 D:1 G:4 C:1 G:2 D:1 C:3 G:1 C:1 G:1 C:2 D7:2 G:2 G:1 D:1 G:2 "
        "C:3 G:1 C:1 G:1 C:2 D7:2 G:2")
song(("Hark! The Herald", "Angels Sing"), "Felix Mendelssohn, 1840", 108, 4,
     HH + "G4:1 A4:1 G4:2 |" + HH + "G4:1 A4:1 G4:2",
     " ".join([HH_C, "G:1 D7:1 G:2", HH_C, "G:1 D7:1 G:2"]))

# 9 -------------------------------------------------------------------------------------------------------------
GK_A = "G4:1 G4:1 G4:1 A4:1 | G4:1 G4:1 D4:2 | E4:1 D4:1 E4:1 F#4:1 | G4:2 G4:2 |"
GK = (GK_A + GK_A + """D5:1 C5:1 B4:1 A4:1 | B4:1 A4:1 G4:2 | E4:1 D4:1 E4:1 F#4:1 | G4:2 G4:2 |
D4:1 D4:1 E4:1 F#4:1 | G4:1 G4:1 A4:2 | D5:1 C5:1 B4:1 A4:1 | G4:2 C5:2 |""")
GK_AC = "G:4 G:2 D:2 C:2 D:2 G:4"
GK_C = " ".join([GK_AC, GK_AC, "G:2 D:2 G:1 D:1 G:2 C:2 D:2 G:4 G:2 D:2 G:2 D:2 G:2 D:2 G:2 C:2"])
song(("Good King", "Wenceslas"), "Piae Cantiones, 1582", 116, 4,
     GK + "G4:4 |" + GK + "G4:4",
     " ".join([GK_C, "G:4", GK_C, "G:4"]))

# 10 ------------------------------------------------------------------------------------------------------------
MK = """C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:1 F4:1 E4:1 E4:1 | D4:1 D4:1 C4:2 |
G4:1 G4:1 F4:1 F4:1 | E4:1 E4:1 D4:2 | G4:1 G4:1 F4:1 F4:1 | E4:1 E4:1 D4:2 |
C4:1 C4:1 G4:1 G4:1 | A4:1 A4:1 G4:2 | F4:1 F4:1 E4:1 E4:1 | D4:1 D4:1 C4:2 |"""
MK_C = "C:4 F:2 C:2 F:2 C:2 G7:2 C:2 C:2 F:2 C:2 G7:2 C:2 F:2 C:2 G7:2 C:4 F:2 C:2 F:2 C:2 G7:2 C:2"
song(("Morgen kommt der", "Weihnachtsmann"), "French folk tune, 1761", 112, 4,
     MK + MK + "C4:4",
     " ".join([MK_C, MK_C, "C:4"]))


# 11 ------------------------------------------------------------------------------------------------------------
FN_A = """D4:1.5 E4:.5 F#4:.5 G4:.5 | A4:2 B4:.5 C#5:.5 | D5:1 C#5:1 B4:1 | A4:2 B4:.5 C#5:.5 |
D5:1 C#5:1 B4:1 | A4:1 B4:1 C#5:1 | D5:1 A4:1 G4:1 | F#4:2 F#4:.5 E4:.5 |"""
FN = FN_A + FN_A + """D4:1.5 E4:.5 F#4:.5 G4:.5 | A4:2 D5:.5 C#5:.5 | B4:2 B4:1 | A4:3 |
D5:1 C#5:1 B4:1 | A4:1 B4:1 C#5:1 | D5:1 A4:1 G4:1 |"""
FN_AC = "D:3 D:3 D:1 A:1 G:1 D:3 D:1 A:1 G:1 D:1 G:1 A:1 D:2 A7:1 D:3"
FN_C = " ".join([FN_AC, FN_AC, "D:3 D:3 G:3 D:3 D:1 A:1 G:1 D:1 G:1 A:1 D:2 A7:1"])
song(("The First Noel", ""), "English traditional", 100, 3,
     "F#4:.5 E4:.5 |" + FN + "F#4:2 F#4:.5 E4:.5 |" + FN + "F#4:3",
     " ".join(["D:1", FN_C, "D:3", FN_C, "D:3"]))

# 12 ------------------------------------------------------------------------------------------------------------
GR_A = "E4:1 B4:1 B4:1 A4:1 | G4:1 F#4:1 E4:1 D4:1 | E4:1 F#4:1 G4:1 A4:1 |"
GR = (GR_A + "B4:3 E4:1 |" + GR_A + """B4:3 B4:1 | C5:1 A4:1 B4:1 C5:1 | D5:1 E5:1 B4:1 A4:1 |
G4:1 E4:1 F#4:1 G4:1 | A4:2 G4:1 A4:1 | B4:2 C5:1 B4:1 | B4:1 A4:1 G4:1 F#4:1 | E4:2 G4:.5 F#4:.5 E4:1 |
A4:2 G4:1 A4:1 | B4:1 C5:1 D5:1 E5:1 | B4:1 A4:1 G4:1 F#4:1 |""")
GR_AC = "Em:4 Em:3 D:1 C:2 Am:2"
GR_C = " ".join([GR_AC, "B7:3 Em:1", GR_AC, "B7:4 Am:4 G:4 Em:4 D:4 G:4 Em:2 B7:2 Em:4 D:4 G:4 Em:2 B7:2"])
song(("God Rest Ye Merry", "Gentlemen"), "English traditional", 138, 4,
     "E4:1 |" + GR + "E4:3 E4:1 |" + GR + "E4:4",
     " ".join(["Em:1", GR_C, "Em:4", GR_C, "Em:4"]))

# 13 ------------------------------------------------------------------------------------------------------------
AM_A = "C5:1.5 Bb4:.5 A4:1 | A4:1.5 G4:.5 F4:1 | F4:1 E4:1 D4:1 | C4:2 C4:1 |"
AM = (AM_A + "C4:1.5 D4:.5 C4:1 | C4:1 G4:1 E4:1 | D4:1 C4:1 F4:1 | A4:2 C5:1 |" + AM_A +
      "Bb4:1.5 A4:.5 G4:1 | A4:1 G4:1 F4:1 | G4:1 D4:1 E4:1 |")
AM_AC = "F:3 F:3 Bb:3 F:3"
AM_C = " ".join([AM_AC, "C7:3 C7:3 C7:2 F:1 F:3", AM_AC, "C7:3 F:3 Gm:2 C7:1"])
song(("Away in a Manger", ""), "James R. Murray, 1887", 96, 3,
     "C5:1 |" + AM + "F4:2 C5:1 |" + AM + "F4:3",
     " ".join(["F:1", AM_C, "F:3", AM_C, "F:3"]))

# 14 ------------------------------------------------------------------------------------------------------------
WC_A = "G4:2 A4:1 | B4:1.5 C#5:.5 B4:1 | A4:2 F#4:1 | D4:1.5 E4:.5 F#4:1 |"
WC_B = "D5:3 | D5:1.5 C#5:.5 B4:1 | A4:2 F#4:1 | D4:1.5 E4:.5 F#4:1 |"
WC_H = "G4:2 E4:1 | E4:1.5 D#4:.5 E4:1 | F#4:2 D#4:1 |"
WC_E = "G4:1.5 F#4:.5 E4:1 | D#4:1.5 C#4:.5 D#4:1 | E4:3 |"
WC = WC_A + WC_H + "B3:2 E4:1 |" + WC_A + WC_E + "E4:3 |" + WC_B + WC_H + "B3:3 |" + WC_B + WC_E
WC_AC, WC_BC = "Em:3 Em:3 D:3 D:3", "G:3 G:3 D:3 D:3"
WC_HC, WC_EC = "Em:3 Em:3 B7:3 B7:3", "Em:3 B7:3 Em:3"
WC_C = " ".join([WC_AC, WC_HC, WC_AC, WC_EC, "Em:3", WC_BC, WC_HC, WC_BC, WC_EC])
song(("What Child Is This", "Greensleeves"), "English, 16th century", 126, 3,
     "E4:1 |" + WC + "E4:2 E4:1 |" + WC + "E4:3",
     " ".join(["Em:1", WC_C, "Em:3", WC_C, "Em:3"]))

# 15 ------------------------------------------------------------------------------------------------------------
AH_A = "A4:1 A4:1 A4:1 C5:1 | C5:1.5 Bb4:.5 A4:2 | A4:1 G4:1 A4:1 C5:1 | A4:1.5 G4:.5 F4:2 |"
AH_G = """C5:2 D5:.5 C5:.5 Bb4:.5 A4:.5 | Bb4:2 C5:.5 Bb4:.5 A4:.5 G4:.5 | A4:2 Bb4:.5 A4:.5 G4:.5 F4:.5 |
G4:1.5 C4:.5 C4:2 | F4:1 G4:1 A4:1 Bb4:1 | A4:2 G4:2 |"""
AH = AH_A + AH_A + AH_G + AH_G
AH_AC = "F:4 C7:2 F:2 F:1 C7:1 F:2 F:1 C7:1 F:2"
AH_GC = "F:4 Gm:4 F:4 C:4 F:1 C7:1 F:1 Bb:1 F:2 C7:2"
AH_C = " ".join([AH_AC, AH_AC, AH_GC, AH_GC])
song(("Angels We Have", "Heard on High"), "French traditional", 116, 4,
     AH + "F4:4 |" + AH + "F4:4",
     " ".join([AH_C, "F:4", AH_C, "F:4"]))

# 16 ------------------------------------------------------------------------------------------------------------
JN_A = """B4:1 B4:1 B4:1 B4:1 | A4:1 A4:1 A4:2 | G4:1 G4:1 G4:1 G4:1 | B4:4 |
E4:1 E4:1 E4:1 E4:1 | D4:1 D4:1 G4:2 | A4:1 G4:1 A4:1 B4:1 |"""
JN = JN_A + "A4:4 |" + JN_A
JN_AC = "G:4 D:4 Em:4 Bm:4 C:4 G:4"
JN_C = " ".join([JN_AC, "Am:4 D7:4", JN_AC, "D7:4"])
song(("Jolly Old", "Saint Nicholas"), "American, 19th century", 132, 4,
     JN + "G4:4 |" + JN + "G4:4",
     " ".join([JN_C, "G:4", JN_C, "G:4"]))

# 17 ------------------------------------------------------------------------------------------------------------
TK_A = "B4:2 A4:1 | G4:2 E4:1 | F#4:1 G4:1 F#4:1 | E4:3 |"
TK_S = "G4:2 G4:1 | G4:2 D4:1 | G4:2 E4:1 |"
TK = (TK_A + TK_A + """G4:2 G4:1 | A4:2 A4:1 | B4:2 B4:1 | D5:1 C5:1 B4:1 | A4:1 B4:1 A4:1 | G4:2 F#4:1 |
E4:3 | F#4:3 |""" + TK_S + "G4:3 |" + TK_S + "G4:3 | G4:2 G4:1 | A4:2 B4:1 | C5:2 B4:1 | A4:2 B4:1 |" + TK_S)
TK_AC, TK_SC = "Em:3 Em:3 B7:3 Em:3", "G:3 G:3 C:3"
TK_C = " ".join([TK_AC, TK_AC, "G:3 D:3 G:3 G:3 Am:3 Em:2 B7:1 Em:3 D7:3", TK_SC, "G:3", TK_SC,
                 "G:3 Em:3 D:3 C:3 D:3", TK_SC])
song(("We Three Kings", ""), "John H. Hopkins Jr., 1857", 138, 3,
     TK + "G4:3 |" + TK + "G4:3",
     " ".join([TK_C, "G:3", TK_C, "G:3"]))

# 18 ------------------------------------------------------------------------------------------------------------
IK_A = "G4:2 E4:1 G4:1 | G4:2 E4:1 G4:1 | F4:2 D4:1 F4:1 |"
IK = (IK_A + "E4:3 G4:1 |" + IK_A + """E4:3 E4:1 | D4:2 D4:1 D4:1 | F4:2 F4:1 F4:1 | E4:2 E4:1 E4:1 |
A4:3 A4:1 | G4:2 G4:1 G4:1 | C5:2 G4:1 E4:1 | G4:2 F4:1 D4:1 |""")
IK_C = "C:4 C:4 G7:4 C:4 C:4 C:4 G7:4 C:4 G:4 G7:4 C:4 F:4 C:4 C:4 G7:4"
song(("Ihr Kinderlein,", "kommet"), "J. A. P. Schulz, 1794", 160, 4,
     "G4:1 |" + IK + "C4:3 G4:1 |" + IK + "C4:4",
     " ".join(["C:1", IK_C, "C:4", IK_C, "C:4"]))

# 19 ------------------------------------------------------------------------------------------------------------
DD_A = "G4:1 G4:1 A4:.5 G4:.5 F#4:.5 E4:.5 | D4:3 D4:1 | E4:1 G4:1 G4:1 F#4:1 | G4:2 G4:2 |"
DD_G = """D5:1.5 C5:.5 B4:.5 C5:.5 D5:.5 B4:.5 | C5:1.5 B4:.5 A4:.5 B4:.5 C5:.5 A4:.5 |
B4:1.5 A4:.5 G4:.5 A4:.5 B4:.5 G4:.5 | A4:1.5 G4:.5 F#4:.5 G4:.5 A4:.5 F#4:.5 |
G4:1.5 F#4:.5 E4:.5 F#4:.5 G4:.5 E4:.5 | F#4:1.5 E4:.5 D4:1 D4:1 | E4:1 G4:1 G4:1 F#4:1 |"""
DD = DD_A + DD_A + DD_G + "G4:2 G4:2 |" + DD_G
DD_AC = "G:2 D:2 G:4 C:1 G:2 D7:1 G:4"
DD_GC = "G:4 Am:4 G:4 D:4 Em:4 D:4 C:1 G:2 D7:1"
DD_C = " ".join([DD_AC, DD_AC, DD_GC, "G:4", DD_GC])
song(("Ding Dong!", "Merrily on High"), "Thoinot Arbeau, 1589", 144, 4,
     DD + "G4:2 G4:2 |" + DD + "G4:2 G4:2",
     " ".join([DD_C, "G:4", DD_C, "G:4"]))

# 20 ------------------------------------------------------------------------------------------------------------
AL_V = "C5:1.5 A4:.5 A4:1 F4:1 | G4:1.5 F4:.5 G4:1 A4:1 | F4:1.5 D4:.5 D4:1 C4:1 |"
AL = ("F4:1.5 E4:.5 F4:1 A4:1 | G4:1.5 F4:.5 G4:1 A4:1 | F4:1.5 F4:.5 A4:1 C5:1 | D5:3 D5:1 |" + AL_V +
      "F4:3 D5:1 | C5:1.5 A4:.5 A4:1 F4:1 | G4:1.5 F4:.5 G4:1 D5:1 | C5:1.5 A4:.5 A4:1 C5:1 | D5:3 D5:1 |" + AL_V)
AL_VC = "F:4 C7:4 Bb:2 C7:2"
AL_C = " ".join(["F:4 C7:4 F:4 Bb:4", AL_VC, "F:4 F:4 C7:4 F:4 Bb:4", AL_VC])
song(("Auld Lang Syne", ""), "Scottish traditional", 104, 4,
     "C4:1 |" + AL + "F4:3 C4:1 |" + AL + "F4:4",
     " ".join(["F:1", AL_C, "F:4", AL_C, "F:4"]))

# 21 ------------------------------------------------------------------------------------------------------------
# From here on: the German carols, with German titles. 21, 28 are in 6/8, written as an eighth a beat, two bars of three.
# Five have the tune of a song above (10, 15, 3, 18 and 2).
SG_W = "G4:1.5 G4:.5 G4:1 | A4:1 A4:1 A4:1 | C5:1.5 Bb4:.5 G4:1 | A4:3 |"
SG = ("""A4:1.5 A4:.5 A4:1 | A4:1 G4:1 A4:1 | C5:3 | G4:3 | G4:1.5 G4:.5 G4:1 | G4:1 F4:1 G4:1 | A4:3 | ~:2 R:1 |
C5:1.5 C5:.5 C5:1 | C5:1 A4:1 F4:1 | F5:3 | D5:3 | C5:1.5 D5:.5 C5:1 | C5:1 Bb4:1 G4:1 | F4:3 | ~:2 R:1 |""" +
      SG_W + SG_W + """C5:1.5 Bb4:.5 A4:1 | A4:1 G4:1 F4:1 | F5:3 | D5:3 | C5:1.5 D5:.5 C5:1 | C5:1 Bb4:1 G4:1 |""")
SG_WC = "C:3 F:3 Gm:2 C7:1 F:3"
SG_C = " ".join(["F:6 C:6 C:6 F:6 F:3 F7:3 Bb:6 F:3 C7:3 F:6", SG_WC, SG_WC, "F:3 F7:3 Bb:6 F:3 C7:3"])
song(("Süßer die Glocken", "nie klingen"), "Volksweise, 1826", 138, 3,
     SG + "F4:3 | ~:2 R:1 |" + SG + "F4:3 | ~:3",
     " ".join([SG_C, "F:6", SG_C, "F:6"]))

# 22 ------------------------------------------------------------------------------------------------------------
OF = """A4:2 B4:2 | A4:1.5 G4:.5 F#4:1 G4:1 | A4:2 B4:2 | A4:1.5 G4:.5 F#4:1 G4:1 | A4:2 A4:2 | B4:2 C#5:1 D5:1 |
C#5:2 B4:2 | A4:4 | E4:1.5 F#4:.5 E4:1 F#4:1 | G4:1.5 A4:.5 G4:2 | F#4:1.5 G4:.5 F#4:1 G4:1 | A4:1.5 B4:.5 A4:2 |
D5:1 C#5:1 B4:1 A4:1 | D5:1 B4:1 A4:1 G4:1 | F#4:2 E4:2 |"""
OF_C = "D:2 G:2 D:4 D:2 G:2 D:4 D:4 G:2 A:1 D:1 A:2 E:2 A:4 A:4 A7:4 D:4 D:4 Bm:4 G:2 A:2 D:2 A7:2"
song(("O du fröhliche", ""), "Volksweise, Sizilien", 104, 4,
     OF + "D4:4 |" + OF + "D4:4",
     " ".join([OF_C, "D:4", OF_C, "D:4"]))

# 23 ------------------------------------------------------------------------------------------------------------
# (the German words' rhythm: "Ga-ben" is two long notes)
MD = MK.replace("D4:1 D4:1 C4:2", "D4:2 C4:2")
song(("Morgen kommt der", "Weihnachtsmann"), "Volksweise, Frankreich", 112, 4,
     MD + MD + "C4:4",
     " ".join([MK_C, MK_C, "C:4"]))

# 24 ------------------------------------------------------------------------------------------------------------
song(("Gloria", "Heil'ge Nacht"), "Volksweise, Frankreich", 116, 4,
     AH + "F4:4 |" + AH + "F4:4",
     " ".join([AH_C, "F:4", AH_C, "F:4"]))

# 25 ------------------------------------------------------------------------------------------------------------
song(("O Tannenbaum", ""), "Volksweise, 16. Jh.", 92, 3,
     "C4:.5 |" + OT_A + OT_TO_B + OT_B + OT_A + OT_TO_A + OT_A + OT_TO_B + OT_B + OT_A + "G4:1 F4:2",
     " ".join(["F:.5", OT_AC, "C7:1 F:2", OT_BC, OT_AC, "C7:1 F:2",
               OT_AC, "C7:1 F:2", OT_BC, OT_AC, "C7:1 F:2"]))

# 26 ------------------------------------------------------------------------------------------------------------
song(("Ihr Kinderlein", "kommet"), "J. A. P. Schulz, 1794", 160, 4,
     "G4:1 |" + IK + "C4:3 G4:1 |" + IK + "C4:4",
     " ".join(["C:1", IK_C, "C:4", IK_C, "C:4"]))

# 27 ------------------------------------------------------------------------------------------------------------
KG_A = "C5:2 A4:1 Bb4:1 | C5:.5 D5:.5 C5:.5 D5:.5 C5:2 | Bb4:2 G4:1 C5:1 | A4:4 |"
KG = KG_A + """G4:1 G4:1 A4:1 F4:1 | A4:2 G4:2 | Bb4:1 Bb4:1 C5:1 G4:1 | Bb4:2 A4:2 |
G4:1 G4:1 A4:1 B4:1 | C5:2 G4:2 | A4:1 D5:1 C5:1 B4:1 | D5:2 C5:2 |"""
KG_AC = "F:4 F:4 C7:4 F:4"
KG_C = " ".join([KG_AC, "C7:2 F:2 F:2 C7:2 C7:4 C7:2 F:2 G7:4 C:4 Dm:2 G7:2 G7:2 C7:2", KG_AC])
song(("Kling, Glöckchen,", "kling"), "Benedikt Widmann, 1884", 132, 4,
     KG + KG_A + KG + KG_A,
     " ".join([KG_C, KG_C]))

# 28 ------------------------------------------------------------------------------------------------------------
LR = """A4:2 A4:1 | G4:1 A4:1 G4:1 | F4:3 | ~:2 R:1 | F4:2 D4:1 | F4:1 E4:1 D4:1 | C4:3 | ~:2 R:1 |
G4:1 F#4:1 G4:1 | Bb4:1 A4:1 G4:1 | F4:3 | ~:2 R:1 | G4:1.5 D4:.5 D4:1 | E4:1 D4:1 E4:1 |"""
LR_C = "F:3 C:3 F:6 Bb:6 F:6 C:3 C7:3 Dm:6 Gm:3 C7:3"
song(("Leise rieselt", "der Schnee"), "Eduard Ebel", 126, 3,
     LR + "F4:3 | ~:2 R:1 |" + LR + "F4:3 | ~:3",
     " ".join([LR_C, "F:6", LR_C, "F:6"]))

# 29 ------------------------------------------------------------------------------------------------------------
AW = """G4:1 E4:.5 G4:.5 C5:.5 A4:.5 | G4:1 E4:.5 G4:.5 A4:.5 G4:.5 | F4:1 D4:1 G4:.5 G4:.5 | E4:1 R:.5 E4:.5 E4:.5 G4:.5 |
F4:1 D4:.5 F4:.5 F4:.5 A4:.5 | G4:1 E4:.5 E4:.5 E4:.5 G4:.5 | F4:1 D4:1 G4:.5 G4:.5 |"""
AW_C = "C:2 F:1 C:3 Dm:2 G7:1 C:3 F:2 G7:1 C:3 Dm:2 G7:1"
AW_P = "C4:.5 C4:.5 E4:.5 |"
song(("Am Weihnachtsbaum", "die Lichter brennen"), "Volksweise, 19. Jh.", 88, 3,
     AW_P + AW + ("E4:1 R:.5 " + AW_P + AW) * 3 + "E4:3",
     " ".join(["C:1.5"] + [AW_C, "C:3"] * 4))

# 30 ------------------------------------------------------------------------------------------------------------
AJ = """A4:1.5 B4:.5 A4:1 G4:1 | F#4:2 E4:2 | D4:1 E4:.5 F#4:.5 G4:1 F#4:1 | E4:3 R:1 |
F#4:1 A4:1 B4:1 A4:1 | D5:2 C#5:1 B4:1 | A4:1 G4:.5 F#4:.5 G4:1 A4:1 |"""
AJ_C = "D:3 A7:1 D:2 A:2 D:2 A7:1 D:1 A:4 D:2 G:1 D:1 G:2 A7:2 D:2 A7:2"
song(("Alle Jahre wieder", ""), "Friedrich Silcher", 104, 4,
     (AJ + "F#4:3 R:1 |") * 2 + AJ + "F#4:4",
     " ".join([AJ_C, "D:4"] * 3))

# 31 ------------------------------------------------------------------------------------------------------------
VH = """B4:1 A4:1 B4:1 G4:1 | A4:1 B4:1 C5:1 R:.5 C5:.5 | C5:1 G4:1 G4:1 E4:1 | G4:1 F4:1 E4:1 R:.5 E4:.5 |
A4:1 A4:1 G4:1 B4:1 | C5:1 A4:1 G4:1 R:.5 C5:.5 | B4:1 A4:1 G4:1 G4:1 |"""
VH_C = "G:1 D:1 G:1 C:1 F:1 G:1 C:2 Am:1 Em:1 G:1 C:1 G:1 Dm:1 Am:2 Am:1 F:1 G:2 Am:1 D:1 G:2 Em:1 F:1 C:1 G:1"
song(("Vom Himmel hoch,", "da komm ich her"), "Martin Luther, 1539", 96, 4,
     "C5:.5 |" + (VH + "F4:.5 E4:.5 D4:1 C4:1 R:.5 C5:.5 |") * 2 + VH + "F4:.5 E4:.5 D4:1 C4:2",
     " ".join(["C:.5"] + [VH_C, "Am:1 G:1 C:2"] * 3))

# 32 ------------------------------------------------------------------------------------------------------------
ER_A = "C5:1 C5:1 D5:1 C5:1 | C5:2 A4:2 | Bb4:2 A4:1 G4:1 | ~:1 F4:2 E4:1 |"
ER = ER_A + "F4:2 C5:2 |" + ER_A + "F4:2 R:1 A4:1 | G4:1 E4:1 F4:1 D4:1 | C4:2 R:1 C5:1 |" + ER_A
ER_AC = "F:2 Bb:1 F:1 C:2 Dm:2 Bb:2 F:1 C:1 Gm:1 Dm:1 F:1 C:1"
ER_C = " ".join([ER_AC, "F:4", ER_AC, "F:4 Gm:1 Am:1 F:1 G:1 C:4", ER_AC])
song(("Es ist ein Ros'", "entsprungen"), "Volksweise, 1599", 104, 4,
     "C5:2 |" + ER + "F4:2 C5:2 |" + ER + "F4:4",
     " ".join(["F:2", ER_C, "F:4", ER_C, "F:4"]))

# 33 ------------------------------------------------------------------------------------------------------------
song(("Stille Nacht,", "heilige Nacht"), "Franz Xaver Gruber, 1818", 92, 3,
     SN + "C4:3 |" + SN + "C4:3",
     " ".join([SN_C, "C:3", SN_C, "C:3"]))


def cstr(s):
    """A C string, a byte a character (Latin-1, as tools/make_title_font.py's font has them)."""
    s = s.replace("\\", "\\\\").replace('"', '\\"')
    return '"' + "".join(c if ord(c) < 127 else f"\\{ord(c):03o}" for c in s) + '"'


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "songs.h"
    L = ["/* SPDX-License-Identifier: MPL-2.0 */",
         "/* NOEL-1's songs: generated by noel1/tools/songs.py (edit that, not this). Public-domain melodies; the chords",
         " * are NOEL-1's own simple arrangement. */",
         "#pragma once", "#include <stdint.h>", "",
         f"#define SONG_TPB {TPB}u", f"#define NSONGS {len(SONGS)}u", "",
         "typedef struct { uint8_t note, dur; } song_ev_t;          /* note 0: a rest; dur in ticks */",
         "typedef struct {",
         "    const char *title, *title2, *credit;",
         "    uint8_t bpm, meter, pickup;                         /* beats a bar; the pickup's ticks (0: none) */",
         "    uint16_t nmel, nchd;",
         "    const song_ev_t *mel, *chd;                         /* chd: note = kind << 4 | root (0 major, 1 minor, 2 7th) */",
         "    uint32_t ticks;",
         "} song_t;", ""]
    for i, s in enumerate(SONGS):
        L.append(f"static const song_ev_t SONG{i}_MEL[] = {{")
        L.append("    " + ", ".join(f"{{{p}, {t}}}" for p, t in s["mel"]) + "};")
        L.append(f"static const song_ev_t SONG{i}_CHD[] = {{")
        L.append("    " + ", ".join(f"{{{p}, {t}}}" for p, t in s["chd"]) + "};")
    L.append("")
    L.append("static const song_t SONGS[NSONGS] = {")
    for i, s in enumerate(SONGS):
        total = sum(t for _, t in s["mel"])
        L.append(f"    {{{cstr(s['title'][0])}, {cstr(s['title'][1])}, {cstr(s['credit'])}, {s['bpm']}, {s['meter']}, "
                 f"{s['pickup']}, {len(s['mel'])}, {len(s['chd'])}, SONG{i}_MEL, SONG{i}_CHD, {total}u}},")
    L.append("};")
    out.write_text("\n".join(L) + "\n")
    for s in SONGS:
        total = sum(t for _, t in s["mel"]) / TPB
        print(f"{s['title'][0]:18} {s['title'][1]:16} {len(s['mel']):4} notes  {total:5.0f} beats  "
              f"{total * 60 / s['bpm']:5.0f} s")


if __name__ == "__main__":
    main()
