# Where the early Elder Gods music went

**Arcade MK4 1.0 has its own Elder Gods theme.** In 2.1 and 3.0 Elder Gods uses the music heard in 1.0 Wind World. Later Wind World uses the material from an existing 1.0 cue with a different mix level. The tests concern cue selection between releases. They do not diagnose random mid-fight track changes.

| Arcade version | Elder Gods | Wind World | Sound ROM labels, U2 through U5 |
| --- | --- | --- | --- |
| 1.0, `mk4b` | 17–20 | 9–12 | L1, L1, L1, L1 |
| 2.1, `mk4a` | 9–12 | 37–40 | L2, L2, L1, L1 |
| 3.0, `mk4` | 9–12 | 37–40 | L2, L2, L1, L1 |

Numbers here are decimal sound commands. The first starts a fight. The other three cover the next round, the finish and the round result. A range describes a family of cues. The tests below distinguish those we observed in play from the rest of the table.

**What this means for OpenMKGold.** No convincing match for the early Elder Gods set turned up in the 49 CD audio tracks numbered 4–52 on the US Gold disc. The music in the two [new stages](arenas.md#from-drowned-line-to-cinder-row) comes from Gold’s own tracks 32 and 31. The builds and recipes need no arcade ROMs, and this release adds no arcade audio.

## Following the game to the sound board

Use the [Midway Zeus set definitions](https://github.com/mamedev/mame/blob/master/src/mame/williams/midzeus.cpp#L1444-L1499) to check the input chips. We checked 23 distinct chip identities across the three sets by SHA-1. Pair U10 and U11 as the low and high 16-bit halves of a TMS320C32 word. The following addresses are **arcade word addresses**. Entries 2 and 4 count from zero. The program reads a base cue for the arena and adds a small offset for the current event.

| Version | Base cue table | Round-start load | Address sending sound | Base cues in slot order |
| --- | --- | --- | --- | --- |
| 1.0 | `0x010164` | `0x010144` | `0x01904A` | 13, 21, 17, 1, 9, 5, 9, 33, 29, 33 |
| 2.1 | `0xA293F3` | `0x01024C` | `0x01E378` | 13, 21, 9, 1, 37, 5, 9, 33, 29, 33 |
| 3.0 | `0xA292E5` | `0x010284` | `0x01E128` | 13, 21, 9, 1, 37, 5, 9, 33, 29, 33 |

The round-start load is the instruction. The logged program counter is one word ahead at the read. Sound addresses in the table are the program counters reported on the write. Watch the low 16 bits of writes to `0x990009`, using the [Zeus I/O mapping](https://github.com/mamedev/mame/blob/master/src/mame/williams/midzeus.cpp#L791-L809) and the [sound output register](https://github.com/mamedev/mame/blob/master/src/mame/williams/midwayic.cpp#L615-L627). Filter out other channels. Some frames also have speech or effects.

### Played checks on 30 December 2026

In MAME 0.285 with sound output disabled, Lua supplied coin, start and fight inputs and logged reads and writes. The runs below used game inputs alone to select rooms. We checked the resulting images against each stage and the sound command against the table read on the same frame. Frame numbers count from the script’s first frame callback and are specific to these runs.

| Run | Elder Gods | Wind World |
| --- | --- | --- |
| 1.0, successive two-player matches from The Well | 4417 → 17, 5015 → 20, 5348 → 18, 5860 → 19, 5925 → 20 | 9348 → 9 |
| 2.1, same stage order | 4499 → 9, 5603 → 12, 5805 → 10, 6948 → 11, 6994 → 12 | 11696 → 37 |
| 3.0, [Kombat Kodes](https://www.mortalkombatwarehouse.com/mk4/kombatkodes/) on the versus screen | 033-033, 1951 → 9 | 055-055, 1904 → 37 |

The 1.0 split dump’s U2 contains the same 1 MiB twice. Its first half matches the 1 MiB U2 in the merged set. The emulator warned about the split file’s length. A separate missing CPU boot image was represented by a diagnostic fill in these tests. The [Zeus reset path](https://github.com/mamedev/mame/blob/master/src/mame/williams/midzeus.cpp#L223-L228) loads program RAM before resetting the CPU. The [CPU core](https://github.com/mamedev/mame/blob/master/src/devices/cpu/tms320c3x/tms320c3x.cpp#L386-L400) starts with the internal boot mapping off. Two separate 1.0 tests that forced the same room with different fill bytes (`00` and `55`) produced identical sound writes and identical frame 1990 PNGs. The runs above are emulator evidence. We did not test a physical board.

## Comparing the recordings

We read the local DCS catalogs independently of the gameplay trace. U2 begins at byte 0, U3 at `0x200000`, U4 at `0x400000` and U5 at `0x600000` in the sound CPU’s linear ROM space. U2 has a catalog at `0x9000`. Read the big-endian 24-bit index pointer at `0x9040` and count at `0x9046`. This gives 10,002 possible command slots. Skip `0xFFFFFF` pointers. Follow stream references in the programs, retaining channel, gain and timing separately. The [DCS format reference](https://github.com/mjrgh/DCSExplorer/blob/3d2220f58406756293b9552b7df0b264969b7061/DCSDecoder/Doc/DCS_format_reference.html) and [MK4 chip size note](https://github.com/mjrgh/DCSExplorer/issues/11) explain the layout.

- The 1.0 index has 2,977 populated slots with 640 distinct referenced streams across all channels. The 2.1 and 3.0 sound ROMs are byte-identical, with 4,020 populated slots and 918 streams. These totals include voices, effects and control programs. One piece of music can use several streams.
- Using [Michael J. Roberts’ standalone native decoder](https://github.com/mjrgh/DCSExplorer/tree/3d2220f58406756293b9552b7df0b264969b7061/DCSDecoder) at a common level, 503 decoded streams matched byte for byte by SHA-256. Commands 17–20 in 1.0 reference six distinct streams. None matched a later referenced stream. The later programs at 17–20 contain no play commands.
- Commands 37 and 38 in the later sets use the four recordings and timing of 1.0 command 82. The mix level changes from 105 to 110. The two short cues 39 and 40 have no identical earlier stream. Cue 83 also shortens its loop from 5,202 to 3,468 DCS frames. The two retained parts still track the same music on Gold track 36. A changed compressed stream need not mean a different composition.
- To check for new encodings, we compared time-varying energy in 21 frequency bands. We used 80 ms Hann windows, a 20 ms step, logarithmic compression and removal of each band’s local mean. We searched normalized correlations against downmixed Gold CD tracks 4–52. As controls, all six segments in cue 9 picked track 10 (0.68–0.87) and the four in cue 37 picked track 24 (0.78–0.84). The six early segments peaked at 0.13–0.24 across different tracks. This rules out a close match by that test. It cannot exclude a rearrangement, a speed change or unreferenced data elsewhere.

For the earlier PlayStation and Dreamcast builds, see the [disc and archive checks](arenas.md#implementation-and-verification).
