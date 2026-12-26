# Core test build 3

core-test2 with one correction. Scripts, models, textures and sounds are the same files; only eight config files changed.

## Changed

**Missing bodywork.** The plain classes named their paint areas but no texture for them, and DayZ does not draw such faces. Every plain class now names its model's own colour:

`HF_Forklift`, `HH_800`, `HH_800_HF`, `HH_800_Flatdeck`, `DI_SD48`, `HH_Door_Driver`, `HH_Door_CoDriver`, `HVH_BR950_Door_Driver`, `HVH_BR950_Door_CoDriver`, `HVH_CX10_Door_Driver`, `HVH_CX10_Door_CoDriver`, `HF_Pallet`, `HF_WoodenCrate`, `HF_IndustrialBin`, and the copies drawn on decks.

The liveries always had their textures. The gap is older than Core: test15 and the published 1.1.0 have it too.

## Please look at

1. The plain classes above: body panels complete, near and from 50 m, and secured on a deck.
2. Refuelling. DayZ offers it only below 98 percent, and Community Online Tools fills every vehicle it spawns to the brim, DayZ's own cars too. Set the tank to a half first: COT, ESP, the vehicle's action menu, Fuel. Then hold a petrol jerry can and aim at the cap. Places: `FUEL.md`.
