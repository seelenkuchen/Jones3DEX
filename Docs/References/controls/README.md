# Weapon wheel, healing page, inventory row, D-pad display and Button Layout (README pictures)

`weapon-wheel.webp` and `healing-page.webp` are two frames of one run of the windowed Babylon build, recorded on
2026-12-27 at 1920x1080 and scaled to 1600x900, commit `eee80eae`. `weapon-wheel-clip.webp` is a second run, 1280x720
scaled to 800x450, with every fourth frame shown for 0.08 s, 99 frames. These new shots are from an unmodified build
with `ui.hud.dpadDisplay` `always`, the Modern gamepad style, a scripted gamepad and Mesa lavapipe; everything else
uses the Enhanced defaults. `dpad-display.webp` is still from 2026-12-25, from a test build that gave Indy the items
in code.

The three inventory pictures were recorded on 2026-12-31 with the windowed Babylon build, commit `44b0d1e4`,
unmodified, with a scripted gamepad, the Modern keyboard and gamepad styles, `ui.hud.dpadDisplay` `always`,
Mesa lavapipe and otherwise the Enhanced defaults.

| Picture | Scene | Notes |
| --- | --- | --- |
| `weapon-wheel.webp` | The wheel held open, the revolver marked, with D-pad signs on the two assigned weapons and the hint lines | Recorded 2026-12-27 at 1920x1080, scaled to 1600x900, commit `eee80eae` |
| `healing-page.webp` | The healing page with First Aid marked and set; the poison kit is dimmed because Indy is not poisoned | Second frame of the same run as `weapon-wheel.webp` |
| `weapon-wheel-clip.webp` | The wheel opens, the revolver is put on D-pad left and drawn, then the healing page opens, First Aid is set for quick healing and the Trauma Kit is used | Second run, 1280x720 scaled to 800x450, every fourth frame shown for 0.08 s, 99 frames |
| `dpad-display.webp` | After the wheel closed, the revolver in hand | Still from 2026-12-25, from a test build that gave Indy the items in code |
| `button-layout.webp` | Options > Controls > Controller in the pause menu, Modern scheme | Recorded 2026-12-27 at 1920x1080, scaled to 1600x900, commit `70decc02` |
| `inventory-row.webp` | The inventory row held open with fourteen items, the stowed raft marked, and the panel with seven treasures and $4250 | Recorded 2026-12-31 at 1920x1080, scaled to 1600x900, commit `44b0d1e4` |
| `inventory-put-away.webp` | Azerim's Part in Indy's hand and marked in the row; the hint line says Put away | Second frame of the same run as `inventory-row.webp` |
| `inventory-clip.webp` | The inventory row opens, the choice moves along the items, Azerim's Part is taken in hand, and the row is opened again to put it away | Second run, 1280x720 scaled to 800x450, every frame shown for 0.08 s, 141 frames; the software renderer drew about six frames a second, so the clip plays about twice as fast as the run |

**Staged:** the new shots load a prepared save in which Indy has all twelve weapons, the lighter, four small herbs,
three small health packs, two big herbs, one big health pack, one poison kit and low health. The save and raw frames
are not committed. The inventory shots load a copy of that save to which three Infernal Machine parts, a tablet, the
raft, three raft repair kits, a candle, a coin, the Bird Idol, a gem, the Eye of Horus, the Bamboo Spike, seven
treasures and $4250 were added. These items come from different levels, so the row is longer than in normal play.
That save is not committed either.
