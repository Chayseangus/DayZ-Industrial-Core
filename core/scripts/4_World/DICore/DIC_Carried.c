// What a pack may answer for its own vehicle. Every vehicle has these, so a carrier can ask any
// machine without knowing its class. The defaults suit a plain car.
modded class CarScript
{
    // Network identity of the carrier that Core's own restraint ties this vehicle to.
    protected int m_DICCarrierLow;
    protected int m_DICCarrierHigh;
    // Server: this vehicle's own ties, when it is a deck.
    protected ref DIC_Restraint m_DICRestraint;
    // Client: ends the contacts with the carrier, which the server's joint ends there.
    protected CarScript m_DICPairWith;
    protected dBlock m_DICPair;
    protected bool m_DICFollowing;
    // Client: the chains drawn on this deck.
    protected ref DIC_Chains m_DICChains;

    void CarScript()
    {
        RegisterNetSyncVariableInt("m_DICCarrierLow");
        RegisterNetSyncVariableInt("m_DICCarrierHigh");
    }

    // Server: what still has to be stowed before this machine may be tied down, or "".
    string DIC_StowRefusal()
    {
        return "";
    }

    // Server: the machine has just been tied down on, or released from, this carrier.
    void DIC_OnTied(CarScript carrier)
    {
    }

    void DIC_OnReleased(CarScript carrier)
    {
    }

    // Name used in messages.
    string DIC_Name()
    {
        return GetDisplayName();
    }

    DIC_Machine DIC_AsMachine()
    {
        return DIC_Registry.Machine(GetType());
    }

    DIC_Deck DIC_AsDeck()
    {
        return DIC_Registry.Deck(GetType());
    }

    // Server: how this machine stands on that carrier, or null when it is no machine.
    DIC_Stand DIC_StandOn(CarScript carrier)
    {
        DIC_Machine m = DIC_AsMachine();
        if (!m || !carrier)
            return null;
        float mass = m.m_Mass;
        if (mass <= 0 && dBodyIsSet(this))
            mass = dBodyGetMass(this);
        vector ours = GetDirection();
        float turn = Math.Atan2(vector.Dot(carrier.GetDirectionAside(), ours), vector.Dot(carrier.GetDirection(), ours)) * Math.RAD2DEG;
        float up = Math.Clamp(vector.Dot(carrier.GetDirectionUp(), GetDirectionUp()), -1, 1);
        float tilt = Math.Acos(up) * Math.RAD2DEG;
        vector at = carrier.WorldToModel(GetPosition());
        DIC_Stand stand = new DIC_Stand(m, DIC_Name(), mass, at, turn, tilt);
        for (int i = 0; i < GetInventory().AttachmentCount(); i++)
        {
            EntityAI part = GetInventory().GetAttachmentFromIndex(i);
            if (part)
                stand.m_Ahead = Math.Max(stand.m_Ahead, DIC_Registry.Reach(part.GetType()));
        }
        return stand;
    }

    // ------------------------------------------------------------ answers of a carrier
    // A carrier with restraints of its own answers false here and overrides DIC_Carries().
    bool DIC_OwnRestraint()
    {
        return false;
    }

    // Should this deck be given the weight of what is tied down on it? See DIC_Bond.Press(). Yes for
    // decks that Core ties on, unless their config says weigh=0. A carrier of its own kind decides itself.
    bool DIC_TakesWeight()
    {
        DIC_Deck deck = DIC_AsDeck();
        return deck && deck.m_Weigh && !DIC_OwnRestraint();
    }

    // And now? A trailer that nothing holds up in front would tip over backwards under a load at its tail.
    // It only needs the weight to follow through a bend, so it only has it while coupled.
    bool DIC_Pressed()
    {
        return DIC_TakesWeight();
    }

    override void EOnPostSimulate(IEntity other, float timeSlice)
    {
        super.EOnPostSimulate(other, timeSlice);
        if (m_DICRestraint && m_DICRestraint.Count() > 0 && g_Game.IsServer() && DIC_Pressed())
            m_DICRestraint.Press(timeSlice);
    }

    // Does Core tie machines down on this vehicle?
    bool DIC_UsesCore()
    {
        return !DIC_OwnRestraint() && DIC_AsDeck() != null;
    }

    protected DIC_Restraint DIC_Restraints()
    {
        if (!m_DICRestraint)
            m_DICRestraint = new DIC_Restraint(this);
        return m_DICRestraint;
    }

    // Server: tie down or release one machine, or all with null. Returns what to tell the player.
    string DIC_Secure(CarScript machine = null)
    {
        if (!g_Game.IsServer() || !DIC_UsesCore())
            return "This vehicle has no restraints of Core's.";
        return DIC_Restraints().Secure(machine);
    }

    string DIC_Release(CarScript machine = null)
    {
        if (!g_Game.IsServer() || !DIC_UsesCore())
            return "This vehicle has no restraints of Core's.";
        return DIC_Restraints().Release(machine);
    }

    // The machines tied down here beside the first one, for the driver's view of a towed trailer.
    void DIC_Mates(array<CarScript> machines)
    {
        array<CarScript> tied = new array<CarScript>;
        DIC_Tied(tied);
        machines.Clear();
        for (int i = 1; i < tied.Count(); i++)
            machines.Insert(tied[i]);
    }

    // ------------------------------------------------------------ chains, on the players' computers
    // A deck that shows a chain set of its own model for this machine answers true.
    bool DIC_DrawsTies(CarScript machine)
    {
        return false;
    }

    // A machine that shows its own chains on this carrier answers true.
    bool DIC_DrawsOwnTies(CarScript carrier)
    {
        return false;
    }

    protected void DIC_ChainTick()
    {
        if (IsPendingDeletion())
            return;
        if (!m_DICChains)
            m_DICChains = new DIC_Chains(this);
        m_DICChains.Tick();
    }

    // The chains drawn on this deck now, for the driver's view of a towed trailer.
    int DIC_ChainModels(array<EntityAI> models)
    {
        models.Clear();
        if (!m_DICChains)
            return 0;
        m_DICChains.Models(models);
        return m_DICChains.Stamp();
    }

    // Server and clients: what Core ties down here, the rearmost first.
    void DIC_Tied(array<CarScript> machines)
    {
        machines.Clear();
        if (!DIC_UsesCore())
            return;
        array<CarScript> aboard = new array<CarScript>;
        DIC_Aboard(aboard);
        foreach (CarScript each : aboard)
        {
            if (DIC_Carries(each))
                machines.Insert(each);
        }
    }

    // Every registered machine on this deck, the rearmost first.
    void DIC_Aboard(array<CarScript> machines)
    {
        DIC_Restraints().Aboard(machines);
    }

    // Is this very machine tied down here? True on server and clients.
    bool DIC_Carries(CarScript machine)
    {
        return machine && machine.DIC_CarrierIs(this);
    }

    bool DIC_CarrierIs(CarScript carrier)
    {
        if (!carrier || (m_DICCarrierLow == 0 && m_DICCarrierHigh == 0))
            return false;
        int low, high;
        carrier.GetNetworkID(low, high);
        return low == m_DICCarrierLow && high == m_DICCarrierHigh;
    }

    // Server, from the restraint.
    void DIC_SetCarrier(CarScript carrier)
    {
        m_DICCarrierLow = 0;
        m_DICCarrierHigh = 0;
        if (carrier)
            carrier.GetNetworkID(m_DICCarrierLow, m_DICCarrierHigh);
        SetSynchDirty();
    }

    override void AfterStoreLoad()
    {
        super.AfterStoreLoad();
        if (g_Game.IsServer() && DIC_UsesCore())
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DIC_Resume, 5000, false);
    }

    protected void DIC_Resume()
    {
        DIC_Restraints().Resume();
    }

    // DayZ's economy gives vanilla vehicles that no event spawned a lifetime of 3 seconds: with no
    // player near they vanish, also from a deck and after a restart. One that is tied down or
    // coupled belongs to its trailer, so it keeps an hour in hand; let go, that hour runs out.
    static const float DIC_LIFE = 3600;

    override void EEInit()
    {
        super.EEInit();
        if (g_Game.IsServer())
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DIC_StayAlive, 2000, true);
        else if (DIC_AsDeck())
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DIC_ChainTick, 1000, true);
    }

    protected void DIC_StayAlive()
    {
        // Ours have weeks, so this ends here for them.
        if (GetLifetime() >= DIC_LIFE * 0.9 || IsPendingDeletion())
            return;
        if (DIC_IsTowing() || DIC_TiedTo())
            SetLifetime(DIC_LIFE);
    }

    bool DIC_IsTowing()
    {
        if (!m_DITows)
            return false;
        foreach (DI_HitchLink link : m_DITows)
        {
            if (link && link.Joined())
                return true;
        }
        return false;
    }

    // Joints go before either body does.
    override void EEDelete(EntityAI parent)
    {
        if (g_Game && g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY))
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(DIC_ChainTick);
        if (m_DICChains)
            m_DICChains.End();
        m_DICChains = null;
        if (g_Game && g_Game.IsServer())
        {
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(DIC_Resume);
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(DIC_StayAlive);
            if (m_DICRestraint)
                m_DICRestraint.PartAll();
            CarScript carrier = CarScript.Cast(g_Game.GetObjectByNetworkId(m_DICCarrierLow, m_DICCarrierHigh));
            if (carrier && carrier != this && carrier.DIC_CarrierOf(this))
                carrier.DIC_Lose(this);
        }
        DIC_Unpair();
        super.EEDelete(parent);
    }

    // ------------------------------------------------------------ the players' computers
    // No joint between a predicted and a remote vehicle: only their contacts end.
    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        bool tied = m_DICCarrierLow != 0 || m_DICCarrierHigh != 0;
        if (tied == m_DICFollowing || g_Game.IsServer())
            return;
        m_DICFollowing = tied;
        if (tied)
        {
            DIC_Follow();
            // The carrier may enter the network bubble later, or leave it and return.
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(DIC_Follow, 1000, true);
            return;
        }
        DIC_Unpair();
    }

    protected void DIC_Follow()
    {
        CarScript carrier = CarScript.Cast(g_Game.GetObjectByNetworkId(m_DICCarrierLow, m_DICCarrierHigh));
        if (carrier && carrier == m_DICPairWith && m_DICPair)
            return;
        DIC_EndPair();
        if (!carrier || carrier.IsPendingDeletion() || !dBodyIsSet(carrier) || !dBodyIsSet(this))
            return;
        m_DICPair = dBodyCollisionBlock(carrier, this);
        if (m_DICPair)
            m_DICPairWith = carrier;
    }

    protected void DIC_EndPair()
    {
        if (m_DICPair && m_DICPairWith && dBodyIsSet(m_DICPairWith) && dBodyIsSet(this))
            dBodyRemoveBlock(m_DICPairWith, m_DICPair);
        m_DICPair = null;
        m_DICPairWith = null;
    }

    protected void DIC_Unpair()
    {
        if (g_Game && g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY))
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).Remove(DIC_Follow);
        DIC_EndPair();
    }

    bool DIC_CarrierOf(CarScript machine)
    {
        return m_DICRestraint && m_DICRestraint.Holds(machine);
    }

    void DIC_Lose(CarScript machine)
    {
        if (m_DICRestraint)
            m_DICRestraint.Part(machine);
    }

    // Where the deck this machine stands on is, or null. A deck counts from its ramps on.
    CarScript DIC_FindDeck()
    {
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        g_Game.GetObjectsAtPosition3D(GetPosition(), 9, nearby, proxies);
        foreach (Object obj : nearby)
        {
            CarScript carrier = CarScript.Cast(obj);
            if (!carrier || carrier == this || carrier.IsPendingDeletion())
                continue;
            DIC_Deck deck = carrier.DIC_AsDeck();
            if (!deck)
                continue;
            if (deck.Over(carrier.WorldToModel(GetPosition())))
                return carrier;
        }
        return null;
    }

    // The carrier that has this machine tied down, or null.
    CarScript DIC_TiedTo()
    {
        if (!DIC_AsMachine())
            return null;
        if (m_DICCarrierLow != 0 || m_DICCarrierHigh != 0)
        {
            CarScript tied = CarScript.Cast(g_Game.GetObjectByNetworkId(m_DICCarrierLow, m_DICCarrierHigh));
            if (tied)
                return tied;
        }
        CarScript carrier = DIC_FindDeck();
        if (carrier && carrier.DIC_Carries(this))
            return carrier;
        return null;
    }

    // Help for the driver: what to do next to be tied down here, or "" off any deck.
    string DIC_ParkAdvice()
    {
        if (!DIC_AsMachine())
            return "";
        CarScript carrier = DIC_FindDeck();
        if (!carrier)
            return "";
        DIC_Stand stand = DIC_StandOn(carrier);
        array<ref DIC_Stand> held = new array<ref DIC_Stand>;
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        g_Game.GetObjectsAtPosition3D(carrier.GetPosition(), 14, nearby, proxies);
        foreach (Object obj : nearby)
        {
            CarScript other = CarScript.Cast(obj);
            if (!other || other == this || other == carrier || !other.DIC_AsMachine() || other.DIC_FindDeck() != carrier)
                continue;
            DIC_Stand beside = other.DIC_StandOn(carrier);
            held.Insert(beside);
        }
        string said = DIC_Plan.Refusal(carrier.DIC_AsDeck(), stand, held, 0, held.Count() == 0);
        if (said != "")
            return said;
        said = DIC_StowRefusal();
        if (said != "")
            return "Parked right. " + said;
        return "In position. Switch off, get out, look at the machine from either side and choose Secure.";
    }

    // Tied down means tied down, whatever the vehicle.
    override bool OnBeforeEngineStart()
    {
        if (!super.OnBeforeEngineStart())
            return false;
        return DIC_TiedTo() == null;
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(DIC_SecureAction);
        AddAction(DIC_ReleaseAction);
    }
}
