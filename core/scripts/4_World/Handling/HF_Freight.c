// Geometric queries are evaluated on demand, on the authoritative server.
// Never accept a client-supplied object, slot, transform, height or timer.
// Every refusal names its cause and, where possible, the correction.
class HF_Freight
{
    static vector Anchor(DIC_Lifter truck, float height, float tilt)
    {
        float y = HF_Mechanics.MastY(-0.014, 1.93, height, tilt);
        float z = HF_Mechanics.MastZ(-0.014, 1.93, height, tilt);
        return truck.ModelToWorld(Vector(0, y, z));
    }

    // World axes of the carriage: truck axes pitched by the mast tilt.
    // Positive tilt lowers the blade tips.
    static void Axes(DIC_Lifter truck, float tilt, out vector side, out vector up, out vector forward)
    {
        float a = tilt * Math.DEG2RAD;
        vector origin = truck.ModelToWorld(Vector(0, 0, 0));
        side = truck.ModelToWorld(Vector(1, 0, 0)) - origin;
        up = truck.ModelToWorld(Vector(0, Math.Cos(a), Math.Sin(a))) - origin;
        forward = truck.ModelToWorld(Vector(0, -Math.Sin(a), Math.Cos(a))) - origin;
    }

    static string Cm(float metres)
    {
        int n = Math.Ceil(Math.AbsFloat(metres) * 100 - 0.01);
        if (n < 1)
            n = 1;
        return n.ToString() + " cm";
    }

    static string Deg(float degrees)
    {
        int n = Math.Round(Math.AbsFloat(degrees));
        if (n < 1)
            n = 1;
        return n.ToString() + " degrees";
    }

    static float Asin(float x)
    {
        return Math.Asin(Math.Clamp(x, -1, 1)) * Math.RAD2DEG;
    }

    static vector Cross(vector a, vector b)
    {
        return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
    }

    static string Kg(float kg)
    {
        int n = Math.Round(kg);
        return n.ToString() + " kg";
    }

    // Kilograms, including contents and everything stacked above.
    // Includes every load above. GetWeightEx covers the nested ones; a
    // carried upper load in its own carriage slot is added separately.
    static float Mass(HF_LoadBase load)
    {
        float kg = load.GetWeightEx() / 1000;
        HF_LoadBase next = Above(load);
        if (next && next.GetHierarchyParent() != load)
            kg += Mass(next);
        return kg;
    }

    // Carriage slots of a carried stack, bottom first.
    static string CarriedSlot(int level)
    {
        if (level == 0)
            return "HF_Load";
        int number = level + 1;
        return "HF_Load_" + number.ToString();
    }

    // Level of a load in the forklift's carriage slots, or -1.
    static int CarriedLevel(HF_LoadBase load)
    {
        EntityAI holder;
        int column;
        int level;
        if (!Locate(load, holder, column, level) || !DIC_Lifter.Cast(holder))
            return -1;
        return level;
    }

    // A column is where a stack stands on a vehicle: the fork carriage
    // (column 0, slots HF_Load to HF_Load_3) or one cargo bay of a carrier
    // (its bay slot, then HF_Bay_n_2 and HF_Bay_n_3 when it declares levels).
    // DayZ draws only direct attachments of a vehicle, so each load of a
    // stack held there has its own slot on a bone raised by the loads below.
    static string ColumnSlot(EntityAI holder, int column, int level)
    {
        if (DIC_Lifter.Cast(holder))
            return CarriedSlot(level);
        string slot = BaySlot(holder, column);
        if (level == 0)
            return slot;
        int number = level + 1;
        return slot + "_" + number.ToString();
    }

    static int ColumnDepth(EntityAI holder, int column)
    {
        if (DIC_Lifter.Cast(holder))
            return HF_Mechanics.MaxStack();
        int depth = g_Game.ConfigGetInt(BayEntry(holder, column) + " levels");
        return Math.Max(1, Math.Min(depth, HF_Mechanics.MaxStack()));
    }

    // Where a load stands in a vehicle's column. False for a load on the
    // ground or in another load's HF_Stack.
    static bool Locate(HF_LoadBase load, out EntityAI holder, out int column, out int level)
    {
        holder = load.GetHierarchyParent();
        column = -1;
        level = -1;
        if (!holder || HF_LoadBase.Cast(holder))
            return false;
        int columns = 1;
        if (!DIC_Lifter.Cast(holder))
            columns = BayCount(holder);
        for (int c = 0; c < columns; c++)
        {
            int depth = ColumnDepth(holder, c);
            for (int l = 0; l < depth; l++)
            {
                if (holder.FindAttachmentBySlotName(ColumnSlot(holder, c, l)) == load)
                {
                    column = c;
                    level = l;
                    return true;
                }
            }
        }
        return false;
    }

    // The load resting on this one. On a stack that is the HF_Stack
    // attachment. On the forks or in a cargo bay it may instead be in the
    // next slot of the column, so a stack keeps its order however it is held.
    static HF_LoadBase Above(HF_LoadBase load)
    {
        HF_LoadBase nested = HF_LoadBase.Cast(load.FindAttachmentBySlotName("HF_Stack"));
        if (nested)
            return nested;
        EntityAI holder;
        int column;
        int level;
        if (!Locate(load, holder, column, level))
            return null;
        int depth = ColumnDepth(holder, column);
        for (int next = level + 1; next < depth; next++)
        {
            HF_LoadBase upper = HF_LoadBase.Cast(holder.FindAttachmentBySlotName(ColumnSlot(holder, column, next)));
            if (upper)
                return upper;
        }
        return null;
    }

