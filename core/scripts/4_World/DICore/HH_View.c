// How a machine secured on a deck is drawn for the driver of the towing vehicle.
// A static copy stands in for it there, because the real one is shown late. Every
// machine and every part that shows on it names its own copy in config.cpp:
//     hhView="My_Machine_DeckView";
// a static class with the same model, the same hiddenSelections[] and the animation
// sources to follow. Vanilla vehicles cannot name one; CfgDICore Views does it for them.
// Nothing here knows a machine by name. A machine without a copy is not replaced: its
// driver sees the real one, which trails behind on the road.
class HH_View
{
    static string Kind(EntityAI source)
    {
        if (!source)
            return "";
        return DIC_Registry.View(source.GetType());
    }

    // Animation sources the copy follows: all it declares.
    static TStringArray Keys(string kind)
    {
        TStringArray keys = new TStringArray;
        string path = "CfgVehicles " + kind + " AnimationSources";
        int count = g_Game.ConfigGetChildrenCount(path);
        for (int i = 0; i < count; i++)
        {
            string key;
            if (g_Game.ConfigGetChildName(path, i, key))
                keys.Insert(key);
        }
        return keys;
    }

    static void Pose(EntityAI source, EntityAI model, TStringArray keys)
    {
        foreach (string key : keys)
        {
            float phase = source.GetAnimationPhase(key);
            if (Math.AbsFloat(model.GetAnimationPhase(key) - phase) > 0.0005)
                model.SetAnimationPhase(key, phase);
        }
    }

    // Livery, lamps and damage. DayZ may report a livery from config.cpp as "".
    static void Paint(EntityAI source, EntityAI model)
    {
        TStringArray names = new TStringArray;
        TStringArray paints = new TStringArray;
        model.ConfigGetTextArray("hiddenSelections", names);
        source.ConfigGetTextArray("hiddenSelectionsTextures", paints);
        // Vanilla cars take their colour from materials.
        TStringArray coats = new TStringArray;
        source.ConfigGetTextArray("hiddenSelectionsMaterials", coats);
        for (int i = 0; i < names.Count(); i++)
        {
            string texture = source.GetObjectTexture(i);
            string material = source.GetObjectMaterial(i);
            if (texture == "" && i < paints.Count())
                texture = paints[i];
            if (material == "" && i < coats.Count())
                material = coats[i];
            if (texture != "" && model.GetObjectTexture(i) != texture)
                model.SetObjectTexture(i, texture);
            if (material != "" && model.GetObjectMaterial(i) != material)
                model.SetObjectMaterial(i, material);
        }
    }
}
