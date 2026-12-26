// DI_TowView draws the trailer and its load hung from the driver's own cab. It built
// every secured machine from the HF25's body. Here the machine's own copies are used
// (HH_View). The poses, the timing and the HF25 are as before.
class DI_MachinePart : DI8_Part
{
    protected ref TStringArray m_Keys;
    // Batteries, radiators and the like have no copy. They must not stay behind on the road.
    protected ref array<EntityAI> m_Small;

    void Drop(EntityAI small)
    {
        if (!small.IsFlagSet(EntityFlags.VISIBLE))
            return;
        if (!m_Small)
            m_Small = new array<EntityAI>;
        m_Small.Insert(small);
        small.SetInvisible(true);
    }

    int Dropped()
    {
        if (!m_Small)
            return 0;
        return m_Small.Count();
    }

    override void Finish(CarScript truck)
    {
        super.Finish(truck);
        if (!m_Small)
            return;
        foreach (EntityAI small : m_Small)
        {
            if (small && !small.IsPendingDeletion())
                small.SetInvisible(false);
        }
        m_Small.Clear();
    }

    void Follow(string kind) { m_Keys = HH_View.Keys(kind); }

    override void Paint() { HH_View.Paint(source, model); }

    // Mount() asks for the HF25's mast here. This part follows its own list.
    override void Phase(string key) {}

    void Refresh()
    {
        if (!source || !model)
            return;
        Paint();
        HH_View.Pose(source, model, m_Keys);
        if (!shell)
            Fit();
    }

    // Where the part sits on the machine now: a tool moves with its boom.
    bool Fit()
    {
        vector a[4];
        vector b[4];
        vector seen[4];
        carrier.GetRenderTransform(a);
        source.GetRenderTransform(b);
        Math3D.MatrixInvMultiply4(a, b, seen);
        vector at = seen[3];
        if (at.Length() > 25)
            return false;
        Math3D.MatrixOrthogonalize4(seen);
        // A static model looks the other way than the same model on a vehicle or as an item.
        offset[0] = seen[0] * -1.0;
        offset[1] = seen[1];
        offset[2] = seen[2] * -1.0;
        offset[3] = seen[3];
        return true;
    }
}

// A part of a machine secured beside the first one. Both are fixed to the same deck, so
// its place is kept in the first machine's frame, from when the picture was put together:
// two moving vehicles are never compared again on the road.
class DI_MatePart : DI_MachinePart
{
    vector m_Mate[4];
    bool m_Turned;

    void Beside(vector mate[4])
    {
        for (int i = 0; i < 4; i++)
            m_Mate[i] = mate[i];
    }

    override void Refresh()
    {
        if (!source || !model)
            return;
        Paint();
        if (m_Keys)
            HH_View.Pose(source, model, m_Keys);
    }

    bool Settle()
    {
        vector own[4];
        vector seen[4];
        if (shell)
        {
            for (int i = 0; i < 4; i++)
                offset[i] = m_Mate[i];
            return true;
        }
        if (m_Turned)
        {
            if (!Fit())
                return false;
        }
        else if (!Capture())
            return false;
        for (int j = 0; j < 4; j++)
            own[j] = offset[j];
        Math3D.MatrixMultiply4(m_Mate, own, seen);
        for (int k = 0; k < 4; k++)
            offset[k] = seen[k];
        return true;
    }
}

// A chain on the towed deck. It lies in the deck's frame as it was laid.
class DI_ChainPart : DI8_Part
{
    override void Paint() {}
    override void Phase(string key) {}

    bool Lie(EntityAI chain, CarScript deck)
    {
        source = chain;
        carrier = deck;
        shell = true;
        if (!source)
            return false;
        vector a[4];
        vector b[4];
        vector seen[4];
        deck.GetRenderTransform(a);
        chain.GetRenderTransform(b);
        Math3D.MatrixInvMultiply4(a, b, seen);
        Math3D.MatrixOrthogonalize4(seen);
        // Compose() turns every static body round. A chain is static to begin with.
        offset[0] = seen[0] * -1.0;
        offset[1] = seen[1];
        offset[2] = seen[2] * -1.0;
        offset[3] = seen[3];
        return true;
    }
}

