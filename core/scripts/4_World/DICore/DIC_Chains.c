// The chains between a deck and every machine tied down on it, for any registered pair.
// Each player's own computer draws them; the server's joint holds the machine, not the chain.
//
// Deck:    CfgVehicles <class> DICore Deck     anchors[]={x,y,z, ...};  anchorRows[]={x,y,first z,step,count, ...};
// Machine: CfgVehicles <class> DICore Machine  eyes[]={x,y,z, ...};
// or the same in CfgDICore for a vehicle of another mod. Without anchors the deck's edges are
// used, without eyes the underside of the machine near its four corners.
class DIC_Lashing
{
    CarScript m_Machine;
    // Where the machine stood on the deck when its chains were laid.
    vector m_At;
    vector m_Way;
    ref array<EntityAI> m_Models = new array<EntityAI>;
    ref array<vector> m_From = new array<vector>;
    ref array<vector> m_To = new array<vector>;
}

class DIC_Chains
{
    static const string MODEL = "DIC_ChainModel";
    // Length of the model at phase 0 of its animation, and the shortest that looks right.
    static const float LONGEST = 2.4;
    static const float SHORTEST = 0.28;
    // How far fore or aft of the eye a chain likes to run.
    static const float SPREAD = 0.55;
    // Part of a chain, from the eye, that may touch the machine it is hooked into.
    static const float CLEAR = 0.15;

    protected CarScript m_Deck;
    protected ref array<ref DIC_Lashing> m_Lashings = new array<ref DIC_Lashing>;
    // Goes up with every change, for whoever copies the chains.
    protected int m_Stamp;

    void DIC_Chains(CarScript deck)
    {
        m_Deck = deck;
    }

    int Stamp()
    {
        return m_Stamp;
    }

    void Models(array<EntityAI> models)
    {
        models.Clear();
        foreach (DIC_Lashing lashing : m_Lashings)
        {
            foreach (EntityAI model : lashing.m_Models)
                models.Insert(model);
        }
    }

    DIC_Lashing Of(CarScript machine)
    {
        foreach (DIC_Lashing lashing : m_Lashings)
        {
            if (lashing.m_Machine == machine)
                return lashing;
        }
        return null;
    }

    void End()
    {
        for (int i = m_Lashings.Count() - 1; i >= 0; i--)
            Drop(i);
    }

    protected void Drop(int index)
    {
        DIC_Lashing lashing = m_Lashings[index];
        foreach (EntityAI model : lashing.m_Models)
        {
            if (!model || model.IsPendingDeletion())
                continue;
            if (m_Deck && model.GetParent() == m_Deck)
                m_Deck.RemoveChild(model, true);
            g_Game.ObjectDelete(model);
        }
        m_Lashings.Remove(index);
        m_Stamp++;
    }

    // Once a second. On the road deck and machine are shown a little apart, so chains are laid,
    // and laid anew, only while both stand still.
    void Tick()
    {
        array<CarScript> tied = new array<CarScript>;
        array<CarScript> aboard = new array<CarScript>;
        m_Deck.DIC_Aboard(aboard);
        foreach (CarScript each : aboard)
        {
            if (m_Deck.DIC_Carries(each) && !m_Deck.DIC_DrawsTies(each) && !each.DIC_DrawsOwnTies(m_Deck))
                tied.Insert(each);
        }
        bool still = GetVelocity(m_Deck).Length() < 0.1;
        for (int i = m_Lashings.Count() - 1; i >= 0; i--)
        {
            CarScript held = m_Lashings[i].m_Machine;
            if (!held || held.IsPendingDeletion())
            {
                Drop(i);
                continue;
            }
            if (tied.Find(held) < 0)
            {
                // Under way a machine may be shown behind its deck. Its ties say whether it is held.
                if (!still && m_Deck.DIC_Carries(held))
                    continue;
                Drop(i);
                continue;
            }
            if (still && GetVelocity(held).Length() < 0.1 && Moved(m_Lashings[i]))
                Drop(i);
        }
        if (!still)
            return;
        foreach (CarScript machine : tied)
        {
            if (!Of(machine) && GetVelocity(machine).Length() < 0.1)
                Lay(machine);
        }
    }

