// A towed trailer for any mod: derive your script class from DIC_Trailer and state in config
//   DI_Coupler        what it couples to and where its eye is (docs/API.md)
//   DICore Deck       when it carries machines
//   HF_CargoBays      when it carries freight
//   DIC_Ramp          when it has a ramp to lower
//   DIC_Jack          the leg it stands on while no vehicle holds it
// Core does the rest: coupling, brakes, restraints, freight rules, the driver's view, saving.
class DIC_Trailer : CarScript
{
    static const string DIC_SCHEMA = "DICTrailer/1";

    override bool DIC_Pressed() { return m_DICHitched && DIC_TakesWeight(); }

    protected ref DI_HitchLink m_DICLink;
    protected ref DI_TowView m_DICView;
    protected bool m_DICHitched;
    protected bool m_DICSeated;
    protected bool m_DICBrake = true;
    protected float m_DICEye;
    protected bool m_DICRamp;
    protected int m_DICRampState = -1;
    protected float m_DICRampPhase = -1;
    protected float m_DICJackPhase = -1;
    protected int m_DICJackState = -1;
    protected int m_DICJackLayer;
    protected int m_DICRampLayer;
    protected int m_DICTowLow;
    protected int m_DICTowHigh;
    // The trailer's angles behind the towing vehicle, for its driver's view.
    protected float m_DICHead;
    protected float m_DICPitch;
    protected float m_DICRoll;
    protected float m_DICTold;
    // The first machine tied down here, and its place.
    protected int m_DICLoadLow;
    protected int m_DICLoadHigh;
    protected float m_DICLoadX;
    protected float m_DICLoadY;
    protected float m_DICLoadZ;
    protected float m_DICLoadYaw;
    protected float m_DICLoadPitch;
    protected float m_DICLoadRoll;
    // The saved towing vehicle, until it is found.
    protected string m_DICHitchId;
    protected int m_DICA;
    protected int m_DICB;
    protected int m_DICC;
    protected int m_DICD;
    protected int m_DICTries;
    protected float m_DICWait;
    protected bool m_DICWarned;
    protected bool m_DICTicking;

    void DIC_Trailer()
    {
        RegisterNetSyncVariableBool("m_DICHitched");
        RegisterNetSyncVariableBool("m_DICSeated");
        RegisterNetSyncVariableBool("m_DICBrake");
        RegisterNetSyncVariableBool("m_DICRamp");
        RegisterNetSyncVariableFloat("m_DICEye", 0, 3, 3);
        RegisterNetSyncVariableInt("m_DICTowLow");
        RegisterNetSyncVariableInt("m_DICTowHigh");
        RegisterNetSyncVariableFloat("m_DICHead", -180, 180, 2);
        RegisterNetSyncVariableFloat("m_DICPitch", -90, 90, 2);
        RegisterNetSyncVariableFloat("m_DICRoll", -90, 90, 2);
        RegisterNetSyncVariableInt("m_DICLoadLow");
        RegisterNetSyncVariableInt("m_DICLoadHigh");
        RegisterNetSyncVariableFloat("m_DICLoadX", -3, 3, 3);
        RegisterNetSyncVariableFloat("m_DICLoadY", 0, 4, 3);
        RegisterNetSyncVariableFloat("m_DICLoadZ", -12, 12, 3);
        RegisterNetSyncVariableFloat("m_DICLoadYaw", -180, 180, 2);
        RegisterNetSyncVariableFloat("m_DICLoadPitch", -90, 90, 2);
        RegisterNetSyncVariableFloat("m_DICLoadRoll", -90, 90, 2);
    }

    // ------------------------------------------------------------ a trailer, not a car
    override bool CrewCanGetThrough(int posIdx) { return false; }
    override bool OnBeforeEngineStart() { return false; }
    override bool IsVitalGlowPlug() { return false; }
    override bool IsVitalSparkPlug() { return false; }
    override bool IsVitalCarBattery() { return false; }
    override bool IsVitalTruckBattery() { return false; }
    override bool IsVitalRadiator() { return false; }
    override bool IsVitalEngineBelt() { return false; }

