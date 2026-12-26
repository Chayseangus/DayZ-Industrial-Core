# Client check for the 2.0.0 release

About ten minutes. This build holds the release files byte for byte, with temporary test signatures and both example addons. Everything that passed in core-test3 behaves the same; only the paths of shared models changed, and only a real client draws them. **Anything missing, black or invisible is a failure.**

## First: loaded trailers

RC4 failed here, and no server test can replace this. Tow an `OffroadHatchback`, the HF25 and the CT97, one at a time, on the SD48 and on the HD24: normal road speed, one swerve, one tight bend, hard braking. From the driver's seat the load must stay put and straight on the deck, and the trailer must not swing out.

## Look

1. **H800, H800 Freight, H800 Flatdeck:** wheels, black and zinc parts, steel, chains, red lamp lenses. Lamps on, brake, reverse.
2. **SD48 and HD24:** wheels, tail and brake lamps while towed and lit. All six HD24 colours side by side: red, dark blue, dark green, orange, olive, worn sand. Then two of them from the driver's seat while towed, one with freight on the deck.
   The CX10, BR950, H800, ZB170 and CT97 colours too: spawn two different ones of each next to each other.
3. **CX10 HF:** ramps, chains and red lenses.
4. **Freight on the forks:** a pallet, a crate and a bin on the HF25, ZB170 and CT97. Each shows on the forks at the right place, not inside the mast or on the ground.
5. **Freight in bays and stacks:** three high on an H800 Freight bay, then on a towed SD48 or HD24, seen from the driver's seat.
6. **Example crate** (`EX_MachineCrate`, and `EX_MachineCrate_Red`): lift, stack, stow.

## Listen

7. Hydraulics while lifting, and the reverse beeper.

## Use

8. Controls menu: **DayZ Industrial - Hydraulics and freight**, **ZB170 telehandler** and **CT97 skid steer** are there, and your own key changes are kept.
9. Shoot out one tyre each on a ZB170, BR950 and CX10. A shredded wheel must appear. Damaging a CT97 track bogie is optional.
10. Vehicles and freight saved in core-test3 are still there, with their contents.
11. Die or leave while driving the CT97: lamp and gear keys work normally afterwards.
