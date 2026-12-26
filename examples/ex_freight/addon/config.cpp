// ============================================================================================
//  EXAMPLE FREIGHT FOR DAYZ INDUSTRIAL CORE - a complete addon, and a template for your own.
//
//  It works as it is: pack this folder as ex_freight.pbo with the prefix ex_freight, load it
//  after Core, and spawn EX_MachineCrate. No script is needed. Every DayZ Industrial machine
//  lifts it, every deck takes it, and DayZ saves it. FREIGHT.md explains each number.
//
//  To make it yours, replace everywhere, in this order:
//    ex_freight       your PBO name and prefix, also in the paths inside the model
//    EX_Freight       your patch name
//    EX_              your own prefix for class names. Never change them after your release:
//                     saved freight is found again by its class name
//
//  Units: metres and kilograms, but "weight" is in GRAMS, as everywhere in DayZ.
// ============================================================================================

class CfgPatches
{
    class EX_Freight
    {
        // Everything players or admins may spawn.
        units[]={"EX_MachineCrate","EX_MachineCrate_Red","EX_MachineCrate_Heavy"};
        weapons[]={};
        requiredVersion=0.1;
        // Core is enough. Do not require HiveHF, the standard pallet, crate and bin, or any
        // equipment pack: your freight would then stop working on servers without them.
        requiredAddons[]={"DI_Core"};
    };
};

class CfgMods
{
    class EX_Freight
    {
        dir="ex_freight";
        name="Example freight for DayZ Industrial Core";
        author="You";
        version="1.0";
        type="mod";
        // Only an addon with scripts needs dependencies[] and "class defs" here.
    };
};

class CfgVehicles
{
    // ---- 1. The view copy ------------------------------------------------------------------
    // The driver of a towing vehicle sees this copy of the freight on the trailer, so that it
    // does not shake. Same model, no physics, no script. One per finish, if you have several.
    class HouseNoDestruct;
    class EX_CrateView: HouseNoDestruct
    {
        scope=1;                                    // not spawnable by itself
        model="\ex_freight\ex_crate.p3d";
        hiddenSelections[]={"ex_paint"};
        hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.10,0.32,0.42,1.0,CO)"};
    };
    class EX_CrateView_Red: EX_CrateView
    {
        hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.40,0.06,0.04,1.0,CO)"};
    };

    // ---- 2. The base from Core -------------------------------------------------------------
    // These two lines only announce classes that exist already. Do not add anything to them.
    class Container_Base;
    class HF_LoadBase: Container_Base { class Cargo; };

    // ---- 3. Your freight -------------------------------------------------------------------
    // Deriving from HF_LoadBase IS the registration: there is no list and no script call.
    class EX_MachineCrate: HF_LoadBase
    {
        scope=2;                                    // 2: can be spawned
        displayName="Example machine crate";
        descriptionShort="Low crate with fork pockets. Its lid carries up to 800 kg.";

        // MODEL. The base is always 1.09 m wide (X) and 0.99 m long (Z), with the origin in the
        // middle of the underside. The fork pockets run along Z: keep X 0.05 to 0.436 on both
        // sides free up to Y 0.117. On top it needs the proxy \di_core\hf_cargo.001 in the
        // selection hf_stack. See model.cfg for the bone.
        model="\ex_freight\ex_crate.p3d";
        hhView="EX_CrateView";                      // the view copy from above

        // DIMENSION. From the ground to the surface the next load stands on. The footprint is
        // fixed and is not stated.
        hfHeight=0.62;

        // WEIGHT. Empty, in grams: 92 kg. DayZ adds the contents by itself. An HF25 lifts
        // 2500 kg in all, one bay of an H800 holds 850 kg.
        weight=92000;

        // STACKING. Kilograms it bears on top, all loads above together. 0: nothing may stand on it.
        hfStackCapacity=800;

        // STORAGE. Columns (at most 10) and rows. Players can open it only on the ground.
        class Cargo: Cargo { itemsCargoSize[]={10,40}; };

        // FINISH. A name in hiddenSelections[] must be a section in model.cfg. Always give the
        // texture too, also for the standard finish, or DayZ does not draw those faces.
        hiddenSelections[]={"ex_paint"};
        hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.10,0.32,0.42,1.0,CO)"};    // or "ex_freight\data\paint_co.paa"

        // DAMAGE. Leave this out to keep Core's 650 points. Ruined freight can no longer be
        // lifted, opened or stacked on.
        class DamageSystem
        {
            class GlobalHealth
            {
                class Health { hitpoints=500; healthLevels[]={{1,{}},{0.7,{}},{0.5,{}},{0.3,{}},{0,{}}}; };
            };
        };

        // LIFTING POINTS are the fork pockets, RESTRAINT is the bay it stands in. Neither is stated.
        // Not needed either, because the base has them: inventorySlot[], attachments[], physLayer,
        // itemSize[]. If you do write attachments[], keep "HF_Stack" in it.
    };

    // ---- 4. Another finish: state only what differs ----------------------------------------
    class EX_MachineCrate_Red: EX_MachineCrate
    {
        displayName="Example machine crate (red)";
        hhView="EX_CrateView_Red";
        hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.40,0.06,0.04,1.0,CO)"};
    };

    // ---- 5. Another kind: heavier than any machine lifts, and nothing may stand on it -------
    class EX_MachineCrate_Heavy: EX_MachineCrate
    {
        displayName="Example machine crate, lead filled";
        descriptionShort="5200 kg. Too heavy for the forks.";
        weight=5200000;
        hfStackCapacity=0;
    };
};