    override void EEInit()
    {
        super.EEInit();
        m_DICLink = new DI_HitchLink(this);
        if (!m_DICTicking)
        {
            g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(DIC_TowTick);
            m_DICTicking = true;
        }
    }

    // Complete with the parts its config names in dicParts[].
    override void OnDebugSpawn()
    {
        super.OnDebugSpawn();
        TStringArray parts = new TStringArray;
        ConfigGetTextArray("dicParts", parts);
        foreach (string part : parts)
            GetInventory().CreateInInventory(part);
    }

    override void EEDelete(EntityAI parent)
    {
        if (m_DICTicking && g_Game)
            g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(DIC_TowTick);
        m_DICTicking = false;
        if (m_DICView)
            m_DICView.Pair(null, vector.Zero, vector.Zero);
        if (m_DICLink)
            m_DICLink.Release();
        super.EEDelete(parent);
    }

    override void SetActions()
    {
        super.SetActions();
        AddAction(DIC_CoupleAction);
        AddAction(DIC_UncoupleAction);
        AddAction(DIC_BrakeOnAction);
        AddAction(DIC_BrakeOffAction);
        AddAction(DIC_RampDownAction);
        AddAction(DIC_RampUpAction);
    }

    bool DIC_IsHitched() { return m_DICHitched; }
    bool DIC_BrakeSet() { return m_DICBrake; }
    DI_HitchLink DIC_Link() { return m_DICLink; }

    CarScript DIC_TowedBy()
    {
        if (!m_DICLink)
            return null;
        return m_DICLink.Tractor();
    }

    protected bool DIC_Still()
    {
        return GetVelocity(this).Length() < 0.10;
    }

