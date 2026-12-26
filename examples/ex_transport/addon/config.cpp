// Example addon for DayZ Industrial Core. No scripts: a trailer and two vanilla vehicles take part in Core by configuration alone. It needs Core, not any equipment pack.
class CfgPatches
{
    class EX_Transport
    {
        units[]={"EX_Trailer","EX_Wheel","EX_Wheel_Ruined"};
        weapons[]={};
        requiredVersion=0.1;
        requiredAddons[]={"DI_Core","DZ_Data","DZ_Vehicles_Wheeled","DZ_Vehicles_Parts"};
    };
};
class CfgMods
{
    class EX_Transport { dir="ex_transport"; name="Example transport for DayZ Industrial Core"; type="mod"; version="1.0"; };
};

// 1. A VEHICLE OF ANOTHER MOD, here vanilla's own truck, becomes a towing vehicle. Its mod is not touched.
class CfgDIHitchAdapters
{
    class Truck_01_Base
    {
        class Rear { type="pintle"; point[]={0,0.85,-4.17}; maxTowKg=9000; maxNoseKg=1500; yawLimit=50; services[]={"brake","lights"}; };
    };
};
// The vanilla cars can be carried already: Core lists them. A car of another mod is added like this:
// class CfgDICore { class Machines { class SomeMod_Car { size[]={-2.1,2.2,0.9}; }; }; };

class CfgSlots
{
    class Slot_EX_Wheel_1_1 { name="EX_Wheel_1_1"; displayName="Trailer wheel"; selection="wheel_1_1"; ghostIcon="wheel"; };
    class Slot_EX_Wheel_1_2 { name="EX_Wheel_1_2"; displayName="Trailer wheel"; selection="wheel_1_2"; ghostIcon="wheel"; };
    class Slot_EX_Wheel_2_1 { name="EX_Wheel_2_1"; displayName="Trailer wheel"; selection="wheel_2_1"; ghostIcon="wheel"; };
    class Slot_EX_Wheel_2_2 { name="EX_Wheel_2_2"; displayName="Trailer wheel"; selection="wheel_2_2"; ghostIcon="wheel"; };
};
class CfgNonAIVehicles
{
    class ProxyVehiclePart;
    class Proxyex_wheel: ProxyVehiclePart { scope=2; model="\ex_transport\ex_wheel.p3d"; inventorySlot[]={"EX_Wheel_1_1","EX_Wheel_1_2","EX_Wheel_2_1","EX_Wheel_2_2"}; };
};
class CfgVehicles
{
    class HouseNoDestruct;
    // What the driver of the towing vehicle sees: the same models without physics or script.
    class EX_TrailerView: HouseNoDestruct
    {
        scope=1;
        model="\ex_transport\ex_trailer.p3d";
        class AnimationSources { class ex_ramp { source="user"; initPhase=0; animPeriod=0.01; }; class ex_jack { source="user"; initPhase=0; animPeriod=0.01; }; };
    };
    class EX_WheelView: HouseNoDestruct { scope=1; model="\ex_transport\ex_wheel.p3d"; };

    class CarWheel;
    class EX_Wheel: CarWheel
    {
        scope=2;
        hhView="EX_WheelView";
        displayName="Example trailer wheel";
        descriptionShort="Single trailer wheel.";
        model="\ex_transport\ex_wheel.p3d";
        weight=45000;
        itemSize[]={6,6};
        rotationFlags=8;
        inventorySlot[]={"EX_Wheel_1_1","EX_Wheel_1_2","EX_Wheel_2_1","EX_Wheel_2_2"};
        radius=0.34;
        width=0.22;
        radiusByDamage[]={0,0.34,0.5,0.33,0.999,0.3,1,0.26};
        tyreType=0;
        tyreGrip=1.2;
        tyreRollResistance=0.02;
        tyreOffroadResistance=1.6;
        tyreRoughness=1;
        tyreLongitudinalFriction=1.35;
        tyreLateralFriction=1.6;
        class DamageSystem { class GlobalHealth { class Health { hitpoints=400; healthLevels[]={{1,{}},{0.7,{}},{0.5,{}},{0.3,{}},{0,{}}}; }; }; };
    };
    // DayZ asks for this partner of every wheel by name.
    class EX_Wheel_Ruined: EX_Wheel
    {
        displayName="Example trailer wheel, ruined";
        radiusByDamage[]={0,0.26,1,0.26};
        tyreGrip=0.4;
        tyreRollResistance=0.31;
    };