    // The load this one rests on, or null at the bottom of a stack.
    static HF_LoadBase Below(HF_LoadBase load)
    {
        HF_LoadBase under = HF_LoadBase.Cast(load.GetHierarchyParent());
        if (under)
            return under;
        EntityAI holder;
        int column;
        int level;
        if (!Locate(load, holder, column, level))
            return null;
        for (int lower = level - 1; lower >= 0; lower--)
        {
            HF_LoadBase step = HF_LoadBase.Cast(holder.FindAttachmentBySlotName(ColumnSlot(holder, column, lower)));
            if (!step)
                continue;
            // The load directly below may be nested on the one in this slot.
            while (Above(step) && Above(step) != load)
                step = Above(step);
            return step;
        }
        return null;
    }

    // Height of the loads under this one in its column, from the floor.
    static float Rise(HF_LoadBase load)
    {
        float rise = 0;
        HF_LoadBase under = Below(load);
        while (under)
        {
            rise += under.HF_Height();
            under = Below(under);
        }
        return rise;
    }

    // Base centre and axes of a load. In a cargo bay they are computed from
    // the bay and the loads below, so the server never depends on where a
    // raised bone has placed an upper load.
    static void Base(HF_LoadBase load, out vector origin, out vector side, out vector up, out vector forward)
    {
        HF_LoadBase bottom = Bottom(load);
        EntityAI holder;
        int column;
        int level;
        if (Locate(bottom, holder, column, level) && !DIC_Lifter.Cast(holder) && level == 0)
        {
            BayPose(holder, column, origin, side, up, forward);
            origin = origin + up * Rise(load);
            return;
        }
        up = load.GetDirectionUp();
        forward = load.GetDirection();
        side = Cross(up, forward);
        origin = load.GetPosition();
    }

    // After a stack arrives in a column, move each load nested in the
    // HF_Stack of a load below to the next slot of the column, so that DayZ
    // draws it. Stops at the first refusal; the rest stay nested and every
    // check still sees the stack. The truck performs each move.
    static void Spread(DIC_Lifter truck, EntityAI holder, int column)
    {
        int depth = ColumnDepth(holder, column);
        HF_LoadBase below = HF_LoadBase.Cast(holder.FindAttachmentBySlotName(ColumnSlot(holder, column, 0)));
        for (int level = 1; level < depth && below; level++)
        {
            string slot = ColumnSlot(holder, column, level);
            HF_LoadBase upper = HF_LoadBase.Cast(holder.FindAttachmentBySlotName(slot));
            if (!upper)
            {
                upper = HF_LoadBase.Cast(below.FindAttachmentBySlotName("HF_Stack"));
                if (!upper)
                    return;
                InventoryLocation src = new InventoryLocation;
                InventoryLocation dst = new InventoryLocation;
                if (!upper.GetInventory().GetCurrentInventoryLocation(src) || !src.IsValid())
                {
                    return;
                }
                dst.SetAttachment(holder, upper, InventorySlots.GetSlotIdFromString(slot));
                if (!truck.HF_MoveFreight(upper, src, dst))
                {
                    return;
                }
            }
            below = upper;
        }
    }

    // Spread the column that holds a load, if it stands in one.
    static void SpreadAt(DIC_Lifter truck, HF_LoadBase load)
    {
        EntityAI holder;
        int column;
        int level;
        if (Locate(Bottom(load), holder, column, level))
            Spread(truck, holder, column);
    }

    // Raise each level bone of a carrier's bays by the loads below it, as
    // DIC_Lifter.HF_StackPhases does for the carriage. Each machine runs it
    // from the synchronized attachments; the carrier needs no script.
    static void ColumnPhases(EntityAI holder)
    {
        if (!holder || DIC_Lifter.Cast(holder) || HF_LoadBase.Cast(holder))
            return;
        int bays = BayCount(holder);
        for (int i = 0; i < bays; i++)
        {
            int depth = ColumnDepth(holder, i);
            if (depth < 2)
                continue;
            string point;
            g_Game.ConfigGetText(BayEntry(holder, i) + " memoryPoint", point);
            float below = 0;
            for (int level = 0; level < depth; level++)
            {
                if (level > 0)
                {
                    int number = level + 1;
                    holder.SetAnimationPhase(point + "_" + number.ToString(), Math.Clamp(below / HF_Mechanics.StackReach(), 0, 1));
                }
                HF_LoadBase load = HF_LoadBase.Cast(holder.FindAttachmentBySlotName(ColumnSlot(holder, i, level)));
                while (load)
                {
                    below += load.HF_Height();
                    load = HF_LoadBase.Cast(load.FindAttachmentBySlotName("HF_Stack"));
                }
            }
        }
    }

    // Before a set-down, put each carried upper load back into the HF_Stack
    // of the load under it, top first. The whole stack then moves as one.
    // Returns false if the inventory refuses a step.
    static bool Nest(DIC_Lifter truck, HF_LoadBase load)
    {
        array<HF_LoadBase> loads = new array<HF_LoadBase>;
        Chain(load, loads);
        for (int i = loads.Count() - 1; i > 0; i--)
        {
            HF_LoadBase upper = loads[i];
            HF_LoadBase under = loads[i - 1];
            if (upper.GetHierarchyParent() == under)
                continue;
            InventoryLocation src = new InventoryLocation;
            InventoryLocation dst = new InventoryLocation;
            if (!upper.GetInventory().GetCurrentInventoryLocation(src) || !src.IsValid())
                return false;
            dst.SetAttachment(under, upper, InventorySlots.GetSlotIdFromString("HF_Stack"));
            if (!truck.HF_MoveFreight(upper, src, dst))
            {
                return false;
            }
        }
        return true;
    }