    // ------------------------------------------------------------ freight bays
    static bool DIC_IsBay(int slot)
    {
        string name = InventorySlots.GetSlotName(slot);
        return name.IndexOf("HF_Bay_") == 0;
    }

    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        if (DIC_IsBay(slotId) && (!DIC_Still() || IsRuined()))
            return false;
        return super.CanReceiveAttachment(attachment, slotId);
    }

    override bool CanReleaseAttachment(EntityAI attachment)
    {
        if (HF_LoadBase.Cast(attachment) && !DIC_Still())
            return false;
        return super.CanReleaseAttachment(attachment);
    }

    override bool CanDisplayAttachmentSlot(int slot_id)
    {
        return !DIC_IsBay(slot_id) && super.CanDisplayAttachmentSlot(slot_id);
    }

    // A stowed load is solid only as part of the trailer.
    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item, slot_name);
        if (HF_LoadBase.Cast(item))
            AddProxyPhysics(slot_name);
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item, slot_name);
        if (HF_LoadBase.Cast(item))
            RemoveProxyPhysics(slot_name);
    }

    // ------------------------------------------------------------ ramp
    // DIC_Ramp { source: its animation, 0 raised and 1 lowered, animPeriod 0.01; seconds: how long it takes; point: where a player reaches it;
    // shapes[]: a memory point just above the centre of each leaf's lowered Geometry box }
    string DIC_RampEntry(string key)
    {
        return "CfgVehicles " + GetType() + " DIC_Ramp " + key;
    }

    bool DIC_HasRamp() { return g_Game.ConfigIsExisting(DIC_RampEntry("source")); }
    bool DIC_RampLowered() { return m_DICRamp; }

    vector DIC_RampAt()
    {
        string point;
        g_Game.ConfigGetText(DIC_RampEntry("point"), point);
        return GetMemoryPointPos(point);
    }

    string DIC_SetRamp(bool down)
    {
        if (!DIC_Still())
            return "Stop the trailer first.";
        if (!down)
        {
            array<Object> nearby = new array<Object>;
            array<CargoBase> proxies = new array<CargoBase>;
            vector hinge = DIC_RampAt();
            g_Game.GetObjectsAtPosition3D(ModelToWorld(hinge), 6, nearby, proxies);
            foreach (Object thing : nearby)
            {
                CarScript car = CarScript.Cast(thing);
                if (!car || car == this || DIC_Carries(car))
                    continue;
                vector at = WorldToModel(car.GetPosition());
                if (Math.AbsFloat(at[0]) < 2 && at[1] > -1 && at[1] < 3 && at[2] > hinge[2] - 5 && at[2] < hinge[2] + 0.5)
                    return "Clear the ramp first.";
            }
        }
        m_DICRamp = down;
        SetSynchDirty();
        if (down)
            return "Ramp lowered.";
        return "Ramp raised.";
    }

    // Both sides: the leaf moves by its own animation, its shape is solid only while it is down.
    protected void DIC_MoveRamp(float dt)
    {
        int want = 0;
        if (m_DICRamp)
            want = 1;
        if (m_DICRampState == want || !dBodyIsSet(this) || !DIC_HasRamp())
            return;
        string source;
        g_Game.ConfigGetText(DIC_RampEntry("source"), source);
        // Stepped here: a slow animation of its own does not run on a server. As found at the start.
        if (m_DICRampPhase < 0)
            m_DICRampPhase = want;
        float step = Math.Min(dt, 0.1) / Math.Max(0.5, DI_Hitch.Number(DIC_RampEntry("seconds"), 3));
        if (want == 1)
            m_DICRampPhase = Math.Min(1, m_DICRampPhase + step);
        else
            m_DICRampPhase = Math.Max(0, m_DICRampPhase - step);
        SetAnimationPhase(source, m_DICRampPhase);
        dBodyActive(this, ActiveState.ACTIVE);
        if (want == 1 && m_DICRampPhase < 1)
            return;
        TStringArray shapes = new TStringArray;
        g_Game.ConfigGetTextArray(DIC_RampEntry("shapes"), shapes);
        foreach (string name : shapes)
            DI_Hitch.Shape(this, GetMemoryPointPos(name), m_DICRamp, m_DICRampLayer);
        if (m_DICRampPhase != want)
            return;
        m_DICRampState = want;
        dBodyActive(this, ActiveState.ACTIVE);
    }

    // DIC_Jack { source: its animation, 0 down and 1 raised; shape: a memory point just above the centre of
    // its Geometry box }. Up once the coupler is seated, down as soon as it is free.
    protected void DIC_MoveJack(float dt)
    {
        int want = 0;
        if (m_DICSeated)
            want = 1;
        if (m_DICJackState == want || !dBodyIsSet(this))
            return;
        string path = "CfgVehicles " + GetType() + " DIC_Jack ";
        if (!g_Game.ConfigIsExisting(path + "shape"))
        {
            m_DICJackState = want;
            return;
        }
        string source;
        string shape;
        g_Game.ConfigGetText(path + "source", source);
        g_Game.ConfigGetText(path + "shape", shape);
        if (m_DICJackPhase < 0)
            m_DICJackPhase = want;
        float step = Math.Min(dt, 0.1);
        if (want == 1)
            m_DICJackPhase = Math.Min(1, m_DICJackPhase + step);
        else
            m_DICJackPhase = 0;
        SetAnimationPhase(source, m_DICJackPhase);
        DI_Hitch.Shape(this, GetMemoryPointPos(shape), want == 0, m_DICJackLayer);
        dBodyActive(this, ActiveState.ACTIVE);
        if (m_DICJackPhase == want)
            m_DICJackState = want;
    }

    // ------------------------------------------------------------ weights
    // Everything the hitch pulls, and the share resting on it.
    float DIC_Gross(out float nose)
    {
        nose = 0;
        if (!dBodyIsSet(this))
            return 0;
        string path = "CfgVehicles " + GetType() + " DI_Coupler";
        float axle = DI_Hitch.Number(path + " axle", 0);
        vector com = dBodyGetCenterOfMass(this);
        float kg = dBodyGetMass(this);
        float moment = kg * (com[2] - axle);
        array<CarScript> tied = new array<CarScript>;
        DIC_Tied(tied);
        foreach (CarScript machine : tied)
        {
            vector centre = machine.ModelToWorld(dBodyGetCenterOfMass(machine));
            vector at = WorldToModel(centre);
            float mass = dBodyGetMass(machine);
            kg += mass;
            moment += mass * (at[2] - axle);
        }
        for (int i = 0; i < HF_Freight.BayCount(this); i++)
        {
            HF_LoadBase load = HF_LoadBase.Cast(FindAttachmentBySlotName(HF_Freight.BaySlot(this, i)));
            if (!load)
                continue;
            vector origin;
            vector side;
            vector up;
            vector forward;
            HF_Freight.BayPose(this, i, origin, side, up, forward);
            vector bay = WorldToModel(origin);
            float freight = HF_Freight.Mass(load);
            kg += freight;
            moment += freight * (bay[2] - axle);
        }
        vector eye = m_DICLink.Eye();
        if (Math.AbsFloat(eye[2] - axle) > 0.5)
            nose = moment / (eye[2] - axle);
        return kg;
    }

    // ------------------------------------------------------------ coupling
    // Why this trailer must not be moved now, or "". The towing vehicle does not start meanwhile.
    override string DI_TowRefusal()
    {
        if (IsRuined())
            return "The trailer is wrecked.";
        if (m_DICRamp)
            return "Raise the trailer's ramp first.";
        if (m_DICLink && m_DICLink.Drawing())
            return "The coupler is still seating.";
        return "";
    }

    override string DI_TowWarning()
    {
        if (!DIC_UsesCore())
            return "";
        array<CarScript> aboard = new array<CarScript>;
        DIC_Aboard(aboard);
        foreach (CarScript each : aboard)
        {
            if (!DIC_Carries(each))
                return each.DIC_Name() + " is NOT secured on the trailer and can slide off. Stop and secure it before driving on.";
        }
        return "";
    }

    string DIC_Couple()
    {
        if (!g_Game.IsServer() || m_DICHitched || !m_DICLink || !m_DICLink.Coupler())
            return "The trailer cannot be coupled.";
        string reason = DI_TowRefusal();
        if (reason != "")
            return reason;
        if (!DIC_Still())
            return "Wait until the trailer stands still.";
        DI_HitchPoint hitch;
        vector error;
        CarScript tractor = m_DICLink.Search(hitch, error);
        float nose;
        float gross = DIC_Gross(nose);
        reason = m_DICLink.Refusal(tractor, hitch, error, gross, nose);
        if (reason != "")
            return reason;
        if (!DIC_Join(tractor, hitch))
            return "No physics connection. Keep both vehicles parked and try again.";
        string said = "Coupled to " + tractor.DIC_Name() + ".";
        if (m_DICBrake)
            said = said + " Release the trailer's parking brake before towing.";
        return said;
    }

    protected bool DIC_Join(CarScript tractor, DI_HitchPoint hitch)
    {
        if (!m_DICLink.Connect(tractor, hitch))
            return false;
        vector eye = m_DICLink.Eye();
        m_DICEye = eye[1];
        m_DICHitchId = hitch.m_Id;
        m_DICTries = 0;
        m_DICWarned = false;
        m_DICHitched = true;
        tractor.GetNetworkID(m_DICTowLow, m_DICTowHigh);
        DIC_Coupled(true);
        SetSynchDirty();
        return true;
    }

    string DIC_Uncouple()
    {
        if (!g_Game.IsServer() || !m_DICHitched)
            return "The trailer is not coupled.";
        CarScript tractor = DIC_TowedBy();
        if (!DIC_Still() || (tractor && GetVelocity(tractor).Length() > 0.10))
            return "Stop both vehicles first.";
        if (m_DICLink.Drawing())
            return "The coupler is still seating.";
        DIC_Part();
        return "Uncoupled. Parking brake set.";
    }

    protected void DIC_Part()
    {
        m_DICLink.Release();
        m_DICHitched = false;
        m_DICSeated = false;
        m_DICBrake = true;
        m_DICTowLow = 0;
        m_DICTowHigh = 0;
        DIC_Coupled(false);
        SetSynchDirty();
    }

    // For your own jack, chains or sounds. Server.
    protected void DIC_Coupled(bool on) {}

    string DIC_SetBrake(bool on)
    {
        if (!on && !m_DICHitched)
            return "Couple a towing vehicle first.";
        m_DICBrake = on;
        SetSynchDirty();
        if (on)
            return "Trailer parking brake set.";
        return "Trailer parking brake released.";
    }

    // ------------------------------------------------------------ every frame
    protected void DIC_TowTick(float dt)
    {
        if (IsPendingDeletion() || !m_DICLink)
            return;
        DIC_MoveRamp(dt);
        DIC_MoveJack(dt);
        if (!g_Game.IsServer())
        {
            DIC_Show(dt);
            return;
        }
        if (m_DICHitched && !m_DICLink.Tick(dt))
            DIC_Part();
        bool seated = m_DICHitched && !m_DICLink.Drawing();
        if (seated != m_DICSeated)
        {
            m_DICSeated = seated;
            SetSynchDirty();
        }
        if (m_DICTries > 0)
        {
            m_DICWait -= dt;
            if (m_DICWait <= 0)
            {
                m_DICWait = 1;
                DIC_FindTractor();
            }
        }
        DIC_Brakes();
        DIC_Report(dt);
    }

    protected void DIC_Brakes()
    {
        CarScript tractor = DIC_TowedBy();
        float service = 0;
        if (tractor && m_DICLink.Hitch().m_Brake)
            service = tractor.GetBrake();
        float hold = 0;
        if (m_DICBrake)
            hold = 1;
        // Free rolling only for the two seconds in which the coupler seats.
        if (m_DICLink.Drawing())
            hold = 0;
        SetBrakesActivateWithoutDriver(!m_DICHitched);
        SetBrake(Math.Max(service, hold));
        SetHandbrake(hold);
        if (!tractor || !tractor.EngineIsOn())
        {
            m_DICWarned = false;
            return;
        }
        PlayerBase driver = PlayerBase.Cast(tractor.CrewDriver());
        if (m_DICBrake && driver && !m_DICWarned)
        {
            m_DICWarned = true;
            NotificationSystem.SendNotificationToPlayerExtended(driver, 6, DIC_Name(), "The trailer parking brake is still set.");
        }
    }

    // Server: what the driver's view needs, ten times a second while it changes.
    protected void DIC_Report(float dt)
    {
        m_DICTold += dt;
        CarScript tractor = DIC_TowedBy();
        if (!tractor || m_DICTold < 0.1)
            return;
        m_DICTold = 0;
        int low = 0;
        int high = 0;
        array<CarScript> tied = new array<CarScript>;
        DIC_Tied(tied);
        if (tied.Count() > 0)
            tied[0].GetNetworkID(low, high);
        bool changed = false;
        if (low != m_DICLoadLow || high != m_DICLoadHigh)
        {
            m_DICLoadLow = low;
            m_DICLoadHigh = high;
            changed = true;
            if (tied.Count() > 0)
            {
                vector at;
                vector turn;
                DI_TowView.Place(this, tied[0], at, turn);
                m_DICLoadX = at[0];
                m_DICLoadY = at[1];
                m_DICLoadZ = at[2];
                m_DICLoadYaw = turn[0];
                m_DICLoadPitch = turn[1];
                m_DICLoadRoll = turn[2];
            }
        }
        float head;
        float pitch;
        float roll;
        DI_TowView.Report(this, tractor, head, pitch, roll);
        if (Math.AbsFloat(head - m_DICHead) >= 0.03 || Math.AbsFloat(pitch - m_DICPitch) >= 0.03 || Math.AbsFloat(roll - m_DICRoll) >= 0.03)
        {
            m_DICHead = head;
            m_DICPitch = pitch;
            m_DICRoll = roll;
            changed = true;
        }
        if (!changed)
            return;
        SetSynchDirty();
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
    }

    // Client: no contacts between the pair, and one hierarchy for the towing driver.
    protected void DIC_Show(float dt)
    {
        CarScript found;
        if (m_DICHitched && (m_DICTowLow != 0 || m_DICTowHigh != 0))
            found = CarScript.Cast(g_Game.GetObjectByNetworkId(m_DICTowLow, m_DICTowHigh));
        m_DICLink.Observe(found);
        if (!m_DICLink.Coupler())
            return;
        CarScript tractor = m_DICLink.Tractor();
        vector point = m_DICLink.ShownHitch();
        if (!m_DICSeated || point == vector.Zero || IsOwner())
            tractor = null;
        if (!m_DICView)
            m_DICView = new DI_TowView(this);
        vector eye = m_DICLink.Coupler().m_At;
        eye[1] = m_DICEye;
        m_DICView.Pair(tractor, eye, point);
        if (!tractor)
            return;
        // No driver of its own: left alone, a client brakes the shown trailer.
        SetBrakesActivateWithoutDriver(false);
        SetBrake(0);
        SetHandbrake(0);
        CarScript load;
        if (m_DICLoadLow != 0 || m_DICLoadHigh != 0)
            load = CarScript.Cast(g_Game.GetObjectByNetworkId(m_DICLoadLow, m_DICLoadHigh));
        vector at = Vector(m_DICLoadX, m_DICLoadY, m_DICLoadZ);
        vector turn = Vector(m_DICLoadYaw, m_DICLoadPitch, m_DICLoadRoll);
        m_DICView.Carry(load, at, turn);
        m_DICView.Aim(m_DICHead, m_DICPitch, m_DICRoll);
        m_DICView.Frame(dt);
    }

    // ------------------------------------------------------------ storage
    override void OnStoreSave(ParamsWriteContext ctx)
    {
        super.OnStoreSave(ctx);
        int a = 0;
        int b = 0;
        int c = 0;
        int d = 0;
        CarScript tractor = DIC_TowedBy();
        if (m_DICHitched && tractor)
            DI_Hitch.Identity(tractor, a, b, c, d);
        else if (m_DICTries > 0)
        {
            a = m_DICA;
            b = m_DICB;
            c = m_DICC;
            d = m_DICD;
        }
        ctx.Write(DIC_SCHEMA);
        ctx.Write(m_DICBrake);
        ctx.Write(m_DICRamp);
        ctx.Write(m_DICHitchId);
        ctx.Write(a);
        ctx.Write(b);
        ctx.Write(c);
        ctx.Write(d);
    }

    override bool OnStoreLoad(ParamsReadContext ctx, int version)
    {
        if (!super.OnStoreLoad(ctx, version))
            return false;
        string schema;
        if (!ctx.Read(schema) || schema != DIC_SCHEMA)
            return false;
        if (!ctx.Read(m_DICBrake) || !ctx.Read(m_DICRamp) || !ctx.Read(m_DICHitchId))
            return false;
        if (!ctx.Read(m_DICA) || !ctx.Read(m_DICB) || !ctx.Read(m_DICC) || !ctx.Read(m_DICD))
            return false;
        if (m_DICA || m_DICB || m_DICC || m_DICD)
            m_DICTries = 120;
        return true;
    }

    // Once a second after loading: the exact saved vehicle, still standing at the coupler.
    protected void DIC_FindTractor()
    {
        m_DICTries--;
        if (m_DICTries == 0)
        {
            Print("[DICore] " + GetType() + ": the saved towing vehicle is not at the coupler. The trailer stays parked.");
            m_DICBrake = true;
            SetSynchDirty();
            return;
        }
        if (!DIC_Still() || !dBodyIsSet(this))
            return;
        if (DI_TowRefusal() != "")
            return;
        // Machines first: the joints of the deck are made while the pair stands free.
        if (DIC_UsesCore() && DIC_Restraints().Waiting())
            return;
        DI_HitchPoint hitch;
        vector error;
        CarScript tractor = m_DICLink.Search(hitch, error);
        if (!tractor || tractor.CrewDriver() || hitch.m_Id != m_DICHitchId)
            return;
        int a;
        int b;
        int c;
        int d;
        DI_Hitch.Identity(tractor, a, b, c, d);
        if (a != m_DICA || b != m_DICB || c != m_DICC || d != m_DICD)
            return;
        if (m_DICLink.Refusal(tractor, hitch, error, 0, 0) != "")
            return;
        DIC_Join(tractor, hitch);
    }
}

