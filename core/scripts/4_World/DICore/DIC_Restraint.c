// Core's own restraint, for every registered deck whose mod has none itself. Server only.
//
// Each machine is held by a rigid joint between both bodies, made where the machine stands. The
// joint also ends the contacts between the two, so nothing can shake loose or wedge.
class DIC_Tie
{
    CarScript m_Machine;
    PhysicsFixedJoint m_Joint;
}

class DIC_Restraint
{
    protected CarScript m_Deck;
    protected ref array<ref DIC_Tie> m_Ties = new array<ref DIC_Tie>;
    // Looks for saved machines this many more times, once a second.
    protected int m_Looks;
    protected bool m_Ticking;

    void DIC_Restraint(CarScript deck)
    {
        m_Deck = deck;
    }

    void ~DIC_Restraint()
    {
        Stop();
    }

    protected void Start()
    {
        if (m_Ticking || !g_Game)
            return;
        m_Ticking = true;
        g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(Tick, 1000, true);
    }

    protected void Stop()
    {
        if (!m_Ticking)
            return;
        m_Ticking = false;
        if (g_Game && g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY))
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(Tick);
    }

    // Once per physics step.
    void Press(float dt)
    {
        foreach (DIC_Tie tie : m_Ties)
        {
            if (tie.m_Joint)
                DIC_Bond.Press(m_Deck, tie.m_Machine, dt);
        }
    }

    int Count()
    {
        return m_Ties.Count();
    }

    bool Holds(CarScript machine)
    {
        foreach (DIC_Tie tie : m_Ties)
        {
            if (machine && tie.m_Machine == machine)
                return true;
        }
        return false;
    }

    static bool Empty(CarScript machine)
    {
        for (int i = 0; i < machine.CrewSize(); i++)
        {
            if (machine.CrewMember(i))
                return false;
        }
        return true;
    }

    protected static bool Solid(CarScript car)
    {
        return car && !car.IsPendingDeletion() && dBodyIsSet(car) && dBodyIsDynamic(car);
    }

    // Every registered machine on this deck, the rearmost first.
    void Aboard(array<CarScript> machines)
    {
        machines.Clear();
        DIC_Deck deck = m_Deck.DIC_AsDeck();
        if (!deck)
            return;
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        vector middle = m_Deck.ModelToWorld(Vector(0, deck.m_Floor, (deck.m_Back + deck.m_Front) * 0.5));
        g_Game.GetObjectsAtPosition3D(middle, deck.Length() * 0.5 + 2.5, nearby, proxies);
        foreach (Object obj : nearby)
        {
            CarScript machine = CarScript.Cast(obj);
            if (!machine || machine == m_Deck || machine.IsPendingDeletion() || !machine.DIC_AsMachine() || !deck.Over(m_Deck.WorldToModel(machine.GetPosition())))
                continue;
            vector p = m_Deck.WorldToModel(machine.GetPosition());
            int at = 0;
            while (at < machines.Count())
            {
                vector q = m_Deck.WorldToModel(machines[at].GetPosition());
                if (q[2] > p[2])
                    break;
                at++;
            }
            machines.InsertAt(machine, at);
        }
    }

    // One machine, or every loose one on the deck when machine is null. Returns what to tell the player.
    string Secure(CarScript machine = null)
    {
        DIC_Deck deck = m_Deck.DIC_AsDeck();
        if (!deck)
            return "This vehicle has no registered deck.";
        if (GetVelocity(m_Deck).Length() > 0.3)
            return "Stop the vehicle first.";
        array<CarScript> aboard = new array<CarScript>;
        Aboard(aboard);
        array<CarScript> loose = new array<CarScript>;
        array<ref DIC_Stand> held = new array<ref DIC_Stand>;
        foreach (CarScript each : aboard)
        {
            if (Holds(each))
            {
                DIC_Stand standing = each.DIC_StandOn(m_Deck);
                held.Insert(standing);
            }
            else if (!machine || each == machine)
                loose.Insert(each);
        }
        if (loose.Count() == 0)
            return "There is no loose machine on the deck.";
        bool alone = aboard.Count() == 1;
        // All or nothing: judge everything before the first chain goes on.
        foreach (CarScript next : loose)
        {
            string name = "";
            if (!alone)
                name = next.DIC_Name() + ": ";
            DIC_Stand stand = next.DIC_StandOn(m_Deck);
            string refusal = DIC_Plan.Refusal(deck, stand, held, 0, alone);
            if (refusal == "" && (!Empty(next) || next.EngineIsOn() || GetVelocity(next).Length() > 0.3))
                refusal = "Stop, switch off and get out of the machine.";
            if (refusal == "")
                refusal = next.DIC_StowRefusal();
            if (refusal != "")
                return name + refusal;
            held.Insert(stand);
        }
        int done = 0;
        foreach (CarScript ready : loose)
        {
            if (!Tie(ready))
                break;
            done++;
        }
        if (done < loose.Count())
        {
            for (int i = 0; i < done; i++)
                Free(loose[i]);
            return "No physics connection. Move the vehicle a little and try again.";
        }
        if (done == 1)
            return loose[0].DIC_Name() + " secured.";
        return done.ToString() + " machines secured.";
    }

    // One machine, or all of them when machine is null.
    string Release(CarScript machine = null)
    {
        if (GetVelocity(m_Deck).Length() > 0.3)
            return "Stop the vehicle first.";
        int done = 0;
        for (int i = m_Ties.Count() - 1; i >= 0; i--)
        {
            CarScript each = m_Ties[i].m_Machine;
            if (machine && each != machine)
                continue;
            Free(each);
            done++;
        }
        if (done == 0)
            return "Nothing is tied down here.";
        return "Restraints released.";
    }

    protected bool Tie(CarScript machine)
    {
        if (!Join(machine))
            return false;
        vector at;
        vector turn;
        Seat(machine, at, turn);
        DIC_Ledger.Tie(m_Deck, machine, at, turn);
        return true;
    }

    protected void Free(CarScript machine)
    {
        if (machine)
            DIC_Ledger.Untie(machine);
        Part(machine);
    }

    // Joint points are relative to the bodies' mass centres. The common point is the machine's.
    protected bool Join(CarScript machine)
    {
        if (!Solid(m_Deck) || !Solid(machine) || Holds(machine))
            return false;
        vector mine = dBodyGetCenterOfMass(m_Deck);
        vector its = dBodyGetCenterOfMass(machine);
        vector there = machine.ModelToWorld(its);
        vector anchor = m_Deck.WorldToModel(there) - mine;
        anchor[1] = anchor[1] + Perch(machine);
        PhysicsFixedJoint joint = DIC_Bond.Tie(m_Deck, machine, anchor);
        if (!joint)
            return false;
        DIC_Tie tie = new DIC_Tie;
        tie.m_Machine = machine;
        tie.m_Joint = joint;
        m_Ties.Insert(tie);
        dBodyActive(m_Deck, ActiveState.ACTIVE);
        dBodyActive(machine, ActiveState.ACTIVE);
        machine.DIC_SetCarrier(m_Deck);
        machine.DIC_OnTied(m_Deck);
        Start();
        return true;
    }

    // DayZ's springs push a machine up without pushing the deck down. A machine on hard springs
    // states as ride the height at which they hang free, so that the deck carries its weight.
    protected float Perch(CarScript machine)
    {
        DIC_Machine kind = machine.DIC_AsMachine();
        DIC_Deck deck = m_Deck.DIC_AsDeck();
        if (!kind || !deck || kind.m_Ride < 0 || m_Deck.DIC_TakesWeight())
            return 0;
        vector at = m_Deck.WorldToModel(machine.GetPosition());
        return Math.Clamp(deck.m_Floor + kind.m_Ride - at[1], 0, 0.08);
    }

    // Undo the joint only. The ledger keeps its entry, so a restart finds the machine again.
    void Part(CarScript machine)
    {
        for (int i = m_Ties.Count() - 1; i >= 0; i--)
        {
            DIC_Tie tie = m_Ties[i];
            if (tie.m_Machine != machine)
                continue;
            if (tie.m_Joint)
                tie.m_Joint.Destroy();
            tie.m_Joint = null;
            m_Ties.RemoveOrdered(i);
            if (!machine)
                continue;
            machine.DIC_SetCarrier(null);
            if (Solid(machine))
                dBodyActive(machine, ActiveState.ACTIVE);
            machine.DIC_OnReleased(m_Deck);
        }
        if (m_Ties.Count() == 0 && m_Looks <= 0)
            Stop();
    }

    void PartAll()
    {
        while (m_Ties.Count() > 0)
            Part(m_Ties[0].m_Machine);
        m_Looks = 0;
        Stop();
    }

    protected void Seat(CarScript machine, out vector at, out vector turn)
    {
        vector deck[4];
        vector load[4];
        vector relative[4];
        vector basis[3];
        m_Deck.GetTransform(deck);
        machine.GetTransform(load);
        Math3D.MatrixInvMultiply4(deck, load, relative);
        basis[0] = relative[0];
        basis[1] = relative[1];
        basis[2] = relative[2];
        at = relative[3];
        turn = Math3D.MatrixToAngles(basis);
    }

    // ------------------------------------------------------------ after a restart
    void Resume()
    {
        array<DIC_LedgerEntry> saved = new array<DIC_LedgerEntry>;
        DIC_Ledger.Of(m_Deck, saved);
        if (saved.Count() == 0)
            return;
        m_Looks = 180;
        Start();
    }

    // Something that was tied down before the restart stands here and is not held yet.
    bool Waiting()
    {
        array<DIC_LedgerEntry> saved = new array<DIC_LedgerEntry>;
        DIC_Ledger.Of(m_Deck, saved);
        if (saved.Count() == 0)
            return false;
        array<CarScript> aboard = new array<CarScript>;
        Aboard(aboard);
        foreach (CarScript each : aboard)
        {
            foreach (DIC_LedgerEntry entry : saved)
            {
                if (DIC_Ledger.Id(each) == entry.machine && !Holds(each))
                    return true;
            }
        }
        return false;
    }

    protected void Tick()
    {
        if (!m_Deck || m_Deck.IsPendingDeletion())
        {
            PartAll();
            return;
        }
        for (int i = m_Ties.Count() - 1; i >= 0; i--)
        {
            CarScript machine = m_Ties[i].m_Machine;
            if (!machine || machine.IsPendingDeletion())
                Part(machine);
        }
        if (m_Looks > 0)
            Look();
        if (m_Ties.Count() == 0 && m_Looks <= 0)
            Stop();
    }

    protected void Look()
    {
        m_Looks--;
        array<DIC_LedgerEntry> saved = new array<DIC_LedgerEntry>;
        DIC_Ledger.Of(m_Deck, saved);
        array<CarScript> aboard = new array<CarScript>;
        Aboard(aboard);
        int missing = 0;
        foreach (DIC_LedgerEntry entry : saved)
        {
            CarScript found;
            foreach (CarScript each : aboard)
            {
                if (DIC_Ledger.Id(each) == entry.machine)
                    found = each;
            }
            if (found && Holds(found))
                continue;
            missing++;
            if (!found || !Settled(m_Deck) || !Settled(found) || !Empty(found) || found.EngineIsOn())
                continue;
            Reseat(found, entry);
            if (Join(found))
                missing--;
        }
        if (missing == 0)
            m_Looks = 0;
        else if (m_Looks == 0)
            Print("[DICore] " + m_Deck.GetType() + ": " + missing.ToString() + " machine(s) tied down before the restart are not on the deck.");
    }

    // Loaded, awake and standing on its own wheels.
    protected static bool Settled(CarScript car)
    {
        if (!Solid(car))
            return false;
        dBodyActive(car, ActiveState.ACTIVE);
        if (GetVelocity(car).Length() > 0.06 || dBodyGetAngularVelocity(car).Length() > 0.05)
            return false;
        int touching = 0;
        for (int i = 0; i < car.WheelCount(); i++)
        {
            if (car.WheelHasContact(i))
                touching++;
        }
        return touching >= 2;
    }

    // Back exactly where it was tied down.
    protected void Reseat(CarScript machine, DIC_LedgerEntry entry)
    {
        vector deck[4];
        vector load[4];
        vector relative[4];
        vector basis[3];
        vector turn = Vector(entry.place[3], entry.place[4], entry.place[5]);
        Math3D.YawPitchRollMatrix(turn, basis);
        relative[0] = basis[0];
        relative[1] = basis[1];
        relative[2] = basis[2];
        relative[3] = Vector(entry.place[0], entry.place[1], entry.place[2]);
        m_Deck.GetTransform(deck);
        Math3D.MatrixMultiply4(deck, relative, load);
        machine.SetTransform(load);
        SetVelocity(machine, GetVelocity(m_Deck));
        dBodyActive(machine, ActiveState.ACTIVE);
        machine.Synchronize();
    }
}
