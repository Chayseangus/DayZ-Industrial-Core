// Help at large carriers. The lifter's own transfer always runs first. Only when that refuses:
//  * Pick up: freight in a bay whose carrier's centre is more than 3 m from the forks. Look
//    again at bays within 8 m, the distance used for setting freight down.
//  * Set down: accept 30 cm and 15 degrees instead of 10 cm and 10 degrees over a bay or
//    stack. The load goes to the exact place, after all checks of height, weight, stacking,
//    carrier state and free space.
class DI_FreightHelp
{
    static const float REACH = 8.0;
    static const float ASIDE = 0.30;
    static const float TURN = 15.0;

    static string Try(DIC_Lifter truck, float height, float tilt, string message)
    {
        vector attitude = truck.GetOrientation();
        if (HF_Mechanics.Stance(GetVelocity(truck).Length() * 3.6, attitude[1], attitude[2]) != 0)
            return message;
        vector anchor = HF_Freight.Anchor(truck, height, tilt);
        vector side;
        vector up;
        vector forward;
        HF_Freight.Axes(truck, tilt, side, up, forward);
        HF_LoadBase carried = HF_LoadBase.Cast(truck.FindAttachmentBySlotName("HF_Load"));
        if (carried)
            return Stow(truck, carried, anchor, side, up, forward, message);
        return Pick(truck, anchor, side, up, forward, HF_Mechanics.FloorSlack(height, tilt), message);
    }

    protected static string Pick(DIC_Lifter truck, vector anchor, vector side, vector up, vector forward, float slack, string message)
    {
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        g_Game.GetObjectsAtPosition3D(anchor, REACH, nearby, proxies);
        array<HF_LoadBase> loads = new array<HF_LoadBase>;
        foreach (Object obj : nearby)
        {
            CarScript deck = CarScript.Cast(obj);
            if (!deck || deck.IsPendingDeletion() || DIC_Lifter.Cast(deck))
                continue;
            int bays = HF_Freight.BayCount(deck);
            for (int i = 0; i < bays; i++)
                HF_Freight.Chain(HF_LoadBase.Cast(deck.FindAttachmentBySlotName(HF_Freight.BaySlot(deck, i))), loads);
        }
        HF_LoadBase found;
        HF_LoadBase best;
        float bestScore = 1000;
        foreach (HF_LoadBase load : loads)
        {
            if (load.IsPendingDeletion() || load.IsHologram())
                continue;
            vector offset;
            vector angles;
            int code = HF_Freight.Measure(load, anchor, side, up, forward, slack, offset, angles);
            if (Math.AbsFloat(offset[0]) > 0.9 || offset[2] < -0.7 || offset[2] > 1.6 || Math.AbsFloat(offset[1]) > 1.2)
                continue;
            if (code == 0 && !load.IsRuined())
            {
                if (found)
                    return "Two loads are in reach of the forks. Separate them first.";
                found = load;
            }
            float score = HF_Freight.Score(offset, angles, slack);
            if (score < bestScore)
            {
                bestScore = score;
                best = load;
            }
        }
        if (found)
            return Take(truck, found);
        if (!best || message != "No load in front of the forks.")
            return message;
        if (best.IsRuined())
            return "This load is ruined and cannot be lifted.";
        return HF_Freight.Advice(best, anchor, side, up, forward, slack);
    }