    // The way a machine faces, in the deck's frame.
    protected vector Way(CarScript machine)
    {
        vector ahead = machine.GetDirection();
        return Vector(vector.Dot(m_Deck.GetDirectionAside(), ahead), vector.Dot(m_Deck.GetDirectionUp(), ahead), vector.Dot(m_Deck.GetDirection(), ahead));
    }

    protected bool Moved(DIC_Lashing lashing)
    {
        vector at = m_Deck.WorldToModel(lashing.m_Machine.GetPosition());
        vector way = Way(lashing.m_Machine);
        return vector.Distance(at, lashing.m_At) > 0.04 || vector.Distance(way, lashing.m_Way) > 0.02;
    }

    protected void Lay(CarScript machine)
    {
        DIC_Lashing lashing = new DIC_Lashing;
        lashing.m_Machine = machine;
        lashing.m_At = m_Deck.WorldToModel(machine.GetPosition());
        lashing.m_Way = Way(machine);
        array<vector> eyes = new array<vector>;
        Eyes(machine, eyes);
        array<vector> anchors = new array<vector>;
        Anchors(anchors);
        foreach (DIC_Lashing other : m_Lashings)
        {
            foreach (vector used : other.m_To)
                anchors.RemoveItem(used);
        }
        foreach (vector eye : eyes)
        {
            vector anchor;
            if (!Choose(machine, lashing.m_At, eye, anchors, anchor))
                continue;
            EntityAI model = Hang(eye, anchor);
            if (!model)
                continue;
            anchors.RemoveItem(anchor);
            lashing.m_Models.Insert(model);
            lashing.m_From.Insert(eye);
            lashing.m_To.Insert(anchor);
        }
        m_Lashings.Insert(lashing);
        m_Stamp++;
    }

    // ------------------------------------------------------------ both ends, in the deck's frame
    void Anchors(array<vector> anchors)
    {
        anchors.Clear();
        DIC_Deck deck = m_Deck.DIC_AsDeck();
        if (!deck)
            return;
        foreach (vector stated : deck.m_Anchors)
            anchors.Insert(stated);
        if (anchors.Count() > 0)
            return;
        float z = deck.m_Back + 0.15;
        while (z <= deck.m_Front - 0.1)
        {
            anchors.Insert(Vector(deck.m_Half, deck.m_Floor + 0.02, z));
            anchors.Insert(Vector(-deck.m_Half, deck.m_Floor + 0.02, z));
            z += 0.25;
        }
    }

    void Eyes(CarScript machine, array<vector> eyes)
    {
        eyes.Clear();
        DIC_Machine kind = machine.DIC_AsMachine();
        DIC_Deck deck = m_Deck.DIC_AsDeck();
        if (!kind || !deck)
            return;
        foreach (vector stated : kind.m_Eyes)
            eyes.Insert(m_Deck.WorldToModel(machine.ModelToWorld(stated)));
        if (eyes.Count() > 0)
            return;
        for (int end = 0; end < 2; end++)
        {
            for (int side = -1; side < 2; side += 2)
                eyes.Insert(Underside(machine, kind, deck, end, side));
        }
    }

    // The lowest solid part of the machine near one corner, looked up at from the deck.
    protected vector Underside(CarScript machine, DIC_Machine kind, DIC_Deck deck, int end, int side)
    {
        vector best;
        float inset = 0.12;
        while (inset < 0.75)
        {
            float z = kind.m_Rear + inset;
            if (end == 1)
                z = kind.m_Front - inset;
            vector spot = m_Deck.WorldToModel(machine.ModelToWorld(Vector(side * kind.m_Half * 0.55, 0, z)));
            spot[1] = deck.m_Floor + 0.03;
            if (inset < 0.13)
                best = Vector(spot[0], deck.m_Floor + 0.35, spot[2]);
            vector top = spot;
            top[1] = deck.m_Floor + 0.95;
            vector contact;
            if (Hits(machine, spot, top, contact))
                return Vector(spot[0], contact[1] + 0.01, spot[2]);
            inset += 0.15;
        }
        return best;
    }

