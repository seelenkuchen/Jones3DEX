# ADR-0050: Extra data at the end of a save game

- **Status:** Accepted
- **Date:** 2026-12-25
- **Relates to:** [ADR-0004](ADR-0004-drop-binary-compatibility.md)

## Context

The owner wants the weapon wheel's two assigned weapon slots and its healing item choice to
belong to the save game: saving stores them, loading restores exactly what that save holds, an
old save without them gives two free slots and an automatic healing item choice, and a new game
starts with the same. They carry over between levels.

The format rule in `AGENTS.md` says on-disk formats may not change arbitrarily: read and write
them through explicit serialization, never by reading bytes into a struct, and old saves must
still load. The original NDS save ends with the fixed weapon state written by `sithWeapon_Save`.
There is no spare field in the original blocks for two weapon ids, and adding fields to an
original struct would change its bytes and break older readers.

## Decision

Add an optional, tagged trailer after the last original block, `sithWeapon_Save`. It is written
only when at least one slot is assigned or a healing item is chosen, and only in Enhanced (QOL)
builds:

- Four-byte magic `J3EX`, `uint16` version `1`, `uint16` block count.
- Each block is a four-byte tag, a `uint32` length and its data; the blocks are `WSLT` with
  two bytes, the left and right weapon id (`0` free), and `HEAL` with one byte, the chosen
  healing item id (`0` automatic, otherwise 39, 49, 38, 48 or 46 poison kit). `WSLT` comes
  before `HEAL`.
- Every field is encoded and decoded explicitly in little endian, byte by byte, never by copying
  a struct.
- No trailer, or another magic, reads as two free slots and an automatic healing choice without
  an error. Unknown tags are skipped by length. Counts and lengths are checked against the bytes
  left; a damaged or truncated trailer logs one warning, leaves the slots free and the choice
  automatic and never fails the load.
- Invalid weapon ids become free slots, and the same id in both slots frees the right one. An
  unknown healing item id becomes automatic without a warning, and a later `HEAL` block wins.
- Retail and QOL-off builds do not write the trailer and ignore it on read.

The original game and older versions stop reading after the weapon block, so they still load a
save with a trailer. A save with two free slots and an automatic choice has no trailer and is
byte-identical to one written before this feature. The format is documented in
[Docs/Formats/NDS-Trailer.md](../../Formats/NDS-Trailer.md).

## Alternatives considered

- **A `Jones.cfg` key:** does not belong to a save; loading another save or starting a new game
  would keep the slots, and two save files could not hold different assignments.
- **An unused inventory entry or another original field:** changes an original serialized block
  and its layout, and older readers would misread it or lose it; it also mixes pad assignments
  into the recovered inventory state.
- **A side file beside each save:** saving, loading, overwriting, deleting and moving a save
  would have to keep two files in step, and a copied save could lose its slots.
- **A trailer with a versioned block table (chosen):** keeps the original bytes untouched, is
  skipped by old readers, can grow by tags, and a damaged tail fails safely.

## Consequences

- Saves made in Enhanced with assigned slots or a chosen healing item are slightly longer
  (18 bytes for one slot block, 17 bytes for one healing item block).
- A damaged trailer can lose the assignments and the healing choice but never the save.
- The trailer parser is part of the `sith` save module and needs file position and size host
  services; a host without them simply reads the slots as free.
