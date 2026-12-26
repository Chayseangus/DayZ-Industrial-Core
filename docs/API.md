# DayZ Industrial Core: joining in with your own mod

Most of it is configuration. Metres in the model's own space (X right, Y up, Z forward), kilograms, degrees. Your addon needs `requiredAddons[]={"DI_Core"}` and nothing else. Two complete addons without one line of script: `examples/ex_transport` (a trailer, and vanilla's own truck as the towing vehicle) and `examples/ex_freight` (a freight item).

| You have | State | Section |
|---|---|---|
| a car or machine that should ride on trailers | `DICore Machine` | 1 |
| a truck or trailer that carries machines | `DICore Deck` | 2 |
| a truck that tows | `DI_Hitches` | 3 |
| a trailer | base class `DIC_Trailer`, `DI_Coupler` | 4 |
| a pallet, crate, tank | base class `HF_LoadBase` | 5 |
| a place for freight on a vehicle | `HF_CargoBays` | 6 |
| a forklift, telehandler or loader | script base `DIC_Lifter` | 7 |

Capabilities 1 to 3 can also be stated **for a vehicle of another mod**, without touching that mod, in the tables `CfgDICore Machines`, `CfgDICore Decks` and `CfgDIHitchAdapters`. An entry counts for its class and everything derived from it. What a vehicle states itself wins.

## 1. Machine

    class CfgDICore { class Machines { class SomeMod_Car { size[]={-2.1,2.2,0.9}; }; }; };

| Entry | Needed | Meaning |
|---|---|---|
| `size[]={rear, front, half}` | yes | ends and half width around the origin |
| `mass` | | for the capacity check. Left out: the physics mass |
| `ride` | | origin height above the deck when tied down, for decks with `weigh=0` |
| `eyes[]={x,y,z, ...}` | underside near the four corners | where its transport chains hook in, usually two at the front and two at the rear |
| `fixture` | | name of a chain set some deck has built into its model |

**Give your machine a copy for the driver's view.** The driver of a towing vehicle sees the trailer and its load as copies hung from the cab. A machine without one is shown as it arrives over the network and seems to slide on the deck. Write `hhView="My_CarView";` into the machine's `CfgVehicles` class and into every part that shows on it (wheels, doors, bonnet): a `HouseNoDestruct` class with the same model and the same `hiddenSelections[]`. For a vehicle of another mod: `CfgDICore Views <class> { view="My_CarView"; };`, which counts while the model is the same. Core has the copies for the vanilla cars.

A tool that reaches past the front end: `CfgDICore Parts <class> { reach=2.3; };`. Core lists the vanilla cars itself.

## 2. Deck

    class DICore { class Deck { floor=0.8; zone[]={-3.0,3.0,1.2}; capacity=5500; most=2; }; };

| Entry | Needed | Meaning |
|---|---|---|
| `zone[]={back, front, half}` | yes | usable floor |
| `floor` | yes | its height in the model |
| `capacity` | | kg of machines together. Left out: no limit |
| `most` | | machines at once, 1 if left out |
| `gap` | | clear space between two machines, 0.10 |
| `weigh` | | 1 if left out: the deck is given the weight of what is tied down on it. DayZ keeps it back, and a trailer then slides in bends. A trailer has it only while coupled |
| `turn`, `reverse` | | greatest angle in degrees, 4; whether a machine may face backwards, 0 |
| `side`, `place[]={min, max}` | | limits for a machine's origin across and along |
| | | without `side` a machine may stand as far off centre as its width leaves room, at least 15 cm |
| `anchors[]={x,y,z, ...}` | every 25 cm along both edges | where chains hook into the deck |
| `anchorRows[]={x,y,first z,step,count, ...}` | | the same for even rows, such as stake pockets; each row stands on both sides |
| `fixture`, `fixtureAt[]={centre, along, across}` | | place of the built-in chain set |

Core then offers the prompts *Secure* and *Release* (looking at a machine: that one; looking at the deck: all), tells the driver how to park, holds the machines while you drive, keeps their engines off and ties them down again after a restart. **No chains are drawn** on a deck without its own chain set.

**Chains.** Core draws four chains between every machine that is tied down and its deck, for vanilla vehicles and other mods too. Each runs from an eye to the best free anchor on its own side, outward and clear of the machine. They are only drawn; the physics joint holds. A deck or machine with chains in its own model answers `DIC_DrawsTies(machine)` or `DIC_DrawsOwnTies(carrier)` with true.

