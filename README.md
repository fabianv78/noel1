# NOEL-1

Thirty-three Christmas carols for the M-VAVE FM-1: melody and accompaniment, five sounds, and the melody lights up on the
keys so you can play along. Snow falls on the screen while it plays. Built on
[fm1-base](https://github.com/charlesvestal/fm1-base) (Charles Vestal), on
[felucca-bsp](https://github.com/hugelton/felucca-bsp) (Leo Kuroshita). Made with help from Claude.

![NOEL-1 playing Jingle Bells](docs/screen.png)

## The songs

| # | Song | Melody |
| --- | --- | --- |
| 1 | Jingle Bells | James Lord Pierpont, 1857 |
| 2 | Silent Night / Stille Nacht | Franz Xaver Gruber, 1818 |
| 3 | O Tannenbaum / O Christmas Tree | German folk tune (words 1824) |
| 4 | We Wish You a Merry Christmas | English traditional |
| 5 | Deck the Halls | Welsh traditional |
| 6 | Joy to the World | arr. Lowell Mason, 1839 |
| 7 | O Come, All Ye Faithful | John Francis Wade, c. 1751 |
| 8 | Hark! The Herald Angels Sing | Felix Mendelssohn, 1840 |
| 9 | Good King Wenceslas | Piae Cantiones, 1582 |
| 10 | Morgen kommt der Weihnachtsmann | French folk tune, 1761 |
| 11 | The First Noel | English traditional |
| 12 | God Rest Ye Merry, Gentlemen | English traditional |
| 13 | Away in a Manger | James R. Murray, 1887 |
| 14 | What Child Is This / Greensleeves | English, 16th century |
| 15 | Angels We Have Heard on High | French traditional |
| 16 | Jolly Old Saint Nicholas | American, 19th century |
| 17 | We Three Kings | John Henry Hopkins Jr., 1857 |
| 18 | Ihr Kinderlein, kommet | Johann Abraham Peter Schulz, 1794 |
| 19 | Ding Dong! Merrily on High | Thoinot Arbeau, 1589 |
| 20 | Auld Lang Syne | Scottish traditional |
| 21 | Süßer die Glocken nie klingen | German folk tune, 1826 |
| 22 | O du fröhliche | Sicilian folk tune, before 1788 |
| 23 | Morgen kommt der Weihnachtsmann | French folk tune, 1761 (the tune of 10) |
| 24 | Gloria (Heil'ge Nacht auf Engelsschwingen) | French traditional (the tune of 15) |
| 25 | O Tannenbaum | German folk tune, 16th century (the tune of 3) |
| 26 | Ihr Kinderlein kommet | Johann Abraham Peter Schulz, 1794 (the tune of 18) |
| 27 | Kling, Glöckchen, kling | Benedikt Widmann, 1884 |
| 28 | Leise rieselt der Schnee | Eduard Ebel |
| 29 | Am Weihnachtsbaum die Lichter brennen | German folk tune, 19th century |
| 30 | Alle Jahre wieder | Friedrich Silcher |
| 31 | Vom Himmel hoch, da komm ich her | Martin Luther, 1539 |
| 32 | Es ist ein Ros' entsprungen | German folk tune, 1599 |
| 33 | Stille Nacht, heilige Nacht | Franz Xaver Gruber, 1818 (the tune of 2) |

All the melodies are in the public domain. The chords and the accompaniment are NOEL-1's own simple arrangement.
Each song plays twice through or more (verse and chorus where it has them).

## Playing it

| Control | What it does |
| --- | --- |
| PLAY | play / stop the song |
| REC | start the song from the beginning |
| ARP | the same after a three-second count-in (3, 2, 1), to sing along: it gives the first note, and its key lights up |
| PRESET (turn) | choose the song, 1 to 33 |
| OCT- / OCT+ | the song before / after |
| SEQ | ONE SONG (stops at the end), ALL SONGS (goes on to the next), LOOP (the same song again) |
| ALGO (turn) | tempo, 50 to 150 % |
| K1 SOUND | MUSIC BOX, E-PIANO, BELLS, ORGAN, CHIPTUNE |
| K2 BACKING | how loud the accompaniment is (0 turns it off: the melody alone) |
| K3 KEY | move the song up or down, up to 6 semitones |
| K4 ECHO | the echo |
| keys | play along in the same sound; the melody's note lights up on the key to press |
| SAVE | keep the settings (song, sound, tempo, key, ...) for the next start; lit when something changed |
| GLO | the Bluetooth page (below) |
| HOME | stop |
| MASTER | volume |

## Bluetooth

NOEL-1 can play through a Bluetooth speaker or headphones. Bluetooth is off until you first press GLO.

1. Put the speaker into pairing mode and press GLO: NOEL-1 searches for about ten seconds and lists what it finds.
2. Turn PRESET (or SELECT) to choose the speaker and press SEL to connect. SEL on the connected speaker disconnects it.
3. GLO or HOME goes back to the song. BT at the top of the screen is lit while a speaker plays.

It remembers four speakers. Press SAVE with Bluetooth on, and it connects to the last one at every power-on. TURN OFF,
the last row of the page, switches Bluetooth off (SAVE keeps that too).

While a speaker plays, the FM-1's own output is silent. The sound arrives 0.15 to 0.3 seconds late, as Bluetooth audio
does: good for listening and singing along, but the lights on the keys run ahead of it, and playing along feels late.

With Bluetooth on, a computer or a phone can also connect to the FM-1 as a Bluetooth MIDI device; the notes it sends
play along in the song's sound (notes over USB MIDI do too).


The build tool is fm1-base's `tools/build.py`. Put this folder next to a checkout of fm1-base, or of
[GOA-1](https://github.com/fabianv78/goa1), which contains a copy of it; the commands below use `goa1`. Set that
checkout up once (its submodule, the JieLi toolchain and a Python with Pillow in `.venv`):

    git -C goa1 submodule update --init
    goa1/tools/setup_toolchain.sh

Then, from the folder that holds both `goa1` and `noel1`:

    goa1/.venv/bin/python goa1/tools/build.py noel1          # noel1/build/noel1.fwsc, the file to flash
    goa1/.venv/bin/python goa1/tools/fm1_install.py noel1/build/noel1.fwsc     # install it on a connected FM-1

The installer needs `mido` and `python-rtmidi` in that `.venv`. The host simulator and its checks:

    goa1/.venv/bin/python goa1/tools/build.py noel1 --host
    noel1/build/host/noel1_host noel1/tests/basic.txt noel1/build/host

The package identity is `FM-1_6635` ("NOEL" on a phone keypad). Check that it is free on The Firmware Hub before a
release.

`./build.sh` and `./test.sh` in this folder do the same (the package; the simulator with every script in `tests/`).
When there is no `../goa1`, `build.sh` fetches the commit it names there.

## Releases

GitHub builds the releases from this repository and signs them, with The Firmware Hub's shared workflow
([fm1-build](https://github.com/zvenson/fm1-build), called by `.github/workflows/release.yml`). A version tag starts it:

    git tag v1.2 && git push origin v1.2

The tests run first; when one fails, there is no release. Don't replace the package by hand afterwards: its signature
would no longer fit. Anyone can check a package (releases up to 0.2 were built by hand and are not signed):

    gh attestation verify noel1-1.2.fwsc --repo fabianv78/noel1 \
      --signer-workflow zvenson/fm1-build/.github/workflows/build.yml

## Changing the songs

The songs are written out in `tools/songs.py` as note names and beats (`G4:1.5 A4:.5 G4:1 | E4:3 |`) with a chord line
under each. Edit it and run `python3 tools/songs.py` in this folder: it checks every bar and writes `songs.h`.

## Licence

MPL-2.0, as fm1-base: see `LICENSE`.