    // Loads from this one to the top of its stack.
    static int Count(HF_LoadBase load)
    {
        int n = 0;
        while (load)
        {
            n++;
            load = Above(load);
        }
        return n;
    }

    static float StackHeight(HF_LoadBase load)
    {
        float height = 0;
        while (load)
        {
            height += load.HF_Height();
            load = Above(load);
        }
        return height;
    }

    // The load at the bottom of the stack that holds this one.
    static HF_LoadBase Bottom(HF_LoadBase load)
    {
        HF_LoadBase below = Below(load);
        while (below)
        {
            load = below;
            below = Below(load);
        }
        return load;
    }

    static void Chain(HF_LoadBase load, array<HF_LoadBase> loads)
    {
        while (load)
        {
            if (loads.Find(load) < 0)
                loads.Insert(load);
            load = Above(load);
        }
    }

    // A carrier declares bays in CfgVehicles <type> HF_CargoBays. See
    // docs/CARGO_INTERFACE.md. Anything without that class has no bays.
    static string BayPath(EntityAI carrier)
    {
        return "CfgVehicles " + carrier.GetType() + " HF_CargoBays";
    }

    static int BayCount(EntityAI carrier)
    {
        return g_Game.ConfigGetChildrenCount(BayPath(carrier));
    }

    static string BayEntry(EntityAI carrier, int index)
    {
        string name;
        g_Game.ConfigGetChildName(BayPath(carrier), index, name);
        return BayPath(carrier) + " " + name;
    }

    static string BaySlot(EntityAI carrier, int index)
    {
        string slot;
        g_Game.ConfigGetText(BayEntry(carrier, index) + " slot", slot);
        return slot;
    }

    static int BayIndex(EntityAI carrier, string slot)
    {
        int bays = BayCount(carrier);
        for (int i = 0; i < bays; i++)
        {
            if (BaySlot(carrier, i) == slot)
                return i;
        }
        return -1;
    }

    static int BayOf(EntityAI carrier, HF_LoadBase load)
    {
        int bays = BayCount(carrier);
        for (int i = 0; i < bays; i++)
        {
            if (carrier.FindAttachmentBySlotName(BaySlot(carrier, i)) == load)
                return i;
        }
        return -1;
    }

    // Floor centre and axes of a bay. Yaw turns the load clockwise, seen
    // from above, about the carrier's up axis.
    static void BayPose(EntityAI carrier, int index, out vector origin, out vector side, out vector up, out vector forward)
    {
        string entry = BayEntry(carrier, index);
        string point;
        g_Game.ConfigGetText(entry + " memoryPoint", point);
        origin = carrier.ModelToWorld(carrier.GetMemoryPointPos(point));
        float a = g_Game.ConfigGetFloat(entry + " yaw") * Math.DEG2RAD;
        vector centre = carrier.ModelToWorld(Vector(0, 0, 0));
        side = carrier.ModelToWorld(Vector(Math.Cos(a), 0, -Math.Sin(a))) - centre;
        up = carrier.ModelToWorld(Vector(0, 1, 0)) - centre;
        forward = carrier.ModelToWorld(Vector(Math.Sin(a), 0, Math.Cos(a))) - centre;
    }

    // Top surface of a load, where the next load's base rests.
    static void TopPose(HF_LoadBase load, out vector origin, out vector side, out vector up, out vector forward)
    {
        Base(load, origin, side, up, forward);
        origin = origin + up * load.HF_Height();
    }

    // A carrier is found by its centre, and a long deck's end bays lie well away from that.
    static const float CARRIER_REACH = 10.0;

    // Loose loads within the radius, from the bottom of each stack to its top, and the carriers
    // that declare cargo bays with what stands in them. Callers measure every load they get.
    static void Gather(vector at, float radius, array<HF_LoadBase> loads, array<EntityAI> carriers)
    {
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        g_Game.GetObjectsAtPosition3D(at, radius, nearby, proxies);
        foreach (Object obj : nearby)
        {
            HF_LoadBase root = HF_LoadBase.Cast(obj);
            if (root)
            {
                if (!root.GetHierarchyParent())
                    Chain(root, loads);
            }
        }
        nearby.Clear();
        proxies.Clear();
        g_Game.GetObjectsAtPosition3D(at, Math.Max(radius, CARRIER_REACH), nearby, proxies);
        foreach (Object other : nearby)
        {
            EntityAI carrier = EntityAI.Cast(other);
            if (!carrier || DIC_Lifter.Cast(carrier) || BayCount(carrier) == 0)
                continue;
            if (carriers.Find(carrier) < 0)
                carriers.Insert(carrier);
            int bays = BayCount(carrier);
            for (int i = 0; i < bays; i++)
                Chain(HF_LoadBase.Cast(carrier.FindAttachmentBySlotName(BaySlot(carrier, i))), loads);
        }
    }