modded class DI_TowView
{
    protected int m_ChainStamp;

    protected ref array<CarScript> m_Mates = new array<CarScript>;
    protected CarScript m_ViewOf;
    protected string m_ViewKind;

    // A machine without a copy of its own is left alone: the driver sees the real one.
    override void Carry(CarScript load, vector at, vector turn)
    {
        if (load != m_ViewOf)
        {
            m_ViewOf = load;
            m_ViewKind = HH_View.Kind(load);
            if (load && m_ViewKind == "")
                Print("[DICore] towing view: " + load.GetType() + " has no hhView. Showing the real machine.");
        }
        if (m_ViewKind == "")
            load = null;
        super.Carry(load, at, turn);
    }

    override protected bool Group(CarScript source, string kind, vector frame[4], int count)
    {
        if (source != m_Load)
        {
            if (!super.Group(source, kind, frame, count))
                return false;
            return source != m_Trailer || Chains(frame);
        }
        if (!Primary(source, kind, frame, count))
            return false;
        m_Mates.Clear();
        m_Trailer.DIC_Mates(m_Mates);
        foreach (CarScript mate : m_Mates)
        {
            if (!Beside(source, mate, frame))
                return false;
        }
        return true;
    }

    // Machines beside the first came or went: put the picture together again.
    override protected bool Present(vector deck[4], vector seat[4])
    {
        array<EntityAI> chains = new array<EntityAI>;
        if (m_Parts.Count() > 0 && m_Trailer.DIC_ChainModels(chains) != m_ChainStamp)
            End();
        if (m_Parts.Count() > 0 && m_Fork >= 0)
        {
            array<CarScript> now = new array<CarScript>;
            m_Trailer.DIC_Mates(now);
            bool same = now.Count() == m_Mates.Count();
            for (int i = 0; i < now.Count() && same; i++)
                same = now[i] == m_Mates[i];
            if (!same)
                End();
        }
        return super.Present(deck, seat);
    }

    protected bool Chains(vector frame[4])
    {
        array<EntityAI> chains = new array<EntityAI>;
        m_ChainStamp = m_Trailer.DIC_ChainModels(chains);
        foreach (EntityAI chain : chains)
        {
            DI_ChainPart part = new DI_ChainPart;
            m_Parts.Insert(part);
            if (!part.Lie(chain, m_Trailer) || !part.Build(m_Tractor, DIC_Chains.MODEL, frame))
                return false;
            part.model.SetAnimationPhase("dic_slack", part.source.GetAnimationPhase("dic_slack"));
        }
        return true;
    }

    protected bool Beside(CarScript first, CarScript mate, vector frame[4])
    {
        string kind = HH_View.Kind(mate);
        if (kind == "")
            return true;
        vector a[4];
        vector b[4];
        vector seen[4];
        first.GetTransform(a);
        mate.GetTransform(b);
        Math3D.MatrixInvMultiply4(a, b, seen);
        Math3D.MatrixOrthogonalize4(seen);
        vector at = seen[3];
        if (at.Length() > 12)
            return false;
        if (!Mate(mate, mate, kind, seen, frame))
            return false;
        DI_MachinePart body = DI_MachinePart.Cast(m_Parts[m_Parts.Count() - 1]);
        for (int i = 0; i < mate.GetInventory().AttachmentCount(); i++)
        {
            EntityAI child = mate.GetInventory().GetAttachmentFromIndex(i);
            string label = HH_View.Kind(child);
            if (label == "")
                body.Drop(child);
            else if (!Mate(mate, child, label, seen, frame))
                return false;
        }
        return true;
    }

    protected bool Mate(CarScript machine, EntityAI source, string kind, vector place[4], vector frame[4])
    {
        DI_MatePart part = new DI_MatePart;
        m_Parts.Insert(part);
        part.source = source;
        part.carrier = machine;
        part.shell = source == machine;
        part.m_Turned = kind.IndexOf("HF_Deck") != 0;
        part.Follow(kind);
        part.Beside(place);
        if (!part.Settle())
            return false;
        return part.Build(m_Tractor, kind, frame);
    }

    protected bool Primary(CarScript source, string kind, vector frame[4], int count)
    {
        if (m_ViewKind == "HF_DeckView")
            return super.Group(source, kind, frame, count);
        if (!Copy(source, source, m_ViewKind, frame))
            return false;
        DI_MachinePart body = DI_MachinePart.Cast(m_Parts[m_Parts.Count() - 1]);
        for (int i = 0; i < count; i++)
        {
            EntityAI child = source.GetInventory().GetAttachmentFromIndex(i);
            if (!child || child.IsPendingDeletion())
                return false;
            string label = HH_View.Kind(child);
            if (label == "")
                body.Drop(child);
            else if (!Copy(source, child, label, frame))
                return false;
        }
        return true;
    }

    protected bool Copy(CarScript machine, EntityAI source, string kind, vector frame[4])
    {
        DI_MachinePart part = new DI_MachinePart;
        m_Parts.Insert(part);
        part.source = source;
        part.Follow(kind);
        if (source == machine)
        {
            part.shell = true;
            Math3D.MatrixIdentity4(part.offset);
        }
        else
        {
            part.carrier = machine;
            if (!part.Fit())
                return false;
        }
        return part.Build(m_Tractor, kind, frame);
    }

    override protected void Appearance()
    {
        super.Appearance();
        if (m_Fork < 0)
            return;
        for (int i = m_Fork; i < m_Parts.Count(); i++)
        {
            DI_MachinePart part = DI_MachinePart.Cast(m_Parts[i]);
            if (part)
                part.Refresh();
        }
    }
}
