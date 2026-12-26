// Getting out safely.
//
// DayZ's animation moves everyone the same distance sideways, made for cars. From a machine with
// tracks or wide wheels it ends on top of them, against the machine: any movement of it then counts
// as being run over. As the animation ends, Core puts such a player on the ground beside it.
modded class CarScript
{
    // Vehicles that want this say so.
    bool DIC_GuardsExit()
    {
        return false;
    }

    override void OnDriverEnter(Human player)
    {
        super.OnDriverEnter(player);
        PlayerBase who = PlayerBase.Cast(player);
        if (who)
            who.DIC_Aboard(this);
    }

    // Something of this vehicle in the space a standing player needs. An open door gives way.
    protected bool DIC_Touches(vector feet, Human player)
    {
        array<Object> ignored = new array<Object>;
        ignored.Insert(player);
        array<Object> met = new array<Object>;
        if (!g_Game.IsBoxCollidingGeometry(feet + "0 1.0 0", GetOrientation(), "0.6 1.4 0.6", ObjIntersectGeom, ObjIntersectGeom, ignored, met))
            return false;
        foreach (Object obj : met)
        {
            EntityAI thing = EntityAI.Cast(obj);
            if (obj == this || (thing && thing.GetHierarchyRoot() == this && !CarDoor.Cast(thing)))
                return true;
        }
        return false;
    }

    // What one would stand on there, this vehicle left out.
    protected float DIC_Floor(vector at, Human player)
    {
        vector hit;
        vector normal;
        int component;
        float ground = g_Game.SurfaceY(at[0], at[2]);
        if (DayZPhysics.RaycastRV(at + "0 0.4 0", at - "0 3 0", hit, normal, component, null, player, this, true, false, ObjIntersectGeom) && hit[1] > ground)
            return hit[1];
        return ground;
    }

    // True when the player should stand elsewhere: "clear" is the nearest clear place, straight outward.
    bool DIC_ExitSpot(Human player, out vector clear)
    {
        vector feet = player.GetPosition();
        vector side = DIC_Aside();
        if (vector.Dot(feet - GetPosition(), side) < 0)
            side = side * -1;
        side[1] = 0;
        side.Normalize();
        float floor = DIC_Floor(feet, player);
        bool high = feet[1] - floor > 0.25;
        if (!high && !DIC_Touches(feet, player))
            return false;
        // Off the machine as far as it takes. Already on the ground, a small step at most: an open
        // door or a cab step beside one is no reason to be thrown back.
        int tries = 4;
        if (high)
            tries = 16;
        for (int i = 0; i < tries; i++)
        {
            vector there = feet + side * (i * 0.1);
            // Not in one line: the compiler then takes the vector for a number.
            float level = DIC_Floor(there, player);
            there[1] = level;
            if (feet[1] - there[1] > 2.5 || DIC_Touches(there, player))
                continue;
            // Nothing else may stand there, and no wall in between.
            array<Object> ignored = new array<Object>;
            ignored.Insert(player);
            ignored.Insert(this);
            array<Object> met = new array<Object>;
            if (DIC_Occupied(there, ignored, met))
                return false;
            clear = there;
            return i > 0 || feet[1] - there[1] > 0.05;
        }
        return false;
    }

    protected bool DIC_Occupied(vector spot, array<Object> ignored, array<Object> met)
    {
        if (!g_Game.IsBoxCollidingGeometry(spot + "0 1.05 0", GetOrientation(), "0.5 1.3 0.5", ObjIntersectGeom, ObjIntersectGeom, ignored, met))
            return false;
        foreach (Object obj : met)
        {
            EntityAI thing = EntityAI.Cast(obj);
            if (!thing || thing.GetHierarchyRoot() != this)
                return true;
        }
        return false;
    }

    vector DIC_Aside()
    {
        vector pose[4];
        GetTransform(pose);
        return pose[0];
    }
}

modded class PlayerBase
{
    protected CarScript m_DICSeat;
    protected CarScript m_DICLeft;
    protected float m_DICLeftAt;

    override void OnCommandVehicleStart()
    {
        super.OnCommandVehicleStart();
        HumanCommandVehicle seat = GetCommand_Vehicle();
        if (seat)
            m_DICSeat = CarScript.Cast(seat.GetTransport());
    }

    void DIC_Aboard(CarScript car)
    {
        m_DICSeat = car;
    }

    override void OnCommandVehicleFinish()
    {
        super.OnCommandVehicleFinish();
        CarScript car = m_DICSeat;
        m_DICSeat = null;
        if (!car || !car.DIC_GuardsExit() || !IsAlive() || IsUnconscious())
            return;
        m_DICLeft = car;
        m_DICLeftAt = g_Game.GetTickTime();
        // Both the server and the player's own computer do this, so neither corrects the other.
        if (!g_Game.IsServer() && this != g_Game.GetPlayer())
            return;
        vector spot;
        if (car.DIC_ExitSpot(this, spot))
            SetPosition(spot);
    }

    // Brushing the machine one has just climbed out of, or still is climbing out of, is not being run over by it.
    override void RegisterTransportHit(Transport transport)
    {
        if (transport && transport == m_DICSeat && m_DICSeat.DIC_GuardsExit())
            return;
        if (transport && transport == m_DICLeft && g_Game.GetTickTime() - m_DICLeftAt < 1.5)
            return;
        super.RegisterTransportHit(transport);
    }
}