    // 2. A TRAILER. The base class brings coupling, brakes, restraints, freight and saving.
    class CarScript;
    class DIC_Trailer: CarScript { class SimulationModule; };
    class EX_Trailer: DIC_Trailer
    {
        scope=2;
        displayName="Example flat trailer";
        descriptionShort="Tandem flat trailer with a pintle ring, a folding ramp and two pallet places.";
        model="\ex_transport\ex_trailer.p3d";
        diTowView="EX_TrailerView";
        attachments[]={"EX_Wheel_1_1","EX_Wheel_1_2","EX_Wheel_2_1","EX_Wheel_2_2","HF_Bay_1","HF_Bay_2"};
        // What an admin spawn puts on it.
        dicParts[]={"EX_Wheel","EX_Wheel","EX_Wheel","EX_Wheel"};
        class GUIInventoryAttachmentsProps
        {
            class Chassis { name="Running gear"; icon="set:dayz_inventory image:cat_vehicle_chassis"; attachmentSlots[]={"EX_Wheel_1_1","EX_Wheel_1_2","EX_Wheel_2_1","EX_Wheel_2_2"}; };
        };
        class Cargo { itemsCargoSize[]={10,5}; openable=0; allowOwnedCargoManipulation=1; };
        class AnimationSources { class ex_ramp { source="user"; initPhase=0; animPeriod=0.01; }; class ex_jack { source="user"; initPhase=0; animPeriod=0.01; }; };
        // What it couples to, where its ring is, and the middle of its axles.
        class DI_Coupler { accepts[]={"pintle"}; memoryPoint="ex_eye"; point[]={0,1,4.75}; heightMin=0.85; heightMax=1.22; capture=0.35; yawLimit=60; axle=-0.85; };
        // Its deck for machines: floor height, usable area, kilograms, how many.
        class DICore { class Deck { floor=0.8; zone[]={-3.0,3.0,1.2}; capacity=5500; most=2; }; };
        // Its places for freight.
        class HF_CargoBays
        {
            class Left { slot="HF_Bay_1"; memoryPoint="hf_bay_1"; yaw=90; maxMass=1000; maxHeight=1.8; };
            class Right { slot="HF_Bay_2"; memoryPoint="hf_bay_2"; yaw=90; maxMass=1000; maxHeight=1.8; };
        };
        class DIC_Jack { source="ex_jack"; shape="ex_jack"; };
        class DIC_Ramp { source="ex_ramp"; seconds=3; point="ex_ramp"; shapes[]={"ex_ramp_left","ex_ramp_right"}; };
        class SimulationModule: SimulationModule
        {
            class Axles
            {
                class Front
                {
                    maxBrakeTorque=6000; maxHandbrakeTorque=7000; wheelHubMass=20; wheelHubRadius=0.1;
                    class Differential { ratio=4.88; type="DIFFERENTIAL_OPEN"; };
                    class Suspension { stiffness=300000; compression=12000; damping=17000; travelMaxUp=0.06; travelMaxDown=0.06; };
                    class Wheels
                    {
                        class Left { wheelHub="wheel_1_1_damper_land"; inventorySlot="EX_Wheel_1_1"; animTurn="turnfrontleft"; animRotation="wheelfrontleft"; animDamper="damper_1_1"; };
                        class Right { wheelHub="wheel_2_1_damper_land"; inventorySlot="EX_Wheel_2_1"; animTurn="turnfrontright"; animRotation="wheelfrontright"; animDamper="damper_2_1"; };
                    };
                };
                class Rear
                {
                    maxBrakeTorque=6000; maxHandbrakeTorque=7000; wheelHubMass=20; wheelHubRadius=0.1;
                    class Differential { ratio=4.88; type="DIFFERENTIAL_OPEN"; };
                    class Suspension { stiffness=300000; compression=12000; damping=17000; travelMaxUp=0.06; travelMaxDown=0.06; };
                    class Wheels
                    {
                        class Left { wheelHub="wheel_1_2_damper_land"; inventorySlot="EX_Wheel_1_2"; animTurn="turnbackleft"; animRotation="wheelbackleft"; animDamper="damper_1_2"; };
                        class Right { wheelHub="wheel_2_2_damper_land"; inventorySlot="EX_Wheel_2_2"; animTurn="turnbackright"; animRotation="wheelbackright"; animDamper="damper_2_2"; };
                    };
                };
            };
        };
        class DamageSystem
        {
            class GlobalHealth { class Health { hitpoints=2200; healthLevels[]={{1,{}},{0.7,{}},{0.5,{}},{0.3,{}},{0,{}}}; }; };
            class DamageZones
            {
                class Chassis { class Health { hitpoints=2000; transferToGlobalCoef=0.7; }; displayName="Frame"; componentNames[]={"dmgzone_chassis"}; memoryPoints[]={"dmgzone_chassis"}; fatalInjuryCoef=-1; };
                class Engine { class Health { hitpoints=800; transferToGlobalCoef=0; }; displayName="Toolbox"; componentNames[]={"dmgzone_engine"}; memoryPoints[]={"dmgzone_engine"}; fatalInjuryCoef=-1; };
                class FuelTank { class Health { hitpoints=800; transferToGlobalCoef=0; }; displayName="Toolbox"; componentNames[]={"dmgzone_fueltank"}; memoryPoints[]={"dmgzone_fueltank"}; fatalInjuryCoef=-1; };
            };
        };
    };

    // Freight of your own: see examples/ex_freight.
};