    // Horizontal distance from the carried base to a target surface whose
    // footprint it overlaps, or 1000 when it does not.
    static float Overlap(vector anchor, vector side, vector forward, vector origin, vector up)
    {
        vector d = origin - anchor;
        float across = vector.Dot(d, side);
        float along = vector.Dot(d, forward);
        float height = vector.Dot(anchor - origin, up);
        if (Math.AbsFloat(across) > 0.95 || Math.AbsFloat(along) > 0.9 || height < -0.3 || height > 1.6)
            return 1000;
        return Math.AbsFloat(across) + Math.AbsFloat(along);
    }

    // The stack top or empty cargo bay whose footprint the carried base
    // overlaps most closely, or null when there is none.
    static EntityAI Beneath(vector anchor, vector side, vector forward, out string slot, out vector origin, out vector tSide, out vector tUp, out vector tForward)
    {
        EntityAI owner = null;
        array<HF_LoadBase> loads = new array<HF_LoadBase>;
        array<EntityAI> carriers = new array<EntityAI>;
        Gather(anchor, 8.0, loads, carriers);
        float best = 1000;
        vector o;
        vector s;
        vector u;
        vector f;
        foreach (HF_LoadBase member : loads)
        {
            if (Above(member))
                continue;
            TopPose(member, o, s, u, f);
            float score = Overlap(anchor, side, forward, o, u);
            if (score < best)
            {
                best = score;
                owner = member;
                slot = "HF_Stack";
                origin = o;
                tSide = s;
                tUp = u;
                tForward = f;
            }
        }
        foreach (EntityAI carrier : carriers)
        {
            int bays = BayCount(carrier);
            for (int i = 0; i < bays; i++)
            {
                if (carrier.FindAttachmentBySlotName(BaySlot(carrier, i)))
                    continue;
                BayPose(carrier, i, o, s, u, f);
                float bayScore = Overlap(anchor, side, forward, o, u);
                if (bayScore < best)
                {
                    best = bayScore;
                    owner = carrier;
                    slot = BaySlot(carrier, i);
                    origin = o;
                    tSide = s;
                    tUp = u;
                    tForward = f;
                }
            }
        }
        return owner;
    }

    // Why the carried base is not lined up over a surface, apart from its
    // height, or "" when it is.
    static string Misaligned(string what, vector anchor, vector side, vector forward, vector origin, vector tUp, vector tForward)
    {
        vector d = origin - anchor;
        float across = vector.Dot(d, side);
        float along = vector.Dot(d, forward);
        float yaw = Math.Atan2(vector.Dot(tForward, side), vector.Dot(tForward, forward)) * Math.RAD2DEG;
        if (yaw > 90)
            yaw -= 180;
        if (yaw < -90)
            yaw += 180;
        float pitch = Asin(vector.Dot(tUp, forward));
        float roll = Asin(vector.Dot(tUp, side));
        if (Math.AbsFloat(yaw) > 10)
        {
            string turn = "right";
            if (yaw < 0)
                turn = "left";
            return "Turn " + Deg(yaw) + " " + turn + " to square up with " + what + ".";
        }
        if (Math.AbsFloat(roll) > 5)
            return "The top of " + what + " leans " + Deg(roll) + " sideways against the forks.";
        if (Math.AbsFloat(pitch) > 5)
        {
            string tip = "forward";
            if (pitch < 0)
                tip = "back";
            return "Tilt the mast " + Deg(pitch) + " " + tip + " to match " + what + ".";
        }
        if (Math.AbsFloat(across) > 0.1)
        {
            string way = "right";
            if (across < 0)
                way = "left";
            return "Line up " + Cm(across) + " further " + way + " over " + what + ".";
        }
        if (along > 0.1)
            return "Drive " + Cm(along) + " further forward over " + what + ".";
        if (along < -0.1)
            return "Back up " + Cm(along) + " to line up over " + what + ".";
        return "";
    }

    // A surface the carried base is lined up over, which the hydraulics may
    // lower onto. Its height above that surface is returned in height.
    static EntityAI Landing(vector anchor, vector side, vector forward, out float height)
    {
        string slot;
        vector origin;
        vector tSide;
        vector tUp;
        vector tForward;
        EntityAI owner = Beneath(anchor, side, forward, slot, origin, tSide, tUp, tForward);
        height = 0;
        if (!owner || Misaligned("", anchor, side, forward, origin, tUp, tForward) != "")
            return null;
        height = vector.Dot(anchor - origin, tUp);
        return owner;
    }

