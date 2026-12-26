# Refuelling

Everything runs on DayZ's own petrol for now, diesel machines included. Any bottle, canteen or jerry can holding petrol works. Stand by the cap, look at it, and hold the usual refuel action. The engine tank must be below 98 percent.

| Vehicle | Classes | Tank | Where the cap is |
|---|---|---|---|
| H800 hauler and freight | `HH_800*` | 168 l | left side, on the round tank under the front of the deck |
| H800 flatdeck | `HH_800_Flatdeck*` | 168 l | same place |
| BR950 | `HVH_BR950*` | 400 l | left side, on the bright tank behind the cab steps |
| CX10 and CX10 HF | `HVH_CX10*` | 380 l | left side, upper front corner of the square tank under the deck |
| ZB170 | `DI_ZB170*` | 140 l | left side, on the box behind the cab step |
| CT97 | `DI_CT97*` | 114 l | left rear post, beside the tail lights |
| HF25 | `HF_Forklift*` | gas cylinder | none: swap the propane cylinder on the back |
| HD24, SD48 | | | trailers have no engine |

The cap sits in the finished models by `tools/caps.py`, which runs with every build. It places the visible neck and cap, the part named `refill` in the view and fire geometry, and the memory point `refill` from one table, so they can't drift apart.

DayZ measures the distance from the player's feet to the cap, 1.5 m by default. The fleet allows 2.0 m (`GetActionDistanceFuel`), as caps on trucks sit 0.8 to 1.35 m high.