// ------------------------------------------------------------ prompts at the coupler
class DIC_CouplerAction : ActionInteractBase
{
    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINone();
        m_ConditionTarget = new CCTCursor(3.0);
    }

    protected bool Offers(DIC_Trailer trailer) { return false; }
    protected string Do(DIC_Trailer trailer) { return ""; }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!player || !target || player.GetCommand_Vehicle())
            return false;
        DIC_Trailer trailer = DIC_Trailer.Cast(target.GetObject());
        if (!trailer || trailer.IsRuined() || !trailer.DIC_Link() || !trailer.DIC_Link().Coupler())
            return false;
        vector reach = trailer.WorldToModel(player.GetPosition()) - trailer.DIC_Link().Coupler().m_At;
        reach[1] = 0;
        return reach.Length() < 2.6 && Offers(trailer);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        DIC_Trailer trailer = DIC_Trailer.Cast(action_data.m_Target.GetObject());
        if (trailer)
            NotificationSystem.SendNotificationToPlayerExtended(action_data.m_Player, 5, trailer.DIC_Name(), Do(trailer));
    }
}

class DIC_CoupleAction : DIC_CouplerAction
{
    void DIC_CoupleAction() { m_Text = "Couple trailer"; }
    override protected bool Offers(DIC_Trailer trailer) { return !trailer.DIC_IsHitched(); }
    override protected string Do(DIC_Trailer trailer) { return trailer.DIC_Couple(); }
}

