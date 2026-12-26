class CfgPatches
{
    class DI_Core
    {
        units[]={"HH_Front","HH_Front_Ruined","HH_Dual","HH_Dual_Ruined"};
        weapons[]={};
        requiredVersion=0.1;
        // Core knows no equipment pack. Packs require DI_Core, never the other way round.
        requiredAddons[]={"DZ_Data","DZ_Scripts","DZ_Vehicles_Wheeled","DZ_Vehicles_Parts","DZ_Gear_Containers","DZ_Sounds_Effects"};
    };
    // The hitch interface came with the first trailers under this name. Packs may still require it.
    class DI_Hitch { units[]={}; weapons[]={}; requiredVersion=0.1; requiredAddons[]={"DZ_Data","DZ_Scripts","DZ_Vehicles_Wheeled"}; };
};

class CfgMods
{
    class DI_Core
    {
        dir="di_core";
        type="mod";
        name="DayZ Industrial Core"; author="DayZ Industrial"; version="2.0.0";
        dependencies[]={"Game","World","Mission"};
        inputs="di_core/inputs.xml";
        class defs
        {
            class gameScriptModule { value=""; files[]={"di_core/scripts/3_Game"}; };
            class worldScriptModule { value=""; files[]={"di_core/scripts/4_World"}; };
            class missionScriptModule { value=""; files[]={"di_core/scripts/5_Mission"}; };
        };
    };
};

