// Local visual only. Never add a network entity to the tractor hierarchy.
class DI8_Part
{
    EntityAI source;
    EntityAI model;
    EntityAI carrier;
    vector offset[4];
    bool wheel;
    bool shell;
    bool hidden;

    void Finish(CarScript truck)
    {
        if (hidden && source && !source.IsPendingDeletion())
            source.SetInvisible(false);
        if (model && !model.IsPendingDeletion())
        {
            model.SetInvisible(true);
            if (truck && model.GetParent() == truck)
                truck.RemoveChild(model, true);
            g_Game.ObjectDelete(model);
        }
        model = null;
        hidden = false;
    }

    // Falls back to the class's own livery where DayZ reports it as "".
    void Paint() { HH_View.Paint(source, model); }

    void Phase(string key)
    {
        model.SetAnimationPhaseNow(key, source.GetAnimationPhase(key));
    }

    bool Capture()
    {
        vector a[4];
        vector b[4];
        carrier.GetRenderTransform(a);
        source.GetRenderTransform(b);
        vector test[4];
        Math3D.MatrixInvMultiply4(a, b, test);
        vector at = test[3];
        if (at.Length() <= 0.1 || at.Length() >= 10)
            return false;
        Math3D.MatrixOrthogonalize4(test);
        for (int i = 0; i < 4; i++)
            offset[i] = test[i];
        return true;
    }

    bool Build(CarScript truck, string kind, vector frame[4])
    {
        int flags = ECE_LOCAL | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD;
        Object obj = g_Game.CreateObjectEx(kind, truck.GetPosition(), flags);
        if (!obj)
            return false;
        model = EntityAI.Cast(obj);
        if (!model)
        {
            g_Game.ObjectDelete(obj);
            return false;
        }
        model.ClearFlags(EntityFlags.SOLID, false);
        if (dBodyIsSet(model))
            dBodyDestroy(model);
        if (dBodyIsSet(model) || model.IsFlagSet(EntityFlags.SOLID))
            return false;
        Paint();
        Compose(frame);
        if (!truck.AddChild(model, -1))
            return false;
        model.Update();
        return model.GetParent() == truck && model.IsFlagSet(EntityFlags.VISIBLE) && !dBodyIsSet(model);
    }

    void Compose(vector frame[4])
    {
        vector part[4];
        Math3D.MatrixMultiply4(frame, offset, part);
        if (shell)
        {
            part[0] = part[0] * -1.0;
            part[2] = part[2] * -1.0;
        }
        model.SetTransform(part);
    }
}

class DI_TowView : Managed
{
    static const float REPORT_INTERVAL = 0.1;
    static const float TOO_FAR = 12.0;

    protected CarScript m_Trailer;
    protected CarScript m_Tractor;
    protected CarScript m_Load;
    protected vector m_Eye;
    protected vector m_Point;
    protected vector m_LoadAt;
    protected vector m_LoadTurn;
    protected vector m_From;
    protected vector m_Target;
    protected float m_Fraction;
    protected bool m_Live;
    protected ref array<ref DI8_Part> m_Parts = new array<ref DI8_Part>;
    protected int m_Fork = -1;
    protected int m_Count;
    protected int m_MachineCount;
    protected int m_Retry;
    protected int m_LastPaint;
    protected string m_Kind;
    // Our own trailers name a copy for every part. Others may leave parts out.
    protected bool m_Strict;

    void DI_TowView(CarScript trailer)
    {
        m_Trailer = trailer;
        // The trailer's own copy for the driver's view, or "": then the real one stays in sight.
        m_Kind = trailer.ConfigGetString("diTowView");
        m_Strict = m_Kind.IndexOf("DI8_") == 0;
    }

    CarScript Tractor() { return m_Tractor; }

    void Pair(CarScript tractor, vector eye, vector point)
    {
        m_Eye = eye;
        m_Point = point;
        if (tractor == m_Tractor && (tractor || m_Parts.Count() == 0))
            return;
        End();
        m_Tractor = tractor;
        m_Load = null;
        m_Live = false;
        m_Retry = 0;
    }

    void Carry(CarScript load, vector at, vector turn)
    {
        if (load != m_Load || (!load && m_Fork >= 0))
            End();
        m_LoadAt = at;
        m_LoadTurn = turn;
        m_Load = load;
    }

    void End()
    {
        foreach (DI8_Part item : m_Parts)
            item.Finish(m_Tractor);
        m_Parts.Clear();
        m_Fork = -1;
    }

    protected string TypeFor(EntityAI source)
    {
        if (!m_Strict)
            return HH_View.Kind(source);
        string key = source.GetModelName();
        key.ToLower();
        switch (key)
        {
            case "hh_front": return "DI8_HH_front";
            case "hh_front_ruined": return "DI8_HH_front_ruined";
            case "hh_dual": return "DI8_HH_dual";
            case "hh_dual_ruined": return "DI8_HH_dual_ruined";
            case "di_hd24_dual": return "DI8_Dual";
            case "di_hd24_dual_ruined": return "DI8_Flat";
            case "hf_wheel": return "HF_DeckTyre";
            case "hf_wheel_ruined": return "HF_DeckFlat";
            case "hf_cylinder": return "HF_DeckTank";
        }
        return HH_View.Kind(source);
    }