class DIC_UncoupleAction : DIC_CouplerAction
{
    void DIC_UncoupleAction() { m_Text = "Uncouple trailer"; }
    override protected bool Offers(DIC_Trailer trailer) { return trailer.DIC_IsHitched(); }
    override protected string Do(DIC_Trailer trailer) { return trailer.DIC_Uncouple(); }
}

class DIC_BrakeOnAction : DIC_CouplerAction
{
    void DIC_BrakeOnAction() { m_Text = "Set trailer parking brake"; }
    override protected bool Offers(DIC_Trailer trailer) { return !trailer.DIC_BrakeSet(); }
    override protected string Do(DIC_Trailer trailer) { return trailer.DIC_SetBrake(true); }
}

class DIC_BrakeOffAction : DIC_CouplerAction
{
    void DIC_BrakeOffAction() { m_Text = "Release trailer parking brake"; }
    override protected bool Offers(DIC_Trailer trailer) { return trailer.DIC_BrakeSet() && trailer.DIC_IsHitched(); }
    override protected string Do(DIC_Trailer trailer) { return trailer.DIC_SetBrake(false); }
}

class DIC_RampAction : DIC_CouplerAction
{
    protected bool Down() { return false; }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!player || !target || player.GetCommand_Vehicle())
            return false;
        DIC_Trailer trailer = DIC_Trailer.Cast(target.GetObject());
        if (!trailer || trailer.IsRuined() || !trailer.DIC_HasRamp() || trailer.DIC_RampLowered() == Down())
            return false;
        vector reach = trailer.WorldToModel(player.GetPosition()) - trailer.DIC_RampAt();
        reach[1] = 0;
        return reach.Length() < 3.2;
    }

    override protected string Do(DIC_Trailer trailer) { return trailer.DIC_SetRamp(Down()); }
}

class DIC_RampDownAction : DIC_RampAction
{
    void DIC_RampDownAction() { m_Text = "Lower ramp"; }
    override protected bool Down() { return true; }
}

class DIC_RampUpAction : DIC_RampAction
{
    void DIC_RampUpAction() { m_Text = "Raise ramp"; }
}

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(DIC_CoupleAction);
        actions.Insert(DIC_UncoupleAction);
        actions.Insert(DIC_BrakeOnAction);
        actions.Insert(DIC_BrakeOffAction);
        actions.Insert(DIC_RampDownAction);
        actions.Insert(DIC_RampUpAction);
    }
}
