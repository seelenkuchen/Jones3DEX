# NDS save game trailer

An NDS save game is the original header, the optional thumbnail, the world blocks, the sound
mixer state and the weapon state written by `sithWeapon_Save`. Enhanced builds append a small
trailer after that last original block for data the original format has no room for
([ADR-0050](../arc42/09-decisions/ADR-0050-extra-data-at-the-end-of-a-save-game.md)).

## Presence

The trailer is written only in an Enhanced (QOL) build and only when at least one weapon wheel
slot is assigned. With both slots free nothing is appended, so the file is byte-identical to a
save made before the trailer existed. Retail and QOL-off builds neither write nor read it.

The original game and older versions stop reading after the weapon block, so they still load a
save with a trailer and ignore the extra bytes.

## Layout

All integers are little endian. Fields are written and read byte by byte, never as a native
struct.

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | Magic `J3EX` (ASCII bytes `4A 33 45 58`) |
| 4 | 2 | Version, `uint16`, currently `1` |
| 6 | 2 | Number of blocks, `uint16` |
| 8 | ... | Blocks, each: 4-byte tag, `uint32` length, then that many data bytes |

The only block defined so far is:

| Tag | Length | Data |
|---|---|---|
| `WSLT` | 2 | Left slot weapon id, right slot weapon id (`uint8`) |

Weapon ids are the inventory ids of the twelve wheel weapons (`1` fists through `12` satchel).
`0` means a free slot. A weapon id outside that range is read as a free slot, and if the same
weapon id appears in both slots the right slot is freed.

## Reading

Reading starts after `sithWeapon_Restore`:

- No bytes left, or four bytes that are not `J3EX`, means an older save or another extension:
  both slots become free, with no error and no log line.
- Blocks whose tag is unknown are skipped by their length.
- The version, block count and every block length are checked against the bytes left in the
  file. A truncated or damaged trailer, including a cut-short magic, leaves both slots free and
  logs one warning line, but never fails the load.

## Writing

A failed write of any trailer byte fails the save like any other save block.