    // Does this line, in the deck's frame, meet the machine? Where it does first.
    protected bool Hits(CarScript machine, vector from, vector to, out vector contact)
    {
        vector at;
        vector normal;
        int part;
        set<Object> met = new set<Object>;
        if (!DayZPhysics.RaycastRV(m_Deck.ModelToWorld(from), m_Deck.ModelToWorld(to), at, normal, part, met, null, m_Deck, false, false, ObjIntersectFire))
            return false;
        contact = m_Deck.WorldToModel(at);
        foreach (Object thing : met)
        {
            if (thing == machine || thing.GetParent() == machine)
                return true;
            EntityAI fitted = EntityAI.Cast(thing);
            if (fitted && fitted.GetHierarchyRoot() == machine)
                return true;
        }
        return false;
    }

    // The best free anchor: on the eye's own side, away from the middle of the machine, and not
    // through it. Where tracks or wheels are in the way the chains cross, as on a real transporter.
    protected bool Choose(CarScript machine, vector at, vector eye, array<vector> anchors, out vector chosen)
    {
        array<vector> open = new array<vector>;
        foreach (vector a : anchors)
        {
            float length = vector.Distance(a, eye);
            if (length >= SHORTEST && length <= LONGEST - 0.05)
                open.Insert(a);
        }
        vector fallback;
        bool any = false;
        for (int tries = 0; tries < 16 && open.Count() > 0; tries++)
        {
            int best = 0;
            float least = 1000;
            for (int i = 0; i < open.Count(); i++)
            {
                float cost = Cost(at, eye, open[i]);
                if (cost < least)
                {
                    least = cost;
                    best = i;
                }
            }
            vector way = open[best];
            open.Remove(best);
            if (!any)
                fallback = way;
            any = true;
            vector contact;
            if (!Hits(machine, eye + (way - eye) * CLEAR, way, contact))
            {
                chosen = way;
                return true;
            }
        }
        chosen = fallback;
        return any;
    }

    protected float Cost(vector at, vector eye, vector anchor)
    {
        float away = anchor[2] - eye[2];
        if (eye[2] < at[2])
            away = -away;
        float length = vector.Distance(anchor, eye);
        float cost = Math.AbsFloat(away - SPREAD) + 0.15 * length;
        // Room for the binder.
        if (length < 0.65)
            cost += 0.65 - length;
        if (away < 0)
            cost += 0.8;
        if (Math.AbsFloat(anchor[0]) < Math.AbsFloat(eye[0]))
            cost += 0.6;
        if (anchor[0] * eye[0] < 0)
            cost += 0.7;
        return cost;
    }

    // ------------------------------------------------------------ the model
    // Rest pose in the deck's frame of a chain from eye to anchor. The model lies along its own
    // axis with the eye at its origin; a static model looks the other way than a vehicle's.
    static void Pose(vector eye, vector anchor, out vector pose[4])
    {
        vector way = anchor - eye;
        way.Normalize();
        vector side = Vector(way[2], 0, -way[0]);
        if (side.Length() < 0.05)
            side = "1 0 0";
        side.Normalize();
        pose[0] = side * -1.0;
        pose[1] = Vector(way[1] * side[2] - way[2] * side[1], way[2] * side[0] - way[0] * side[2], way[0] * side[1] - way[1] * side[0]);
        pose[2] = way * -1.0;
        pose[3] = eye;
    }

    static float Slack(float length)
    {
        return Math.Clamp(1 - length / LONGEST, 0, 1);
    }

    protected EntityAI Hang(vector eye, vector anchor)
    {
        EntityAI model = EntityAI.Cast(g_Game.CreateObjectEx(MODEL, m_Deck.GetPosition(), ECE_LOCAL | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD));
        if (!model)
            return null;
        model.ClearFlags(EntityFlags.SOLID, false);
        if (dBodyIsSet(model))
            dBodyDestroy(model);
        vector pose[4];
        Pose(eye, anchor, pose);
        // Local matrix before AddChild, as in Object's arrow attachment.
        model.SetTransform(pose);
        if (!m_Deck.AddChild(model, -1))
        {
            g_Game.ObjectDelete(model);
            return null;
        }
        model.SetAnimationPhase("dic_slack", Slack(vector.Distance(eye, anchor)));
        model.Update();
        return model;
    }
}
