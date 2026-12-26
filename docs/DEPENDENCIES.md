# Packs and dependencies

| Folder | Holds | Needs |
|---|---|---|
| `@DayZIndustrialCore` | framework, handling, carrier, trailer and freight bases, hitches; plus the standard freight | DayZ only |
| `@DayZIndustrialHF25` | HF25 forklift | Core |
| `@DayZIndustrialZB170` | ZB170 telehandler and tools | Core |
| `@DayZIndustrialCT97` | CT97 track loader and tools | Core |
| `@DayZIndustrialH800` | H800 hauler, freight version, flatdeck | Core |
| `@DayZIndustrialBR950` | BR950 tractor and SD48 semi-trailer | Core |
| `@DayZIndustrialHD24` | HD24 trailer | Core |
| `@DayZIndustrialCX10` | CX10 10x10 and CX10 HF | Core |

Load order: Core first, then any order. Core names no pack, and no pack needs another pack.

**The two Core packages.** Core is `di_core.pbo`: the framework, the base classes for lifters, carriers, trailers and freight, the freight rules, the shared wheels and ramp parts, the sounds and the five shared controls. It is complete without freight. `hivehf.pbo` holds only the standard pallet, crate and bin. `@DayZIndustrialCore`, the Steam version, contains both files; `@DayZIndustrialCore-NoFreight` contains the first. Every equipment pack runs on either.

    di_core.pbo  <-  equipment packs
                 <-  hivehf.pbo (standard freight)
                 <-  other mods' freight, trailers and vehicles

**The HD24 needs a towing vehicle** with a pintle hitch: the H800 Flatdeck or a CX-10. That is a gameplay need, not a load dependency.

# Controls

| Registered in | Actions | Read by |
|---|---|---|
| Core, `di_core/inputs.xml` | `UAHFUp`, `UAHFDown`, `UAHFForward`, `UAHFBack`, `UAHFCouple` | HF25, ZB170; the CT97 reads only `UAHFCouple` |
| ZB170, `di_zb170/inputs.xml` | `UADIZBOut`, `UADIZBIn`, `UADIZBLegs` | ZB170 |
| CT97, `di_ct97/inputs.xml` | 13 `UADICT*` | CT97 |

DayZ saves a player's own key choices by action name, so those names must never change. `tests/standalone.py` fails on an action that is registered twice, never read, not registered, or borrowed from another pack.

# Coming from test15 or 1.1.x

- Class names are unchanged, so types.xml, spawns and saved vehicles stay valid.
- Replace the old folders completely. `@DayZIndustrial`, `@HeavyHaul*`, `@DI_SD48`, `@DayZIndustrialDrawbar`, `@DayZIndustrialSD48Bridge` and `@DayZIndustrialDiag` must not be loaded beside Core: they define the same classes.
- Gone: the SD48 bridge, the CX10 hitch adapter addon, the HD24 freight bridge and the machine-view addon. Their work is in Core or in the pack concerned.
- The patch name `DI_Hitch` is still in Core. `HiveHF` now names the standard freight only; require `DI_Core` instead. The forklift itself is now `DI_HF25`.
- The deck, ramps and chains of the H800 are now Core's `DIC_Carrier`, the base of the H800, HD24 and SD48. `IsKindOf("HH_800")` is therefore no longer true for the two trailers; ask `DIC_AsDeck()` instead.
- Script mods: shared handling code of `HF_Forklift` moved to its new base class `DIC_Lifter`. `modded class HF_Forklift` still works for methods the forklift overrides or inherits.