    protected bool Group(CarScript source, string kind, vector frame[4], int count)
    {
        DI8_Part root = new DI8_Part;
        m_Parts.Insert(root);
        root.source = source;
        root.shell = true;
        Math3D.MatrixIdentity4(root.offset);
        if (!root.Build(m_Tractor, kind, frame))
            return false;
        for (int i = 0; i < count; i++)
        {
            EntityAI child = source.GetInventory().GetAttachmentFromIndex(i);
            if (!child || child.IsPendingDeletion())
                return false;
            // Only the wheels and tank have external proxies on the secured HF25.
            if (source == m_Load && !child.IsKindOf("HF_Wheel") && !child.IsKindOf("HF_PropaneCylinder"))
                continue;
            string label = TypeFor(child);
            if (label == "")
            {
                if (!m_Strict)
                    continue;
                Print("[DICore] towing view: unsupported part " + child.GetType());
                return false;
            }
            DI8_Part part = new DI8_Part;
            m_Parts.Insert(part);
            part.carrier = source;
            part.source = child;
            part.wheel = source == m_Trailer && child.IsKindOf("CarWheel");
            if (!part.Capture() || !part.Build(m_Tractor, label, frame))
                return false;
        }
        return true;
    }

    protected void Appearance()
    {
        m_LastPaint = g_Game.GetTime();
        DI8_Part body = m_Parts[0];
        body.Paint();
        if (!m_Strict)
        {
            HH_View.Pose(body.source, body.model, HH_View.Keys(m_Kind));
            return;
        }
        body.Phase("hh_lock");
        body.Phase("hh_machine");
        if (m_Kind == "DI8_SD48")
            body.Phase("di_leg");
        else
        {
            body.Phase("di_ring");
            body.Phase("di_jack");
            body.Phase("di_brake");
        }
    }

    protected bool Mount(vector deck[4], vector seat[4])
    {
        m_Count = m_Trailer.GetInventory().AttachmentCount();
        if (!Group(m_Trailer, m_Kind, deck, m_Count))
            return false;
        if (m_Load)
        {
            m_Fork = m_Parts.Count();
            m_MachineCount = m_Load.GetInventory().AttachmentCount();
            if (!Group(m_Load, "HF_DeckView", seat, m_MachineCount))
                return false;
            DI8_Part fork = m_Parts[m_Fork];
            fork.Phase("hf_lift");
            fork.Phase("hf_tilt");
            fork.Phase("hf_chain");
            fork.Phase("hf_ram");
            fork.Phase("hf_pitch");
            fork.Phase("hf_pump");
        }
        Appearance();
        foreach (DI8_Part item : m_Parts)
        {
            if (item.source.IsFlagSet(EntityFlags.VISIBLE))
            {
                item.hidden = true;
                item.source.SetInvisible(true);
            }
        }
        return true;
    }

    protected bool Present(vector deck[4], vector seat[4])
    {
        if (m_Parts.Count() == 0)
            return Mount(deck, seat);
        if (m_Count != m_Trailer.GetInventory().AttachmentCount())
            return false;
        if (m_Fork >= 0 && (!m_Load || m_Load.GetInventory().AttachmentCount() != m_MachineCount))
            return false;
        for (int i = 0; i < m_Parts.Count(); i++)
        {
            DI8_Part item = m_Parts[i];
            if (!item.source || item.source.IsPendingDeletion() || !item.model || item.model.IsPendingDeletion() || item.model.GetParent() != m_Tractor || dBodyIsSet(item.model))
                return false;
            if (!item.shell && item.source.GetHierarchyParent() != item.carrier)
                return false;
            if (item.wheel)
                item.Capture();
            if (m_Fork >= 0 && i >= m_Fork)
                item.Compose(seat);
            else
                item.Compose(deck);
            item.model.Update();
        }
        if (g_Game.GetTime() - m_LastPaint >= 150)
            Appearance();
        return true;
    }

    protected vector Sample()
    {
        return m_From + (m_Target - m_From) * m_Fraction;
    }

    void Aim(float head, float pitch, float roll)
    {
        vector next = Vector(head, pitch, roll);
        if (m_Live && next == m_Target)
            return;
        if (m_Live)
        {
            m_From = Sample();
            m_From[0] = head + Wrap(m_From[0] - head);
        }
        else
            m_From = next;
        m_Target = next;
        m_Fraction = 0;
        m_Live = true;
    }

    static float Heading(vector way) { return Math.Atan2(way[0], way[2]) * Math.RAD2DEG; }