    // Where a carried load would be stacked or stowed. Leaves owner null
    // when no load or empty bay lies under it. Returns the reason to refuse.
    static string Target(DIC_Lifter truck, HF_LoadBase load, vector anchor, vector side, vector up, vector forward, out EntityAI owner, out string slot, out vector origin, out vector tSide, out vector tUp, out vector tForward)
    {
        owner = Beneath(anchor, side, forward, slot, origin, tSide, tUp, tForward);
        if (!owner)
            return "";

        HF_LoadBase below = HF_LoadBase.Cast(owner);
        string what = "the load below";
        if (!below)
            what = "the cargo bay";
        string misfit = Misaligned(what, anchor, side, forward, origin, tUp, tForward);
        if (misfit != "")
            return misfit;
        float height = vector.Dot(anchor - origin, tUp);
        if (height > 0.1)
            return "Lower the forks " + Cm(height) + " onto " + what + ".";
        if (height < -0.04)
            return "Raise the forks " + Cm(height) + ".";

        float carried = Mass(load);
        int levels = Count(load);
        HF_LoadBase bottom;
        EntityAI carrierBelow = owner;
        if (below)
        {
            if (below.IsRuined())
                return "The load below is ruined. Do not stack on it.";
            bottom = Bottom(below);
            levels += Count(bottom);
            // Every load beneath must bear the added mass.
            HF_LoadBase step = below;
            while (step)
            {
                float onTop = 0;
                if (Above(step))
                    onTop = Mass(Above(step));
                float capacity = step.ConfigGetFloat("hfStackCapacity");
                if (onTop + carried > capacity)
                    return "The " + step.GetDisplayName() + " can carry " + Kg(capacity) + " on top. This would put " + Kg(onTop + carried) + " on it.";
                step = Below(step);
            }
            carrierBelow = bottom.GetHierarchyParent();
        }
        int limit = HF_Mechanics.MaxStack();
        if (levels > limit)
            return "Stacks are limited to " + limit.ToString() + " loads.";
        if (carrierBelow)
        {
            // The engine asks only the load below about a stacked load. Let
            // the carrier decide, as it would for the stack itself.
            if (bottom && !carrierBelow.CanReleaseAttachment(bottom))
                return "The carrier is holding this stack. Release its securing first.";
            // Ask before the inventory move, to explain a refusal.
            if (!bottom && !carrierBelow.CanReceiveAttachment(load, InventorySlots.GetSlotIdFromString(slot)))
                return "The carrier cannot take freight now. Stop it, switch it off and release its restraints.";
            int bay = BayIndex(carrierBelow, slot);
            if (bottom)
                bay = BayOf(carrierBelow, bottom);
            if (bay >= 0)
            {
                string entry = BayEntry(carrierBelow, bay);
                float total = carried;
                float tall = StackHeight(load);
                if (bottom)
                {
                    total += Mass(bottom);
                    tall += StackHeight(bottom);
                }
                float maxMass = g_Game.ConfigGetFloat(entry + " maxMass");
                float maxHeight = g_Game.ConfigGetFloat(entry + " maxHeight");
                if (maxMass > 0 && total > maxMass)
                    return "This cargo bay holds up to " + Kg(maxMass) + ". This would put " + Kg(total) + " in it.";
                if (maxHeight > 0 && tall > maxHeight)
                    return "This cargo bay is limited to " + Cm(maxHeight) + " high. The stack would be " + Cm(tall) + ".";
            }
        }
        return "";
    }

    // Error of a ground load against the forks: side, vertical and depth in
    // metres; yaw, pitch and roll in degrees. A two-way pallet fits either end.
    // slack: extra depth below the anchor accepted at the lowest fork height.
    static int Measure(HF_LoadBase load, vector anchor, vector side, vector up, vector forward, float slack, out vector offset, out vector angles)
    {
        vector origin;
        vector loadSide;
        vector normal;
        vector dir;
        Base(load, origin, loadSide, normal, dir);
        vector d = origin - anchor;
        offset = Vector(vector.Dot(d, side), vector.Dot(d, up), vector.Dot(d, forward));
        float yaw = Math.Atan2(vector.Dot(dir, side), vector.Dot(dir, forward)) * Math.RAD2DEG;
        if (yaw > 90)
            yaw -= 180;
        if (yaw < -90)
            yaw += 180;
        angles = Vector(yaw, Asin(vector.Dot(normal, forward)), Asin(vector.Dot(normal, side)));
        float vertical = offset[1];
        if (vertical < 0)
            vertical = Math.Min(0, vertical + slack);
        return HF_Mechanics.Fit(offset[0], offset[2], vertical, angles[0], angles[1], angles[2]);
    }

    // Pocket misalignment of a measured load; see HF_Mechanics.Misfit.
    static float Score(vector offset, vector angles, float slack)
    {
        float vertical = offset[1];
        if (vertical < 0)
            vertical = Math.Min(0, vertical + slack);
        return HF_Mechanics.Misfit(offset[0], offset[2], vertical, angles[0]) + 0.001 * offset.Length();
    }

    // The single fitting load, or else the load whose pockets need the least
    // correction to meet the forks, whatever its level in a stack, so that
    // the driver is told how to reach it. Distance only breaks ties.
    static HF_LoadBase Candidate(DIC_Lifter truck, vector anchor, vector side, vector up, vector forward, float slack, out int fit, out string why)
    {
        array<HF_LoadBase> loads = new array<HF_LoadBase>;
        array<EntityAI> carriers = new array<EntityAI>;
        Gather(anchor, 3.0, loads, carriers);
        HF_LoadBase found;
        HF_LoadBase best;
        int bestFit;
        float bestScore = 1000;
        int fitting = 0;
        fit = -1;
        why = "No load in front of the forks.";
        foreach (HF_LoadBase load : loads)
        {
            if (load.IsPendingDeletion() || load.IsHologram())
                continue;
            vector offset;
            vector angles;
            int code = Measure(load, anchor, side, up, forward, slack, offset, angles);
            if (Math.AbsFloat(offset[0]) > 0.9 || offset[2] < -0.7 || offset[2] > 1.6 || Math.AbsFloat(offset[1]) > 1.2)
                continue;
            if (code == 0 && !load.IsRuined())
            {
                fitting++;
                found = load;
            }
            float score = Score(offset, angles, slack);
            if (score < bestScore)
            {
                bestScore = score;
                best = load;
                bestFit = code;
            }
        }
        if (fitting > 1)
        {
            why = "Two loads are in reach of the forks. Separate them first.";
            return null;
        }
        if (found)
        {
            fit = 0;
            why = "";
            return found;
        }
        if (!best)
            return null;
        fit = bestFit;
        if (best.IsRuined())
            why = "This load is ruined and cannot be lifted.";
        else
            why = Advice(best, anchor, side, up, forward, slack);
        return null;
    }