**Starting.** Only the machine that is tied down is kept from starting. Its carrier and the towing vehicle always start; with something loose on the deck their driver gets a warning. A trailer states what blocks its wheels in `DI_TowRefusal()` (ramps down, wrecked) and what is merely loose in `DI_TowWarning()`.

## 3. Towing vehicle

    class CfgDIHitchAdapters { class Truck_01_Base { class Rear { type="pintle"; point[]={0,0.85,-4.17}; maxTowKg=9000; maxNoseKg=1500; yawLimit=50; services[]={"brake","lights"}; }; }; };

or the same `class Rear` inside `class DI_Hitches` of your own vehicle. `memoryPoint` may replace `point`. `type`, position and `maxTowKg` are required. A script that overrides `OnBeforeEngineStart` must call `super`.

## 4. Trailer

Derive your config class from `DIC_Trailer` and give it model, wheels, `SimulationModule Axles` and:

    class DI_Coupler { accepts[]={"pintle"}; memoryPoint="ex_eye"; point[]={0,1,4.75}; heightMin=0.85; heightMax=1.22; capture=0.35; yawLimit=60; axle=-0.85; };

`axle` is the middle of the axles, for the weight on the hitch. DayZ also needs a class `<your wheel>_Ruined` for every wheel. Core brings coupling, uncoupling, parking and service brakes, the start refusal while something is loose, and saving, including the coupled truck.

| Optional | Meaning |
|---|---|
| `dicParts[]` | what an admin spawn puts on it, usually the wheels |
| `diTowView="MyView"` | a `HouseNoDestruct` class with the same model and, for liveries, the same `hiddenSelections[]` in the same order. A livery with a model of its own needs a view class with that model, as `DI_HD24_Navy` has. The towing driver then sees the trailer without lag. Wheels, freight and machines name theirs with `hhView` |
| `class DIC_Jack { source; shape; }` | the leg it stands on uncoupled: animation (0 down, 1 raised) and a memory point just above the centre of its Geometry box. Without one a nose-heavy trailer tips forward |
| `class DIC_Ramp { source; seconds; point; shapes[]; }` | a ramp: its animation (0 up, 1 down, `animPeriod=0.01`), the memory point players use, and a memory point just above the centre of each lowered Geometry box. The box is solid only while the ramp is down |

`hiddenSelections[]`: keep the nine lamp names of the base class in front of your own. Script hooks: `DIC_Coupled(bool)`, `DI_TowRefusal()`, `DI_TowWarning()`.

A trailer or truck with double-folding ramps like the H800's can use `DIC_Carrier` instead (`packs/di_hd24` is the pattern). It brings up to three machines, the ramp support body and the chain set, but expects the H800's names for ramps, hinge and lock in the model.

Lifetime: a vehicle that is tied down or coupled keeps at least an hour of lifetime, renewed while it stays so. Without this DayZ removes vanilla vehicles with `lifetime` 3 in types.xml from the deck. Give your own trailer a long lifetime in types.xml.

## 5. Freight

Derive from `HF_LoadBase`. Dimensions, weight, footprint, lifting points, restraint and saving are in `FREIGHT.md`.

## 6. Freight places

`class HF_CargoBays { class Left { slot="HF_Bay_1"; memoryPoint="hf_bay_1"; yaw=90; maxMass=1000; maxHeight=1.8; }; };` plus the slot in `attachments[]` and a proxy `di_core\hf_cargo` with the bone `hf_bay_1` in the model. `levels=3` shows stacks. Every registered lifter can use them.

## 7. Lifters

`DIC_Lifter` is the script base of the HF25, ZB170 and CT97: forks, freight transfer, stacking, loading help. A model shows the load through the proxy `di_core\hf_load` with the bone `hf_load`. Its overrides are not frozen yet; read `packs/di_ct97` as the example.

## Questions to ask from script

| On any `CarScript` | |
|---|---|
| `DIC_TiedTo()` | the carrier that holds this machine, or null |
| `DIC_Carries(machine)`, `DIC_Aboard(list)` | on a deck |
| `DIC_Secure(machine)`, `DIC_Release(machine)` | server. Null means all. Returns the sentence for the player |
| `DIC_ParkAdvice()` | the next step for the driver on a deck |
| `override string DIC_StowRefusal()` | what must be stowed before your machine is tied down, or "" |

## Limits

- Semi-trailers (fifth wheel) still couple by the SD48's own script, to the BR950 only.
- `DIC_Trailer` is for trailers with a rigid ball or pintle coupling and one group of axles that do not steer.
- Machines are held by the server. Players see them move with the deck; there is no way to test every third-party vehicle, so try yours empty first.
