# Adding your own freight to DayZ Industrial Core

A pallet, crate, tank or bundle from any mod can be lifted, stacked, stowed, tied down and saved by every DayZ Industrial machine. Core brings all of that. You bring a model and one config class. No script is needed.

- **Needs:** `requiredAddons[]={"DI_Core"}`. Nothing else: not the standard freight, not an equipment pack.
- **Start from the template:** `examples/ex_freight` is a complete addon that works as it is. Its `config.cpp` explains every entry and lists what to rename. `examples/ex_freight-types.xml` is the matching economy file. The standard pallet, crate and bin (`hivehf.pbo`) are built the same way.
- **Units:** metres, model space (X right, Y up, Z forward), kilograms. `weight` alone is in grams, as everywhere in DayZ.

## 1. Register it

Freight is registered by **deriving its config class from `HF_LoadBase`**. There is no list to add it to and no call to make.

    class CfgPatches { class My_Freight { units[]={"My_Crate"}; weapons[]={}; requiredVersion=0.1; requiredAddons[]={"DI_Core"}; }; };
    class CfgVehicles
    {
        class HouseNoDestruct;
        class My_CrateView: HouseNoDestruct { scope=1; model="\my_freight\my_crate.p3d"; };
        class Container_Base;
        class HF_LoadBase: Container_Base { class Cargo; };
        class My_Crate: HF_LoadBase
        {
            scope=2;
            displayName="My crate";
            descriptionShort="...";
            model="\my_freight\my_crate.p3d";
            hhView="My_CrateView";
            hfHeight=0.62;
            hfStackCapacity=800;
            weight=92000;
            class Cargo: Cargo { itemsCargoSize[]={10,40}; };
        };
    };

| Entry | Needed | Default | Meaning |
|---|---|---|---|
| `model` | yes | | see section 3 |
| `hfHeight` | yes | 0.141 | from the ground to the surface the next load stands on |
| `weight` | yes | 28000 | empty weight in **grams**. DayZ adds the contents |
| `hfStackCapacity` | | 1000 | kilograms it bears on top, all loads above together. 0: nothing may stand on it |
| `hhView` | advised | | a `HouseNoDestruct` class with the same model. The driver of a towing vehicle sees this copy on the trailer. Give it the same `hiddenSelections[]` and textures |
| `class Cargo` | | 10 x 50 | storage. Up to 10 columns. Core draws grids of 100 rows and more, which vanilla's window cannot |
| `hiddenSelections[]` | | | always give `hiddenSelectionsTextures[]` as well, also in the base finish. Without them DayZ leaves those faces out |
| `class DamageSystem` | | 650 points | ruined freight cannot be lifted or stacked on |

Slots, physics layer, `attachments[]={"HF_Stack"}` and the rules for hands and cargo come from the base. If you override `attachments[]`, keep `HF_Stack` in it.

## 2. Dimensions and footprint

**The footprint is one fixed standard: 1.09 m wide (X) and 0.99 m long (Z).** The forks, the free-space test, the deck bays and the ground test are all built for it, so it is not a config entry.

| | |
|---|---|
| Base | 1.09 x 0.99 m, flat, at Y = 0 |
| Origin | middle of the underside |
| Load above the base | must stay within 1.10 x 1.00 m. Anything wider can touch the load in the next bay |
| Height | your `hfHeight`. A stack may be as high as its bay allows (section 6) |
| Stack | at most three loads. The two lower ones may be at most 2.5 m high together |

A longer load, such as a lumber bundle over two bays, is **not supported yet**.

## 3. Model

| LOD | What it needs |
|---|---|
| Visual, Geometry, View and Fire Geometry | the proxy `\di_core\hf_cargo.001` in a selection `hf_stack`, at the middle of the top (Y = `hfHeight`), facing forward |
| Geometry | closed convex parts with mass. Leave the fork pockets open (section 4) |
| LandContact | four points near the corners, about X 0.49 and Z 0.43 |
| Memory | `boundingbox_min`, `boundingbox_max`, `invview`, `ce_center`, `ce_radius` |