    protected static string Take(DIC_Lifter truck, HF_LoadBase load)
    {
        if (HF_Freight.Mass(load) > HF_Mechanics.Capacity())
            return "This load weighs " + HF_Freight.Kg(HF_Freight.Mass(load)) + ". The HF 25 lifts up to " + HF_Freight.Kg(HF_Mechanics.Capacity()) + ".";
        HF_LoadBase root = HF_Freight.Bottom(load);
        EntityAI holder = root.GetHierarchyParent();
        if (!holder || !holder.CanReleaseAttachment(root))
            return "The carrier is holding this load. Release its securing first.";
        if (GameInventory.HasInventoryReservation(load, null))
            return "Someone is handling this load. Try again shortly.";
        vector origin;
        vector side;
        vector up;
        vector forward;
        HF_Freight.Base(load, origin, side, up, forward);
        string blocker;
        if (!HF_Freight.Clear(truck, load, origin, side, up, forward, blocker))
            return "Something is on top of the load or in the way of the forks.";
        EntityAI column;
        int index;
        int level;
        if (!HF_Freight.Locate(root, column, index, level))
            return "The load's location is unavailable. Try again.";
        InventoryLocation src = new InventoryLocation;
        InventoryLocation dst = new InventoryLocation;
        bool moved = false;
        if (HF_Freight.Nest(truck, load) && load.GetInventory().GetCurrentInventoryLocation(src) && src.IsValid())
        {
            dst.SetAttachment(truck, load, InventorySlots.GetSlotIdFromString("HF_Load"));
            moved = truck.HF_MoveFreight(load, src, dst);
        }
        if (moved)
            HF_Freight.Spread(truck, truck, 0);
        // What stays above in the bay settles back into its levels.
        HF_Freight.Spread(truck, column, index);
        if (!moved)
            return "The inventory refused the transfer. Try again.";
        int stack = HF_Freight.Count(load);
        if (stack > 1)
            return "Freight secured: a stack of " + stack.ToString() + ". Raise slightly before travelling.";
        return "Freight secured. Raise slightly before travelling.";
    }

    // The load's error over a place, wider than the HF25 accepts. Lean stays at 5 degrees.
    protected static bool Near(vector anchor, vector side, vector forward, vector origin, vector tUp, vector tForward)
    {
        vector d = origin - anchor;
        if (Math.AbsFloat(vector.Dot(d, side)) > ASIDE || Math.AbsFloat(vector.Dot(d, forward)) > ASIDE)
            return false;
        float yaw = Math.Atan2(vector.Dot(tForward, side), vector.Dot(tForward, forward)) * Math.RAD2DEG;
        if (yaw > 90)
            yaw -= 180;
        if (yaw < -90)
            yaw += 180;
        if (Math.AbsFloat(yaw) > TURN)
            return false;
        return Math.AbsFloat(HF_Freight.Asin(vector.Dot(tUp, forward))) <= 5 && Math.AbsFloat(HF_Freight.Asin(vector.Dot(tUp, side))) <= 5;
    }

    protected static string Stow(DIC_Lifter truck, HF_LoadBase load, vector anchor, vector side, vector up, vector forward, string message)
    {
        if (load.IsPendingDeletion() || GameInventory.HasInventoryReservation(load, null))
            return message;
        string slot;
        vector origin;
        vector tSide;
        vector tUp;
        vector tForward;
        EntityAI owner = HF_Freight.Beneath(anchor, side, forward, slot, origin, tSide, tUp, tForward);
        if (!owner || !Near(anchor, side, forward, origin, tUp, tForward))
            return message;
        // Same height above the same place, now squarely over it: ask the HF25's rules.
        vector over = origin + tUp * vector.Dot(anchor - origin, tUp);
        EntityAI owner2;
        string slot2;
        vector poseOrigin;
        vector poseSide;
        vector poseUp;
        vector poseForward;
        string why = HF_Freight.Target(truck, load, over, tSide, tUp, tForward, owner2, slot2, poseOrigin, poseSide, poseUp, poseForward);
        if (why != "")
            return why;
        if (owner2 != owner || slot2 != slot)
            return message;
        string blocker;
        if (!HF_Freight.Clear(truck, load, poseOrigin, poseSide, poseUp, poseForward, blocker))
            return "Something is in the way of the load where it would land.";
        InventoryLocation src = new InventoryLocation;
        InventoryLocation dst = new InventoryLocation;
        bool moved = false;
        if (HF_Freight.Nest(truck, load) && load.GetInventory().GetCurrentInventoryLocation(src) && src.IsValid())
        {
            if (src.GetParent() == truck && src.GetSlot() == InventorySlots.GetSlotIdFromString("HF_Load"))
            {
                dst.SetAttachment(owner, load, InventorySlots.GetSlotIdFromString(slot));
                moved = truck.HF_MoveFreight(load, src, dst);
            }
        }
        if (!moved)
        {
            HF_Freight.Spread(truck, truck, 0);
            return "The inventory refused the transfer. Try again.";
        }
        HF_Freight.SpreadAt(truck, load);
        if (HF_LoadBase.Cast(owner))
            return "Freight stacked. Reverse straight out.";
        return "Freight stowed in the cargo bay. Reverse straight out.";
    }
}