    static float Wrap(float degrees)
    {
        while (degrees > 180)
            degrees -= 360;
        while (degrees < -180)
            degrees += 360;
        return degrees;
    }

    // Level side and matching up of a direction.
    protected static void Level(vector way, out vector side, out vector up)
    {
        float flat = Math.Max(0.01, Math.Sqrt(way[0] * way[0] + way[2] * way[2]));
        side = Vector(way[2] / flat, 0, -way[0] / flat);
        up = Vector(way[1] * side[2], way[2] * side[0] - way[0] * side[2], -way[1] * side[0]);
    }

    // Server: heading from the towing vehicle's, slope and sideways lean of the trailer.
    static void Report(CarScript trailer, CarScript tractor, out float head, out float pitch, out float roll)
    {
        vector a[4];
        vector b[4];
        trailer.GetTransform(a);
        tractor.GetTransform(b);
        head = Wrap(Heading(a[2]) - Heading(b[2]));
        pitch = Math.Asin(Math.Clamp(a[2][1], -1, 1)) * Math.RAD2DEG;
        vector side;
        vector up;
        Level(a[2], side, up);
        roll = Math.Asin(Math.Clamp(vector.Dot(a[0], up), -1, 1)) * Math.RAD2DEG;
    }

    protected void Pose(vector cab[4], out vector pose[4])
    {
        vector angles = Sample() * Math.DEG2RAD;
        float h = Heading(cab[2]) * Math.DEG2RAD + angles[0];
        float flat = Math.Cos(angles[1]);
        vector way = Vector(Math.Sin(h) * flat, Math.Sin(angles[1]), Math.Cos(h) * flat);
        vector side;
        vector up;
        Level(way, side, up);
        float s = Math.Sin(angles[2]);
        float c = Math.Cos(angles[2]);
        pose[0] = side * c + up * s;
        pose[1] = up * c - side * s;
        pose[2] = way;
        vector pin = m_Point.Multiply4(cab);
        vector off = pose[0] * m_Eye[0] + pose[1] * m_Eye[1] + pose[2] * m_Eye[2];
        pose[3] = Vector(pin[0] - off[0], pin[1] - off[1], pin[2] - off[2]);
    }

    // Run from the gameplay update. The child transforms contain articulation
    // only. Translation follows the cab's render hierarchy between updates.
    void Frame(float dt)
    {
        if (g_Game.IsServer() || !m_Tractor || m_Kind == "")
            return;
        int now = g_Game.GetTime();
        if (now < m_Retry)
            return;
        if (!g_Game.GetPlayer() || m_Tractor.CrewDriver() != g_Game.GetPlayer() || !m_Tractor.IsOwner() || m_Tractor.IsPendingDeletion() || m_Trailer.IsPendingDeletion() || (m_Load && (m_Load.IsPendingDeletion() || m_Load.IsOwner())))
        {
            if (m_Parts.Count() > 0)
                End();
            return;
        }
        vector cab[4];
        vector deck[4];
        vector world[4];
        vector seat[4];
        m_Tractor.GetRenderTransform(cab);
        m_Fraction = Math.Min(1.0, m_Fraction + dt / REPORT_INTERVAL);
        Pose(cab, world);
        if (vector.Distance(world[3], m_Trailer.GetPosition()) > TOO_FAR)
        {
            End();
            return;
        }
        Math3D.MatrixInvMultiply4(cab, world, deck);
        Math3D.MatrixOrthogonalize4(deck);
        vector arm = deck[0] * m_Eye[0] + deck[1] * m_Eye[1] + deck[2] * m_Eye[2];
        deck[3] = m_Point - arm;
        if (m_Load)
            Deck(deck, m_LoadAt, m_LoadTurn, seat);
        if (!Present(deck, seat))
        {
            End();
            m_Retry = now + 2000;
            return;
        }
    }


    // A place on a deck, from its position and angles there, in world axes.
    static void Deck(vector deck[4], vector at, vector turn, out vector pose[4])
    {
        vector seen[4];
        vector basis[3];
        Math3D.YawPitchRollMatrix(turn, basis);
        seen[0] = basis[0];
        seen[1] = basis[1];
        seen[2] = basis[2];
        seen[3] = at;
        Math3D.MatrixMultiply4(deck, seen, pose);
    }

    static void Place(CarScript trailer, CarScript load, out vector at, out vector turn)
    {
        vector deck[4];
        vector pose[4];
        vector seen[4];
        vector basis[3];
        trailer.GetTransform(deck);
        load.GetTransform(pose);
        Math3D.MatrixInvMultiply4(deck, pose, seen);
        at = seen[3];
        basis[0] = seen[0];
        basis[1] = seen[1];
        basis[2] = seen[2];
        turn = Math3D.MatrixToAngles(basis);
        for (int i = 0; i < 3; i++)
        {
            if (turn[i] > 180)
                turn[i] = turn[i] - 360;
        }
    }

}