    // The single load that fits the forks at this pose, or null.
    static HF_LoadBase Fitting(DIC_Lifter truck, float height, float tilt)
    {
        vector side;
        vector up;
        vector forward;
        Axes(truck, tilt, side, up, forward);
        int fit;
        string why;
        return Candidate(truck, Anchor(truck, height, tilt), side, up, forward, HF_Mechanics.FloorSlack(height, tilt), fit, why);
    }

    static string Advice(HF_LoadBase load, vector anchor, vector side, vector up, vector forward, float slack)
    {
        vector offset;
        vector angles;
        int code = Measure(load, anchor, side, up, forward, slack, offset, angles);
        float yaw = angles[0];
        string turn = "right";
        if (yaw < 0)
            turn = "left";
        if (code == 1 || (code == 2 && Math.AbsFloat(offset[0]) <= HF_Mechanics.SideLimit(0)))
            return "Turn " + Deg(yaw) + " " + turn + " to square up with the pockets.";
        if (code == 2)
        {
            string way = "right";
            if (offset[0] < 0)
                way = "left";
            return "Line up " + Cm(offset[0]) + " further " + way + " to centre the forks.";
        }
        if (code == 3)
            return "Raise the forks " + Cm(offset[1]) + ".";
        if (code == 4 && slack > 0)
            return "The load stands " + Cm(offset[1]) + " below the forks at their lowest. Approach where the floor under the truck and the load is level.";
        if (code == 4)
            return "Lower the forks " + Cm(offset[1]) + ".";
        if (code == 5)
            return "The load leans " + Deg(angles[2]) + " sideways against the forks. Approach on more even ground.";
        if (code == 6)
        {
            string pitch = "forward";
            if (angles[1] < 0)
                pitch = "back";
            return "Tilt the mast " + Deg(angles[1]) + " " + pitch + " to match the load.";
        }
        if (code == 7)
            return "Back up " + Cm(HF_Mechanics.NearLimit(yaw) - offset[2]) + ". The heels would hit the load.";
        if (code == 8)
            return "Drive " + Cm(offset[2] - HF_Mechanics.FarLimit()) + " further in.";
        return "";
    }

    // Ground under one probe. Returns the reason to refuse, if any.
    static string Probe(DIC_Lifter truck, HF_LoadBase load, vector p, float top, float bottom, out float floorY)
    {
        vector hit;
        vector normal;
        int component;
        set<Object> results = new set<Object>;
        vector high = Vector(p[0], top, p[2]);
        vector low = Vector(p[0], bottom, p[2]);
        if (!DayZPhysics.RaycastRV(high, low, hit, normal, component, results, truck, load, true, false, ObjIntersectGeom))
            return "Nothing solid under the load. Lower it or find firmer ground.";
        if (g_Game.GetWaterDepth(hit) > 0.03)
            return "Water under the load. Set it down on dry ground.";
        foreach (Object surface : results)
        {
            if (!surface)
                continue;
            if (surface.IsMan())
                return "Someone is under the load.";
            if (surface.IsTransport())
                return "A vehicle is under the load.";
            if (HF_LoadBase.Cast(surface))
                return "Another load is underneath. Line up over it to stack, or set down clear of it.";
            if (ItemBase.Cast(surface))
                return "Clear the loose items from under the load.";
        }
        floorY = hit[1];
        return "";
    }

