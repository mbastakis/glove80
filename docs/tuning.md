# Tuning

Sunaku's keymap reads its settings from `#define` lines at the top of the
"Custom Defined Behaviors" section of `config/glove80.keymap` (search for
`NOTE: Use the many #define settings below`). Change a setting there, mirror
it in `custom_defined_behaviors` of `config/layout.json`, then `task flash`.

Every timing is in milliseconds and builds on `TAPPING_RESOLUTION`, which is
150 by default. To override one, add its `#define` under the `TIP: Add more
setting overrides here` line.

## Symptoms and the setting to change

| What happens | Change |
| --- | --- |
| Letters on the home row come out as Ctrl/Alt/Cmd/Shift while typing fast | Raise `TAPPING_RESOLUTION`, e.g. `#define TAPPING_RESOLUTION 200` |
| Home row mods feel slow to engage | Lower `TAPPING_RESOLUTION`, e.g. `175` → `125` |
| Only the pinky (or another finger) misfires | Raise that finger alone: `#define PINKY_HOLDING_TIME (TAPPING_RESOLUTION + 180)` (also `RINGY_`, `MIDDY_`, `INDEX_`) |
| Holding a home row Shift and letting go without typing should type the letter | Uncomment `#define SHIFT_FORGIVENESS` |
| A same-hand shortcut (e.g. Cmd+S on the left) doesn't work | Comment out `#define ENFORCE_BILATERAL`, or use the other hand's mod |
| Thumb layer keys type their tap when held too long and released | Leave `THUMB_FORGIVENESS` and `SPACE_FORGIVENESS` off. They also disable the per-key lighting for thumb layers |
| `Space` (right thumb) does nothing while a right-hand home row mod is held | On the `RightIndex`, `RightMiddy`, `RightRingy` and `RightPinky` layers, `Space` must be `&trans`, not `&mo LAY_RH_T4`. Upstream uses `&mo`, so check after a keymap update |
| Scrolling goes the wrong way | Comment out `#define NATURAL_SCROLLING` |

`DIFFICULTY_LEVEL` 1 (slowest, 500) to 5 (fastest, 100) sets
`TAPPING_RESOLUTION` for you. 0 keeps Sunaku's 150.

Change one setting at a time and type with it for a day before the next.