class CfgSlots
{
    class Slot_HF_Load { name="HF_Load"; displayName="Fork carriage"; selection="hf_load"; };
    class Slot_HF_Load_2 { name="HF_Load_2"; displayName="Fork carriage, second load"; selection="hf_load_2"; };
    class Slot_HF_Load_3 { name="HF_Load_3"; displayName="Fork carriage, third load"; selection="hf_load_3"; };
    class Slot_HF_Stack { name="HF_Stack"; displayName="Stacked load"; selection="hf_stack"; };
    class Slot_HF_Bay_1 { name="HF_Bay_1"; displayName="Cargo bay 1"; selection="hf_bay_1"; };
    class Slot_HF_Bay_2 { name="HF_Bay_2"; displayName="Cargo bay 2"; selection="hf_bay_2"; };
    class Slot_HF_Bay_3 { name="HF_Bay_3"; displayName="Cargo bay 3"; selection="hf_bay_3"; };
    class Slot_HF_Bay_4 { name="HF_Bay_4"; displayName="Cargo bay 4"; selection="hf_bay_4"; };
    class Slot_HF_Bay_5 { name="HF_Bay_5"; displayName="Cargo bay 5"; selection="hf_bay_5"; };
    class Slot_HF_Bay_6 { name="HF_Bay_6"; displayName="Cargo bay 6"; selection="hf_bay_6"; };
    class Slot_HF_Bay_7 { name="HF_Bay_7"; displayName="Cargo bay 7"; selection="hf_bay_7"; };
    class Slot_HF_Bay_8 { name="HF_Bay_8"; displayName="Cargo bay 8"; selection="hf_bay_8"; };
    class Slot_HF_Bay_1_2 { name="HF_Bay_1_2"; displayName="Cargo bay 1, level 2"; selection="hf_bay_1_2"; };
    class Slot_HF_Bay_1_3 { name="HF_Bay_1_3"; displayName="Cargo bay 1, level 3"; selection="hf_bay_1_3"; };
    class Slot_HF_Bay_2_2 { name="HF_Bay_2_2"; displayName="Cargo bay 2, level 2"; selection="hf_bay_2_2"; };
    class Slot_HF_Bay_2_3 { name="HF_Bay_2_3"; displayName="Cargo bay 2, level 3"; selection="hf_bay_2_3"; };
    class Slot_HF_Bay_3_2 { name="HF_Bay_3_2"; displayName="Cargo bay 3, level 2"; selection="hf_bay_3_2"; };
    class Slot_HF_Bay_3_3 { name="HF_Bay_3_3"; displayName="Cargo bay 3, level 3"; selection="hf_bay_3_3"; };
    class Slot_HF_Bay_4_2 { name="HF_Bay_4_2"; displayName="Cargo bay 4, level 2"; selection="hf_bay_4_2"; };
    class Slot_HF_Bay_4_3 { name="HF_Bay_4_3"; displayName="Cargo bay 4, level 3"; selection="hf_bay_4_3"; };
    class Slot_HF_Bay_5_2 { name="HF_Bay_5_2"; displayName="Cargo bay 5, level 2"; selection="hf_bay_5_2"; };
    class Slot_HF_Bay_5_3 { name="HF_Bay_5_3"; displayName="Cargo bay 5, level 3"; selection="hf_bay_5_3"; };
    class Slot_HF_Bay_6_2 { name="HF_Bay_6_2"; displayName="Cargo bay 6, level 2"; selection="hf_bay_6_2"; };
    class Slot_HF_Bay_6_3 { name="HF_Bay_6_3"; displayName="Cargo bay 6, level 3"; selection="hf_bay_6_3"; };
    class Slot_HF_Bay_7_2 { name="HF_Bay_7_2"; displayName="Cargo bay 7, level 2"; selection="hf_bay_7_2"; };
    class Slot_HF_Bay_7_3 { name="HF_Bay_7_3"; displayName="Cargo bay 7, level 3"; selection="hf_bay_7_3"; };
    class Slot_HF_Bay_8_2 { name="HF_Bay_8_2"; displayName="Cargo bay 8, level 2"; selection="hf_bay_8_2"; };
    class Slot_HF_Bay_8_3 { name="HF_Bay_8_3"; displayName="Cargo bay 8, level 3"; selection="hf_bay_8_3"; };
    class Slot_HH_Wheel_1_1 { name="HH_Wheel_1_1"; displayName="Front left steer wheel"; selection="wheel_1_1"; ghostIcon="wheel"; };
    class Slot_HH_Wheel_2_1 { name="HH_Wheel_2_1"; displayName="Front right steer wheel"; selection="wheel_2_1"; ghostIcon="wheel"; };
    class Slot_HH_Wheel_1_2 { name="HH_Wheel_1_2"; displayName="Rear left dual wheel"; selection="wheel_1_2"; ghostIcon="wheel"; };
    class Slot_HH_Wheel_2_2 { name="HH_Wheel_2_2"; displayName="Rear right dual wheel"; selection="wheel_2_2"; ghostIcon="wheel"; };
};
class CfgNonAIVehicles
{
    class ProxyAttachment;
    class ProxyVehiclePart;
    // The places of freight in a model: hf_load on a fork carriage, hf_cargo in a bay or on top of a load.
    class ProxyHF_Load: ProxyAttachment { scope=2; model="\di_core\hf_load.p3d"; inventorySlot[]={"HF_Load","HF_Load_2","HF_Load_3"}; };
    class ProxyHF_Cargo: ProxyAttachment
    {
        scope=2;
        model="\di_core\hf_cargo.p3d";
        inventorySlot[]={"HF_Stack","HF_Bay_1","HF_Bay_2","HF_Bay_3","HF_Bay_4","HF_Bay_5","HF_Bay_6","HF_Bay_7","HF_Bay_8","HF_Bay_1_2","HF_Bay_1_3","HF_Bay_2_2","HF_Bay_2_3","HF_Bay_3_2","HF_Bay_3_3","HF_Bay_4_2","HF_Bay_4_3","HF_Bay_5_2","HF_Bay_5_3","HF_Bay_6_2","HF_Bay_6_3","HF_Bay_7_2","HF_Bay_7_3","HF_Bay_8_2","HF_Bay_8_3"};
    };
    class ProxyHH_Front: ProxyVehiclePart { scope=2; model="\di_core\hauler\hh_front.p3d"; inventorySlot[]={"HH_Wheel_1_1","HH_Wheel_2_1"}; };
    class ProxyHH_Front_Ruined: ProxyVehiclePart { scope=2; model="\di_core\hauler\hh_front_ruined.p3d"; inventorySlot[]={"HH_Wheel_1_1","HH_Wheel_2_1"}; };
    class ProxyHH_Dual: ProxyVehiclePart { scope=2; model="\di_core\hauler\hh_dual.p3d"; inventorySlot[]={"HH_Wheel_1_2","HH_Wheel_2_2"}; };
    class ProxyHH_Dual_Ruined: ProxyVehiclePart { scope=2; model="\di_core\hauler\hh_dual_ruined.p3d"; inventorySlot[]={"HH_Wheel_1_2","HH_Wheel_2_2"}; };
};
class CfgVehicles
{
    class HouseNoDestruct;
    class CarScript;
    class Container_Base;
    // Drawn by each player's computer between a deck and a machine tied down on it (DIC_Chains.c).
    class DIC_ChainModel: HouseNoDestruct
    {
        scope=1;
        model="\di_core\data\dic_chain.p3d";
        class AnimationSources
        {
            class dic_slack { source="user"; initPhase=0; animPeriod=0.01; };
        };
    };
    class DIC_Trailer: CarScript
    {
        scope=0;
        fuelCapacity=1;
        fuelConsumption=1;
        class Crew
        {
            class Driver { isDriver=1; actionSel="seat_driver"; proxyPos="CrewDriver"; getInPos="pos_driver"; getInDir="pos_driver_dir"; };
            class CoDriver { isDriver=0; actionSel="seat_codriver"; proxyPos="CrewCoDriver"; getInPos="pos_codriver"; getInDir="pos_codriver_dir"; };
        };
        hiddenSelections[]={"light_left","light_right","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard"};
        class SimulationModule
        {
            drive="DRIVE_RWD";
            class Steering { maxSteeringAngle=1; increaseSpeed[]={0,1,100,1}; decreaseSpeed[]={0,1,100,1}; centeringSpeed[]={0,1,100,1}; };
            class Throttle { reactionTime=0.25; defaultThrust=0.8; gentleThrust=0.55; turboCoef=1.1; gentleCoef=0.5; };
            class Brake { pressureBySpeed[]={0,0.75,10,0.62,30,0.5,60,0.45,90,0.5,110,0.55}; gentleCoef=0.6; minPressure=0.2; reactionTime=0.3; driverless=1; };
            class Aerodynamics { frontalArea=2.4; dragCoefficient=0.6; };
            class Engine
            {
                torqueCurve[]={500,0,700,330,1000,560,1300,700,1600,720,2000,680,2400,600,2900,0};
                inertia=2.6;
                frictionTorque=120;
                rollingFriction=2.5;
                viscousFriction=1.8;
                rpmIdle=650;
                rpmMin=750;
                rpmClutch=900;
                rpmRedline=2650;
            };
            class Clutch { maxTorqueTransfer=1100; uncoupleTime=0.2; coupleTime=0.6; };
            class Gearbox { type="GEARBOX_MANUAL"; reverse=6.7; ratios[]={6.4,3.9,2.4,1.5,1.0}; };
        };
    };
    class HF_LoadBase: Container_Base
    {
        scope=0;
        inventorySlot[]={"HF_Load","HF_Load_2","HF_Load_3","HF_Stack","HF_Bay_1","HF_Bay_2","HF_Bay_3","HF_Bay_4","HF_Bay_5","HF_Bay_6","HF_Bay_7","HF_Bay_8","HF_Bay_1_2","HF_Bay_1_3","HF_Bay_2_2","HF_Bay_2_3","HF_Bay_3_2","HF_Bay_3_3","HF_Bay_4_2","HF_Bay_4_3","HF_Bay_5_2","HF_Bay_5_3","HF_Bay_6_2","HF_Bay_6_3","HF_Bay_7_2","HF_Bay_7_3","HF_Bay_8_2","HF_Bay_8_3"};
        attachments[]={"HF_Stack"};
        itemSize[]={10,10};
        weight=28000;
        physLayer="item_large";
        carveNavmesh=1;
        hfStackCapacity=1000;
        class Cargo { itemsCargoSize[]={10,50}; openable=0; allowOwnedCargoManipulation=1; };
        class DamageSystem
        {
            class GlobalHealth
            {
                class Health { hitpoints=650; healthLevels[]={{1,{}},{0.7,{}},{0.5,{}},{0.3,{}},{0,{}}}; };
            };
            class GlobalArmor
            {
                class Projectile
                {
                    class Health { damage=0.9; };
                };
                class Melee
                {
                    class Health { damage=0.7; };
                };
                class FragGrenade
                {
                    class Health { damage=1; };
                };
                class Infected
                {
                    class Health { damage=0.5; };
                };
            };
        };
    };
    class CarWheel;
    class HH_Front: CarWheel
    {
        scope=2;
        displayName="H800 Front wheel";
        descriptionShort="Medium duty hauler front assembly.";
        model="\di_core\hauler\hh_front.p3d";
        weight=69000;
        itemSize[]={8,8};
        inventorySlot[]={"HH_Wheel_1_1","HH_Wheel_2_1"};
        radius=0.47;
        width=0.268;
        radiusByDamage[]={0,0.47,0.5,0.46,0.999,0.415,1,0.375};
        tyreType=0;
        tyreGrip=1.24;
        tyreRollResistance=0.017;
        tyreOffroadResistance=1.65;
        tyreRoughness=1;
        tyreLongitudinalFriction=1.4;
        tyreLateralFriction=1.65;
        repairableWithKits[]={6};
        repairCosts[]={30};
        rotationFlags=8;
        class DamageSystem
        {
            class GlobalHealth
            {
                class Health { hitpoints=275; healthLevels[]={{1,{}},{0.7,{}},{0.5,{}},{0.3,{}},{0,{}}}; };
            };
        };
    };
    class HH_Front_Ruined: HH_Front
    {
        scope=2;
        displayName="H800 damaged Front wheel";
        model="\di_core\hauler\hh_front_ruined.p3d";
        radius=0.375;
        radiusByDamage[]={0,0.375,1,0.375};
        tyreGrip=0.4;
        tyreRollResistance=0.31;
        tyreOffroadResistance=1.85;
        tyreRoughness=0.2;
        tyreLongitudinalFriction=0.25;
        tyreLateralFriction=4.95;
    };
    class HH_Dual: CarWheel
    {
        scope=2;
        displayName="H800 Dual wheel";
        descriptionShort="Medium duty hauler dual assembly.";
        model="\di_core\hauler\hh_dual.p3d";
        weight=138000;
        itemSize[]={8,8};
        inventorySlot[]={"HH_Wheel_1_2","HH_Wheel_2_2"};
        radius=0.47;
        width=0.564;
        radiusByDamage[]={0,0.47,0.5,0.46,0.999,0.415,1,0.375};
        tyreType=0;
        tyreGrip=1.24;
        tyreRollResistance=0.017;
        tyreOffroadResistance=1.65;
        tyreRoughness=1;
        tyreLongitudinalFriction=1.4;
        tyreLateralFriction=1.65;
        repairableWithKits[]={6};
        repairCosts[]={30};
        rotationFlags=8;
        class DamageSystem
        {
            class GlobalHealth
            {
                class Health { hitpoints=275; healthLevels[]={{1,{}},{0.7,{}},{0.5,{}},{0.3,{}},{0,{}}}; };
            };
        };
    };
    class HH_Dual_Ruined: HH_Dual
    {
        scope=2;
        displayName="H800 damaged Dual wheel";
        model="\di_core\hauler\hh_dual_ruined.p3d";
        radius=0.375;
        radiusByDamage[]={0,0.375,1,0.375};
        tyreGrip=0.4;
        tyreRollResistance=0.31;
        tyreOffroadResistance=1.85;
        tyreRoughness=0.2;
        tyreLongitudinalFriction=0.25;
        tyreLateralFriction=4.95;
    };
    class HH_Tracks: HouseNoDestruct { scope=1; model="\di_core\hauler\hh_tracks.p3d"; };
    // BEGIN vanilla views, written by tools/vanilla_views.py from the game's own config: what the driver of a towing vehicle
    // sees in place of a vanilla car tied down on the trailer. The models and materials are the game's.
    class DI_View_nivawheel: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\proxy\nivawheel.p3d"; };
    class DI_View_nivawheel_destroyed: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\proxy\nivawheel_destroyed.p3d"; };
    class DI_View_nivadoors_driver: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\proxy\nivadoors_driver.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\OffroadHatchback\data\green\niva_door.rvmat"}; };
    class DI_View_nivadoors_codriver: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\proxy\nivadoors_codriver.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\OffroadHatchback\data\green\niva_door.rvmat"}; };
    class DI_View_nivadoors_hood: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\proxy\nivadoors_hood.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\OffroadHatchback\data\green\niva_hood.rvmat"}; };
    class DI_View_nivadoors_trunk: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\proxy\nivadoors_trunk.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\OffroadHatchback\data\green\niva_trunk.rvmat"}; };
    class DI_View_offroadhatchback: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroadhatchback\offroadhatchback.p3d"; hiddenSelections[]={"light_left","light_right","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","dmgZone_chassis","dmgZone_front","dmgZone_back","dmgZone_roof","dmgZone_fender_1_1","dmgZone_fender_1_2","dmgZone_fender_2_1","dmgZone_fender_2_2"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat","dz\vehicles\wheeled\offroadhatchback\data\green\niva_body.rvmat"}; class AnimationSources { class damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.4857; }; class damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.4857; }; class damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.4002; }; class damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.4002; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_sedanwheel: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedanwheel.p3d"; };
    class DI_View_sedanwheel_destroyed: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedanwheel_destroyed.p3d"; };
    class DI_View_sedandoors_driver: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedandoors_driver.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; };
    class DI_View_sedandoors_codriver: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedandoors_codriver.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; };
    class DI_View_sedandoors_cargo1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedandoors_cargo1.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; };
    class DI_View_sedandoors_cargo2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedandoors_cargo2.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; };
    class DI_View_sedanhood: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedanhood.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; };
    class DI_View_sedantrunk: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\proxy\sedantrunk.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; };
    class DI_View_civiliansedan: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\civiliansedan\civiliansedan.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","dmgZone_chassis","dmgZone_front","dmgZone_back","dmgZone_roof","dmgZone_fender_1_1","dmgZone_fender_1_2","dmgZone_fender_2_1","dmgZone_fender_2_2"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat","dz\vehicles\wheeled\civiliansedan\data\civiliansedan_cr.rvmat","dz\vehicles\wheeled\civiliansedan\data\civiliansedan_cr.rvmat","dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat","dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat","dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat","dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat","dz\vehicles\wheeled\civiliansedan\data\white\civiliansedan.rvmat"}; class AnimationSources { class DoorsCargo1 { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCargo2 { source="user"; animPeriod=0.01; initPhase=0; }; class damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.4857; }; class damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.4857; }; class damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.5936; }; class damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.5936; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_hatchback_02_wheel: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_wheel.p3d"; };
    class DI_View_hatchback_02_wheel_ruined: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_wheel_ruined.p3d"; };
    class DI_View_hatchback_02_door_1_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_door_1_1.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\hatchback_02\data\red\hatchback_02_frontdoor.rvmat"}; };
    class DI_View_hatchback_02_door_2_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_door_2_1.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\hatchback_02\data\red\hatchback_02_frontdoor.rvmat"}; };
    class DI_View_hatchback_02_door_1_2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_door_1_2.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\hatchback_02\data\red\hatchback_02_backdoor.rvmat"}; };
    class DI_View_hatchback_02_door_2_2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_door_2_2.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\hatchback_02\data\red\hatchback_02_backdoor.rvmat"}; };
    class DI_View_hatchback_02_hood: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_hood.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\hatchback_02\data\red\hatchback_02_hood.rvmat"}; };
    class DI_View_hatchback_02_trunk: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\proxy\hatchback_02_trunk.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\hatchback_02\data\hatchback_02_trunk.rvmat"}; };
    class DI_View_hatchback_02: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\hatchback_02\hatchback_02.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","camo_chassi"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\hatchback_02\data\red\hatchback_02_body.rvmat"}; class AnimationSources { class DoorsCargo1 { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCargo2 { source="user"; animPeriod=0.01; initPhase=0; }; class damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.5; }; class damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.5; }; class damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.5; }; class damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.5; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_sedan_02_wheel: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_wheel.p3d"; };
    class DI_View_sedan_02_wheel_ruined: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_wheel_ruined.p3d"; };
    class DI_View_sedan_02_door_1_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_door_1_1.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_door_fore.rvmat"}; };
    class DI_View_sedan_02_door_2_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_door_2_1.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_door_fore.rvmat"}; };
    class DI_View_sedan_02_door_1_2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_door_1_2.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_door_aft.rvmat"}; };
    class DI_View_sedan_02_door_2_2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_door_2_2.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_door_aft.rvmat"}; };
    class DI_View_sedan_02_hood: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_hood.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_hood.rvmat"}; };
    class DI_View_sedan_02_trunk: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\proxy\sedan_02_trunk.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_trunk.rvmat"}; };
    class DI_View_sedan_02: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\sedan_02\sedan_02.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","dmgZone_chassis","dmgZone_front","dmgZone_back","dmgZone_roof","dmgZone_fender_1_1","dmgZone_fender_1_2","dmgZone_fender_2_1","dmgZone_fender_2_2"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\offroadhatchback\data\offroadhatchback_lights.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat","dz\vehicles\wheeled\sedan_02\data\yellow\sedan_02_body.rvmat"}; class AnimationSources { class DoorsCargo1 { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCargo2 { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_truck_01_wheel: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_wheel.p3d"; };
    class DI_View_truck_01_wheel_ruined: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_wheel_ruined.p3d"; };
    class DI_View_truck_01_wheeldouble: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_wheeldouble.p3d"; };
    class DI_View_truck_01_wheeldouble_ruined: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_wheeldouble_ruined.p3d"; };
    class DI_View_truck_01_door_1_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_door_1_1.p3d"; hiddenSelections[]={"dmgZone_doors","dmgZone_doors_inside"}; hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)"}; };
    class DI_View_truck_01_door_2_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_door_2_1.p3d"; hiddenSelections[]={"dmgZone_doors","dmgZone_doors_inside"}; hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)"}; };
    class DI_View_truck_01_hood: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\proxy\truck_01_hood.p3d"; hiddenSelections[]={"dmgZone_doors","camo_door"}; hiddenSelectionsTextures[]={"#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)"}; };
    class DI_View_truck_01_covered: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\truck_01_covered.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","dmgZone_chassis","dmgZone_front","dmgZone_back","dmgZone_roof","dmgZone_fueltank","dmgZone_fender_1_1","dmgZone_fender_1_2","dmgZone_fender_2_1","dmgZone_fender_2_2","dmgZone_wood","cabine_interior"}; hiddenSelectionsTextures[]={"","","","","","","","","","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)"}; class AnimationSources { class WheelSidePlate1 { source="user"; animPeriod=0.01; initPhase=0; }; class WheelSidePlate2 { source="user"; animPeriod=0.01; initPhase=0; }; class Damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.4828; }; class Damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.4828; }; class Damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_1_3 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_2_3 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_truck_01_chassis: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\truck_01_chassis.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","dmgZone_chassis","dmgZone_front","dmgZone_back","dmgZone_roof","dmgZone_fueltank","dmgZone_fender_1_1","dmgZone_fender_1_2","dmgZone_fender_2_1","dmgZone_fender_2_2","dmgZone_wood","cabine_interior"}; hiddenSelectionsTextures[]={"","","","","","","","","","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)"}; class AnimationSources { class WheelSidePlate1 { source="user"; animPeriod=0.01; initPhase=0; }; class WheelSidePlate2 { source="user"; animPeriod=0.01; initPhase=0; }; class Damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.4828; }; class Damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.4828; }; class Damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_1_3 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_2_3 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_truck_01_cargo: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\truck_01\truck_01_cargo.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","dmgZone_chassis","dmgZone_front","dmgZone_back","dmgZone_roof","dmgZone_fueltank","dmgZone_fender_1_1","dmgZone_fender_1_2","dmgZone_fender_2_1","dmgZone_fender_2_2","dmgZone_wood","cabine_interior"}; hiddenSelectionsTextures[]={"","","","","","","","","","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)","#(argb,8,8,3)color(0.521569,0.427451,0.054902,1.0,co)"}; class AnimationSources { class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class WheelSidePlate1 { source="user"; animPeriod=0.01; initPhase=0; }; class WheelSidePlate2 { source="user"; animPeriod=0.01; initPhase=0; }; class Damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.4828; }; class Damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.4828; }; class Damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_1_3 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class Damper_2_3 { source="user"; animPeriod=0.01; initPhase=0.4318; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    class DI_View_offroad_02_wheel: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_wheel.p3d"; };
    class DI_View_offroad_02_wheel_destroyed: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_wheel_destroyed.p3d"; };
    class DI_View_offroad_02_door_1_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_door_1_1.p3d"; hiddenSelections[]={"texture_roof_ext","texture_roof_int"}; hiddenSelectionsTextures[]={"","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_co.paa"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_multi.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof.rvmat"}; };
    class DI_View_offroad_02_door_2_1: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_door_2_1.p3d"; hiddenSelections[]={"texture_roof_ext","texture_roof_int"}; hiddenSelectionsTextures[]={"","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_co.paa"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_multi.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof.rvmat"}; };
    class DI_View_offroad_02_door_1_2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_door_1_2.p3d"; hiddenSelections[]={"texture_roof_ext","texture_roof_int"}; hiddenSelectionsTextures[]={"","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_co.paa"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_multi.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof.rvmat"}; };
    class DI_View_offroad_02_door_2_2: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_door_2_2.p3d"; hiddenSelections[]={"texture_roof_ext","texture_roof_int"}; hiddenSelectionsTextures[]={"","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_co.paa"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_multi.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof.rvmat"}; };
    class DI_View_offroad_02_hood: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_hood.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_base_multi.rvmat"}; };
    class DI_View_offroad_02_trunk: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\proxy\offroad_02_trunk.p3d"; hiddenSelections[]={"dmgZone_doors"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_multi.rvmat"}; };
    class DI_View_offroad_02: HouseNoDestruct { scope=1; model="\dz\vehicles\wheeled\offroad_02\offroad_02.p3d"; hiddenSelections[]={"light_1_1","light_2_1","light_brake_1_2","light_brake_2_2","light_reverse_1_2","light_reverse_2_2","light_1_2","light_2_2","light_dashboard","camo","camo_interior","camo_roof","camo_interior_roof"}; hiddenSelectionsTextures[]={"","","","","","","","","","","dz\vehicles\wheeled\offroad_02\data\offroad_02_base_co.paa","","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_co.paa"}; hiddenSelectionsMaterials[]={"dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_lights_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_gauges_e_nolight.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_base_multi.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_base.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof_multi.rvmat","dz\vehicles\wheeled\offroad_02\data\offroad_02_roof.rvmat"}; class AnimationSources { class DoorsCargo1 { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCargo2 { source="user"; animPeriod=0.01; initPhase=0; }; class damper_1_1 { source="user"; animPeriod=0.01; initPhase=0.5; }; class damper_2_1 { source="user"; animPeriod=0.01; initPhase=0.5; }; class damper_1_2 { source="user"; animPeriod=0.01; initPhase=0.5; }; class damper_2_2 { source="user"; animPeriod=0.01; initPhase=0.5; }; class DoorsDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsCoDriver { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class DoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class HideDestroyed_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_1_2 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_1 { source="user"; animPeriod=0.01; initPhase=0; }; class AnimHitWheel_2_2 { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsHood { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsTrunk { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCoDrivers { source="user"; animPeriod=0.01; initPhase=0; }; class HitDoorsCargo { source="user"; animPeriod=0.01; initPhase=0; }; }; };
    // END vanilla views
};

// Registration for vehicles whose own mod knows nothing of Core. A class is found by its
// own name or by the nearest base class listed here. A vehicle that carries a DICore class
// in its own CfgVehicles entry does not need these tables.
class CfgDICore
{
    // Vanilla. Ends and half width as measured on the game's own collision models.
    class Machines
    {
        class OffroadHatchback { size[]={-1.87,1.95,0.88}; };
        class Hatchback_02 { size[]={-1.94,2.12,0.88}; };
        class Sedan_02 { size[]={-2.2,2.14,0.88}; };
        class CivilianSedan { size[]={-2.45,2.46,0.95}; };
        class Offroad_02 { size[]={-2.53,2.29,1.07}; };
        class Truck_01_Base { size[]={-4.1,2.78,1.18}; };
    };
    // BEGIN vanilla table
    class Views
    {
        class HatchbackWheel { view="DI_View_nivawheel"; };
        class HatchbackWheel_Ruined { view="DI_View_nivawheel_destroyed"; };
        class HatchbackDoors_Driver { view="DI_View_nivadoors_driver"; };
        class HatchbackDoors_CoDriver { view="DI_View_nivadoors_codriver"; };
        class HatchbackHood { view="DI_View_nivadoors_hood"; };
        class HatchbackTrunk { view="DI_View_nivadoors_trunk"; };
        class OffroadHatchback { view="DI_View_offroadhatchback"; };
        class CivSedanWheel { view="DI_View_sedanwheel"; };
        class CivSedanWheel_Ruined { view="DI_View_sedanwheel_destroyed"; };
        class CivSedanDoors_Driver { view="DI_View_sedandoors_driver"; };
        class CivSedanDoors_CoDriver { view="DI_View_sedandoors_codriver"; };
        class CivSedanDoors_BackLeft { view="DI_View_sedandoors_cargo1"; };
        class CivSedanDoors_BackRight { view="DI_View_sedandoors_cargo2"; };
        class CivSedanHood { view="DI_View_sedanhood"; };
        class CivSedanTrunk { view="DI_View_sedantrunk"; };
        class CivilianSedan { view="DI_View_civiliansedan"; };
        class Hatchback_02_Wheel { view="DI_View_hatchback_02_wheel"; };
        class Hatchback_02_Wheel_Ruined { view="DI_View_hatchback_02_wheel_ruined"; };
        class Hatchback_02_Door_1_1 { view="DI_View_hatchback_02_door_1_1"; };
        class Hatchback_02_Door_2_1 { view="DI_View_hatchback_02_door_2_1"; };
        class Hatchback_02_Door_1_2 { view="DI_View_hatchback_02_door_1_2"; };
        class Hatchback_02_Door_2_2 { view="DI_View_hatchback_02_door_2_2"; };
        class Hatchback_02_Hood { view="DI_View_hatchback_02_hood"; };
        class Hatchback_02_Trunk { view="DI_View_hatchback_02_trunk"; };
        class Hatchback_02 { view="DI_View_hatchback_02"; };
        class Sedan_02_Wheel { view="DI_View_sedan_02_wheel"; };
        class Sedan_02_Wheel_Ruined { view="DI_View_sedan_02_wheel_ruined"; };
        class Sedan_02_Door_1_1 { view="DI_View_sedan_02_door_1_1"; };
        class Sedan_02_Door_2_1 { view="DI_View_sedan_02_door_2_1"; };
        class Sedan_02_Door_1_2 { view="DI_View_sedan_02_door_1_2"; };
        class Sedan_02_Door_2_2 { view="DI_View_sedan_02_door_2_2"; };
        class Sedan_02_Hood { view="DI_View_sedan_02_hood"; };
        class Sedan_02_Trunk { view="DI_View_sedan_02_trunk"; };
        class Sedan_02 { view="DI_View_sedan_02"; };
        class Truck_01_Wheel { view="DI_View_truck_01_wheel"; };
        class Truck_01_Wheel_Ruined { view="DI_View_truck_01_wheel_ruined"; };
        class Truck_01_WheelDouble { view="DI_View_truck_01_wheeldouble"; };
        class Truck_01_WheelDouble_Ruined { view="DI_View_truck_01_wheeldouble_ruined"; };
        class Truck_01_Door_1_1 { view="DI_View_truck_01_door_1_1"; };
        class Truck_01_Door_2_1 { view="DI_View_truck_01_door_2_1"; };
        class Truck_01_Hood { view="DI_View_truck_01_hood"; };
        class Truck_01_Covered { view="DI_View_truck_01_covered"; };
        class Truck_01_Chassis { view="DI_View_truck_01_chassis"; };
        class Truck_01_Cargo { view="DI_View_truck_01_cargo"; };
        class Offroad_02_Wheel { view="DI_View_offroad_02_wheel"; };
        class Offroad_02_Wheel_Ruined { view="DI_View_offroad_02_wheel_destroyed"; };
        class Offroad_02_Door_1_1 { view="DI_View_offroad_02_door_1_1"; };
        class Offroad_02_Door_2_1 { view="DI_View_offroad_02_door_2_1"; };
        class Offroad_02_Door_1_2 { view="DI_View_offroad_02_door_1_2"; };
        class Offroad_02_Door_2_2 { view="DI_View_offroad_02_door_2_2"; };
        class Offroad_02_Hood { view="DI_View_offroad_02_hood"; };
        class Offroad_02_Trunk { view="DI_View_offroad_02_trunk"; };
        class Offroad_02 { view="DI_View_offroad_02"; };
    };
    // END vanilla table
    class Decks {};
    class Parts {};
};

// Towing positions of vehicles whose own mod states none: by class or base class.
class CfgDIHitchAdapters {};

class CfgSoundShaders
{
    class HF_Hydraulic_Shader { samples[]={{"di_core\sounds\hydraulic",1}}; range=38; volume=0.68; rangeCurve[]={{0,1},{5,0.78},{16,0.26},{38,0}}; };
    class HF_Reverse_Shader { samples[]={{"di_core\sounds\reverse",1}}; range=46; volume=0.37; rangeCurve[]={{0,1},{5,0.9},{22,0.25},{46,0}}; };
    class HF_Axle_Shader
    {
        samples[]={{"di_core\sounds\axle",1}};
        range=36;
        volume="0.61 * (speed factor [0.1, 3.5])";
        frequency="0.52 + 0.60 * (speed factor [0, 5])";
        rangeCurve[]={{0,1},{7,0.62},{36,0}};
    };
};
class CfgSoundSets
{
    class HF_Hydraulic_SoundSet
    {
        soundShaders[]={"HF_Hydraulic_Shader"};
        sound3DProcessingType="Vehicle_Ext_3DProcessingType";
        distanceFilter="softVehiclesDistanceFreqAttenuationFilter";
        volumeCurve="defaultAmpAttenuationCurve";
        volumeFactor=1;
        spatial=1;
        loop=1;
    };
    class HF_Reverse_SoundSet: HF_Hydraulic_SoundSet { soundShaders[]={"HF_Reverse_Shader"}; };
    class HF_Axle_SoundSet: HF_Hydraulic_SoundSet { soundShaders[]={"HF_Axle_Shader"}; };
};