    // Settle a carried load onto the ground under it. A rigid base rests on
    // three corners, rises over any bump in between and may leave the fourth
    // corner hanging. Moderate slopes and rough ground are acceptable.
    static string Settle(DIC_Lifter truck, HF_LoadBase load, vector anchor, vector side, vector up, vector forward, out vector restSide, out vector restUp, out vector restForward, out vector restOrigin)
    {
        vector ahead = truck.GetDirection();
        ahead[1] = 0;
        ahead.Normalize();
        vector across = Vector(ahead[2], 0, -ahead[0]);
        float hx = 0.49;
        float hz = 0.43;
        float ground[9];
        float current[9];
        // Offsets are stored as floats. Enforce converts an int operand to
        // float inside a float expression, so int division and modulo there
        // do not behave as integer arithmetic.
        float offX[9];
        float offZ[9];
        for (int i = -1; i <= 1; i++)
        {
            for (int j = -1; j <= 1; j++)
            {
                int k = (i + 1) * 3 + j + 1;
                offX[k] = hx * i;
                offZ[k] = hz * j;
                vector p = anchor + across * (hx * i) + ahead * (hz * j);
                vector carried = anchor + side * (hx * i) + forward * (hz * j);
                current[k] = carried[1];
                float floorY;
                string why = Probe(truck, load, p, current[k] + 0.45, current[k] - 1.6, floorY);
                if (why != "")
                    return why;
                ground[k] = floorY;
            }
        }
        // Corners: 0 rear left, 2 front left, 6 rear right, 8 front right.
        float rl = ground[0];
        float fl = ground[2];
        float rr = ground[6];
        float fr = ground[8];
        float a;
        float b1 = (fr - fl) / (hx * 2);
        float b2 = (rr - rl) / (hx * 2);
        float c1;
        float c2;
        if (fl + rr >= fr + rl)
        {
            a = 0.5 * (fl + rr);
            c1 = (fr - rr) / (hz * 2);
            c2 = (fl - rl) / (hz * 2);
        }
        else
        {
            a = 0.5 * (fr + rl);
            c1 = (fl - rl) / (hz * 2);
            c2 = (fr - rr) / (hz * 2);
        }
        // Of the two resting attitudes, take the one closer to the forks.
        float forkB = side[1];
        float forkC = forward[1];
        float b = b1;
        float c = c1;
        if (Math.AbsFloat(b2 - forkB) + Math.AbsFloat(c2 - forkC) < Math.AbsFloat(b1 - forkB) + Math.AbsFloat(c1 - forkC))
        {
            b = b2;
            c = c2;
        }
        float lift = 0;
        for (int n = 0; n < 9; n++)
        {
            float plane = a + b * offX[n] + c * offZ[n];
            lift = Math.Max(lift, ground[n] - plane);
        }
        a += lift;
        float gap = 0;
        float nearest = 1000;
        float deepest = -1000;
        for (int m = 0; m < 9; m++)
        {
            float rest = a + b * offX[m] + c * offZ[m];
            if (offX[m] != 0 && offZ[m] != 0)
                gap = Math.Max(gap, rest - ground[m]);
            nearest = Math.Min(nearest, current[m] - rest);
            deepest = Math.Max(deepest, rest - current[m]);
        }

        float slope = Math.Atan2(Math.Sqrt(b * b + c * c), 1) * Math.RAD2DEG;
        if (slope > HF_Mechanics.GroundLimit())
            return "Too steep to set down here: " + Deg(slope) + ". The limit is 15 degrees.";
        if (gap > HF_Mechanics.RockLimit())
            return "The ground is too uneven here. One corner would hang " + Cm(gap) + " clear.";
        float roll = Math.Atan2(b, 1) * Math.RAD2DEG - Asin(side[1]);
        if (Math.AbsFloat(roll) > 5)
            return "The ground slopes " + Deg(roll) + " more sideways than the truck. Approach squarely.";
        float pitch = Math.Atan2(c, 1) * Math.RAD2DEG - Asin(forward[1]);
        if (Math.AbsFloat(pitch) > 5)
        {
            string way = "back";
            if (pitch < 0)
                way = "forward";
            return "Tilt the mast " + Deg(pitch) + " " + way + " to match the ground.";
        }
        if (nearest > 0.1)
            return "Lower the forks " + Cm(nearest) + ".";
        if (deepest > 0.15)
            return "Raise the forks " + Cm(deepest - 0.1) + ". The blades are below the ground.";

        restUp = vector.Up - across * b - ahead * c;
        restUp.Normalize();
        restForward = ahead + vector.Up * c;
        restForward.Normalize();
        restSide = Cross(restUp, restForward);
        restOrigin = Vector(anchor[0], a + 0.008, anchor[2]);
        return "";
    }

    static bool Clear(DIC_Lifter truck, HF_LoadBase load, vector basePos, vector side, vector up, vector forward, out string blocker)
    {
        blocker = "";
        array<Object> ignored = new array<Object>;
        ignored.Insert(truck);
        // DayZ also reports a mounted load's carrier as a box hit. Only
        // exclude the verified source bay owner on pickup. Other vehicles,
        // obstructions, the approach ray and the deck locks still apply.
        EntityAI holder;
        int column;
        int level;
        if (Locate(Bottom(load), holder, column, level) && !DIC_Lifter.Cast(holder))
            ignored.Insert(holder);
        HF_LoadBase member = load;
        while (member)
        {
            ignored.Insert(member);
            member = Above(member);
        }
        array<Object> hits = new array<Object>;
        float height = StackHeight(load);
        vector centre = basePos + up * (0.5 * height + 0.025);
        vector size = Vector(1.12, height - 0.025, 1.02);
        vector basis[3];
        basis[0] = side;
        basis[1] = up;
        basis[2] = forward;
        if (g_Game.IsBoxCollidingGeometry(centre, Math3D.MatrixToAngles(basis), size, ObjIntersectFire, ObjIntersectGeom, ignored, hits))
        {
            blocker = "box";
            return false;
        }
        // An intervening wall must not be bridged by the transfer.
        vector start = truck.ModelToWorld(Vector(0, truck.WorldToModel(basePos)[1] + 0.11, 1.16));
        vector contact;
        vector dir;
        int component;
        if (!DayZPhysics.RaycastRV(start, basePos + up * 0.11, contact, dir, component, null, truck, load, true, false, ObjIntersectGeom))
            return true;
        blocker = "wall";
        return false;
    }