`model.cfg` needs a skeleton with the bone `hf_stack`, and `sections[]={"hf_stack"}` plus your hidden selections. Without the bone DayZ draws an upper load inside the lower one.

If nothing may stand on it, set `hfStackCapacity=0` and keep the proxy anyway.

## 4. Lifting points

The lifting points are the **fork pockets**. They are part of the fixed base, and machines find them from the origin and direction of the load. No memory point is read.

| | |
|---|---|
| Pockets | two, running the full length along Z, open at both ends |
| Width | leave X from 0.05 to 0.436 free on both sides of the middle |
| Height | leave Y from 0 to 0.117 free |
| Approach | from the front or the back, never from the side |
| Tolerance | about 10 cm sideways, 10 degrees of turn, 5 degrees of lean |

Lifting from above, by hook or sling, is not part of this interface.

## 5. Weight

The machine's limit counts the load, its contents and everything stacked on it.

| Machine | Lifts |
|---|---|
| HF25 | 2,500 kg |
| CT97, pallet forks | 2,050 kg |
| ZB170, forks | depends on reach and height, less with the boom out and without outriggers |

Weight also counts on a trailer's hitch, on its axles and against the limit of its bay.

## 6. On a deck: bays

Freight stands in the bays a vehicle declares in `HF_CargoBays`. A load takes **one bay** and turns to the bay's own direction. Limits are for the whole stack in the bay.

| Vehicle | Bays | Weight per bay | Height per bay |
|---|---|---|---|
| H800 Freight (`HH_800_HF`) | 8 | 850 kg | 2.4 m |
| H800 Flatdeck | 12 | 850 kg | 2.7 m |
| CX10, CX10 HF | 8 | 2,500 kg | 2.7 m |
| HD24 | 8 | 1,800 kg | 2.7 m |
| SD48 | 8 | 850 kg | 2.4 m |

To give your own vehicle bays, see section 6 of `API.md`.

## 7. Restraint

Freight is held **by its bay**, not by chains. You state nothing for it.

- A load in a bay is an attachment of the carrier. It cannot slide or fall off, and its weight travels with the vehicle.
- The carrier decides when freight may move. On most carriers it must stand still with the engine off, and secured freight must first be released at the deck prompt.
- Freight cannot be taken into the hands or put into a container.
- Its storage opens only while it stands on the ground.
- Core's chains and `DICore Machine` eyes are for vehicles. Do not give freight a `DICore Machine`.

If your own carrier needs a rule of its own, override `CanReleaseAttachment` and `CanReceiveAttachment` in its script, and call `super`.

## 8. Saving

DayZ saves freight, its contents and its place in a stack or bay by class name. Keep the class name for good. If your mod is removed, DayZ drops that freight when it next loads the world.

## 9. Economy

Add your classes to your own `types.xml`. Give them a long `lifetime`, such as 3888000, or full crates disappear. `nominal` 0 means only traders and admins create them.

## 10. From script, if you want it

A script class is optional: `class My_Crate : HF_LoadBase { ... }`. It may override `float HF_Height()`. Always call `super` in the attachment and cargo checks.

| Ask | |
|---|---|
| `HF_Freight.Mass(load)` | kilograms with contents and everything above |
| `HF_Freight.Above(load)`, `Below(load)`, `Bottom(load)` | its neighbours in the stack |
| `HF_Freight.Count(load)`, `StackHeight(load)` | loads and height from this one up |

Do not move freight with inventory calls. Core refuses any move that one of its machines did not start.

## Check before you publish

1. Start a server with **only** `@DayZIndustrialCore` and your mod. The log must show no `Cannot create entity` for your classes.
2. Lift it from both ends, set it down, and stack two and three high.
3. Stow it in a bay, drive, restart the server, and take it off again.
4. Fill its storage to the last row, restart, and look inside.
