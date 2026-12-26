# DayZ Industrial Core: design

One rule: **a carrier never knows a machine's class name, and a machine never knows a carrier's.** Both state what they are in config; Core compares the numbers.

    equipment packs  ->  DI_Core  ->  DayZ
    third-party mods ->  DI_Core      (or only a config bridge)

## Capabilities

| Capability | Stated in config | Meaning |
|---|---|---|
| Machine | `DICore Machine` | can stand on a deck: size, mass, ride height, tie-down eyes, driver-view model |
| Deck | `DICore Deck` | carries machines: floor, usable zone, capacity, count, anchors |
| Hitch, Coupler | `DI_Hitches`, `DI_Coupler` | tows, is towed |
| Freight, Bays | `HF_LoadBase`, `HF_CargoBays` | is handled by any lifter, holds freight |
| Trailer, Lifter | base classes `DIC_Trailer`, `DIC_Lifter` | behaviour for new vehicles |

A vehicle states them in its own `CfgVehicles` class, or any mod states them for it in `CfgDICore`. That second way needs no change to the other mod.

## Acceptance test

H800 flatdeck, own freight, towing an HD24 that carries the CT97: load, guide, secure, tow, restart, unload. The same test then runs with a vanilla vehicle that only has a table entry. No script may name `DI_CT97` or `DI_HD24`.

## Facts measured in DayZ 1.30 that Core must respect

- A machine standing on a deck adds no weight to it: the engine pushes its springs up without pushing the deck down. Tied down level at its normal height it can even lift a light trailer. In a bend the trailer then has the machine's mass to pull round and none of its weight on the tyres, and slides. `DIC_Bond.Press()` gives trailers that missing half, once per physics step, while they are coupled (parked alone with a load at the tail they would tip over backwards) and move: it fades in up to 2 m/s, so that pulling away takes no more force. `ride`, for decks without it, holds a machine at the height where its springs hang free.
- `CreateFixed()` keeps the turn between two bodies but negates pitch and roll. `DIC_Bond.Tie()` undoes that.
- A vehicle without a driver's copy trails behind the drawn trailer on the towing driver's screen.
- A spring is slack at full droop. A machine rests at `travelMaxDown` plus its hub offset minus the static deflection.
- Joints exist on the server only. Clients need the result, never the handle.

## What stays untouched

The towing drives of the SD48 and HD24 (transport-test8) are not rewritten. Core wraps them; it does not replace them.