    static string Transfer(DIC_Lifter truck, float height, float tilt)
    {
        if (!g_Game.IsServer())
            return "The server controls freight.";
        vector attitude = truck.GetOrientation();
        // A parked server vehicle can retain an uninitialised speedometer
        // reading. Check the physical speed in all three directions.
        float speed = GetVelocity(truck).Length() * 3.6;
        int stance = HF_Mechanics.Stance(speed, attitude[1], attitude[2]);
        if (stance == 1)
            return "Stop the truck before handling freight.";
        if (stance == 2)
            return "The truck stands " + Deg(Math.Max(Math.AbsFloat(attitude[1]), Math.AbsFloat(attitude[2]))) + " off level. The limit is 6 degrees.";

        vector anchor = Anchor(truck, height, tilt);
        vector side;
        vector up;
        vector forward;
        Axes(truck, tilt, side, up, forward);
        HF_LoadBase load = HF_LoadBase.Cast(truck.FindAttachmentBySlotName("HF_Load"));
        bool picking = !load;
        string why;
        if (picking)
        {
            int fit;
            load = Candidate(truck, anchor, side, up, forward, HF_Mechanics.FloorSlack(height, tilt), fit, why);
            if (!load)
            {
                return why;
            }
            if (Mass(load) > HF_Mechanics.Capacity())
                return "This load weighs " + Kg(Mass(load)) + ". The HF 25 lifts up to " + Kg(HF_Mechanics.Capacity()) + ".";
            // The carrier decides for its whole stack. An upper load's own
            // parent is a load, so ask about the stack's bottom load.
            HF_LoadBase rootLoad = Bottom(load);
            EntityAI holder = rootLoad.GetHierarchyParent();
            if (holder && !DIC_Lifter.Cast(holder) && !holder.CanReleaseAttachment(rootLoad))
            {
                return "The carrier is holding this load. Release its securing first.";
            }
        }
        if (load.IsPendingDeletion() || GameInventory.HasInventoryReservation(load, null))
            return "Someone is handling this load. Try again shortly.";

        vector poseSide = side;
        vector poseUp = up;
        vector poseForward = forward;
        vector poseOrigin = anchor;
        EntityAI owner;
        string slot;
        if (!picking)
        {
            why = Target(truck, load, anchor, side, up, forward, owner, slot, poseOrigin, poseSide, poseUp, poseForward);
            if (why != "")
                return why;
            if (!owner)
            {
                why = Settle(truck, load, anchor, side, up, forward, poseSide, poseUp, poseForward, poseOrigin);
                if (why != "")
                    return why;
            }
        }
        // A load is lifted straight up out of where it stands. Check the
        // space above its own footprint, not a box around the fork anchor:
        // the forks may sit a few centimetres off the load's centre, which
        // swung the old box into the H800 headboard beside bays 1 and 2.
        if (picking)
            Base(load, poseOrigin, poseSide, poseUp, poseForward);
        string blocker;
        if (!Clear(truck, load, poseOrigin, poseSide, poseUp, poseForward, blocker))
        {
            if (picking)
                why = "Something is on top of the load or in the way of the forks.";
            else
                why = "Something is in the way of the load where it would land.";
            return why;
        }

        // Gather the stack into one hierarchy before it moves. A load in a
        // cargo bay column takes the loads in the levels above it along.
        EntityAI column;
        int columnIndex;
        int columnLevel;
        bool fromColumn = picking && Locate(Bottom(load), column, columnIndex, columnLevel) && !DIC_Lifter.Cast(column);
        if ((!picking || fromColumn) && !Nest(truck, load))
        {
            if (fromColumn)
                Spread(truck, column, columnIndex);
            return "The inventory refused the transfer. Try again.";
        }
        InventoryLocation src = new InventoryLocation;
        InventoryLocation dst = new InventoryLocation;
        if (!load.GetInventory().GetCurrentInventoryLocation(src) || !src.IsValid())
            return "The load's location is unavailable. Try again.";
        if (picking)
        {
            if (src.GetType() == InventoryLocationType.ATTACHMENT)
            {
                if (DIC_Lifter.Cast(src.GetParent()))
                    return "Another forklift holds this load.";
            }
            else if (src.GetType() != InventoryLocationType.GROUND)
                return "The load must stand on the ground, a stack or a cargo bay.";
            dst.SetAttachment(truck, load, InventorySlots.GetSlotIdFromString("HF_Load"));
        }
        else
        {
            if (src.GetParent() != truck || src.GetSlot() != InventorySlots.GetSlotIdFromString("HF_Load"))
                return "Check the carriage attachment.";
            if (owner)
            {
                dst.SetAttachment(owner, load, InventorySlots.GetSlotIdFromString(slot));
            }
            else
            {
                vector pose[4];
                pose[0] = poseSide;
                pose[1] = poseUp;
                pose[2] = poseForward;
                pose[3] = poseOrigin;
                dst.SetGround(load, pose);
            }
        }

        if (!truck.HF_MoveFreight(load, src, dst))
        {
            // Keep a refused stack visible where it stays.
            if (!picking)
                Spread(truck, truck, 0);
            if (fromColumn)
                Spread(truck, column, columnIndex);
            return "The inventory refused the transfer. Try again.";
        }
        if (picking)
        {
            Spread(truck, truck, 0);
            // Anything left above in the bay spreads back down its levels.
            if (fromColumn)
                Spread(truck, column, columnIndex);
        }
        else
        {
            SpreadAt(truck, load);
        }
        int stack = Count(load);
        if (picking && stack > 1)
            return "Freight secured: a stack of " + stack.ToString() + ". Raise slightly before travelling.";
        if (picking)
            return "Freight secured. Raise slightly before travelling.";
        if (HF_LoadBase.Cast(owner))
            return "Freight stacked. Reverse straight out.";
        if (owner)
            return "Freight stowed in the cargo bay. Reverse straight out.";
        return "Freight released. Reverse straight out.";
    }
}
