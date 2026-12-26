// A config-only bridge: makes a vehicle of another mod transportable without touching that mod.
// Numbers are read off the model: rear end, front end and half width around its origin, in metres.
class CfgPatches
{
    class MyServer_DICore_Bridge
    {
        requiredAddons[]={"DI_Core","DZ_Vehicles_Wheeled"};
    };
};
class CfgDICore
{
    class Machines
    {
        // Every colour of the vanilla ADA 4x4 inherits this entry.
        class OffroadHatchback
        {
            size[]={-1.85,1.95,0.85};
        };
    };
};
