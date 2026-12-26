class HH_Front : CarWheel {}
class HH_Dual : CarWheel {}
class HH_Front_Ruined : CarWheel_Ruined
{
    override void PlayWheelExlosionSound()
    {
        if (g_Game.IsServer() || !g_Game.IsMultiplayer())
            StartItemSoundServer(SoundConstants.ITEM_CARWHEEL_EXPLOSION_SMALL);
    }
}
class HH_Dual_Ruined : HH_Front_Ruined {}

// One local visual hierarchy for the driver. No writes to either vehicle's
// transform, network attachment, joint, simulation or collision settings.
class HH_DeckDisplay
{
    protected ref array<EntityAI> m_Originals = new array<EntityAI>;
    protected ref array<EntityAI> m_Models = new array<EntityAI>;
    // Batteries, radiators and the like: no copy, out of sight as long as the machine is.
    protected ref array<EntityAI> m_Small = new array<EntityAI>;
    protected bool m_Shown;
    protected vector m_Local[4];
    protected ref array<vector> m_PartPosition = new array<vector>;
    protected string m_Kind;
    protected ref TStringArray m_Keys;
    protected float m_Refresh;
    protected int m_Part;
    protected string m_Paint;
    protected vector m_Parked;
    protected vector m_Path[4];
    protected float m_Age[4];
    protected int m_Points;
    protected float m_Speed;
    protected float m_Residual;
    protected float m_Deg;
    protected bool Part(CarScript truck, EntityAI source, string kind)
    {
        if (!source)
            return false;
        if (source.IsPendingDeletion())
            return false;
        if (!source.IsFlagSet(EntityFlags.VISIBLE))
            return false;
        int flags = ECE_LOCAL | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD;
        Object spawned = g_Game.CreateObjectEx(kind, truck.GetPosition(), flags);
        if (!spawned)
            return false;
        EntityAI model = EntityAI.Cast(spawned);
        if (!model)
        {
            g_Game.ObjectDelete(spawned);
            return false;
        }
        m_Models.Insert(model);
        m_Originals.Insert(source);
        model.ClearFlags(EntityFlags.SOLID, false);
        if (dBodyIsSet(model))
            dBodyDestroy(model);
        if (dBodyIsSet(model) || model.IsFlagSet(EntityFlags.SOLID))
            return false;
        vector carrier[4];
        vector partPose[4];
        vector relative[4];
        truck.GetRenderTransform(carrier);
        source.GetRenderTransform(partPose);
        Math3D.MatrixInvMultiply4(carrier, partPose, relative);
        Math3D.MatrixOrthogonalize4(relative);
        vector origin = relative[3];
        m_PartPosition.Insert(origin);
        // The HF25 is 5 m of deck at most; a boom reaches further.
        bool small = m_Kind == "HF_DeckView";
        if (origin.Length() > 9)
            return false;
        if (m_Part > 0)
        {
            vector separation = origin - m_Local[3];
            if (small && (separation.Length() < 0.25 || separation.Length() > 2.5))
                return false;
        }
        else
        {
            vector error = origin - m_Parked;
            if (error.Length() > 0.03)
                return false;
            // Only the vehicle shell crosses from CarScript to a static display.
            // Local half turn about its own up axis. Keep the captured origin
            // and the five separately captured attachment frames untouched.
            relative[0] = relative[0] * -1.0;
            relative[2] = relative[2] * -1.0;
            for (int k = 0; k < 4; k++)
                m_Local[k] = relative[k];
            if (small)
            {
            int paintIndex = 9;
            m_Paint = source.GetObjectTexture(paintIndex);
            if (m_Paint == "" && source.GetType() != "HF_Forklift")
            {
                TStringArray paints = new TStringArray;
                source.ConfigGetTextArray("hiddenSelectionsTextures", paints);
                if (paints.Count() > paintIndex)
                    m_Paint = paints[paintIndex];
                if (m_Paint == "")
                    return false;
            }
            if (m_Paint != "")
            {
                model.SetObjectTexture(paintIndex, m_Paint);
                if (model.GetObjectTexture(paintIndex) != m_Paint)
                    return false;
            }
            string phases[6] = {"hf_lift","hf_chain","hf_tilt","hf_ram","hf_pitch","hf_pump"};
            for (int j = 0; j < 6; j++)
                model.SetAnimationPhase(phases[j], source.GetAnimationPhase(phases[j]));
            }
            else
            {
                m_Keys = HH_View.Keys(kind);
                HH_View.Pose(source, model, m_Keys);
            }
        }
        if (!small)
        {
            HH_View.Paint(source, model);
            if (m_Part > 0)
            {
                // Tools and doors look the other way as static models, like the shell.
                relative[0] = relative[0] * -1.0;
                relative[2] = relative[2] * -1.0;
            }
        }
        // Local matrix before AddChild, as in Object's arrow attachment.
        model.SetTransform(relative);
        if (!truck.AddChild(model, -1))
            return false;
        model.Update();
        if (model.GetParent() != truck)
            return false;
        if (dBodyIsSet(model) || model.IsFlagSet(EntityFlags.SOLID))
            return false;
        if (!model.IsFlagSet(EntityFlags.VISIBLE))
            return false;
        return true;
    }

    bool Begin(CarScript truck, CarScript machine)
    {
        m_Parked = truck.WorldToModel(machine.GetPosition());
        m_Path[0] = truck.ModelToWorld(m_Parked);
        m_Points = 1;
        m_Speed = GetVelocity(truck).Length();
        m_Kind = HH_View.Kind(machine);
        if (m_Kind == "" || !Part(truck, machine, m_Kind))
            return false;
        if (m_Kind != "HF_DeckView")
        {
            // Whatever shows on this machine: wheels, doors, tools.
            for (int n = 0; n < machine.GetInventory().AttachmentCount(); n++)
            {
                EntityAI fitted = machine.GetInventory().GetAttachmentFromIndex(n);
                string look = HH_View.Kind(fitted);
                if (look == "")
                {
                    if (fitted && fitted.IsFlagSet(EntityFlags.VISIBLE))
                        m_Small.Insert(fitted);
                    continue;
                }
                m_Part++;
                if (!Part(truck, fitted, look))
                    return false;
            }
            m_Shown = true;
            foreach (EntityAI real : m_Originals)
                real.SetInvisible(true);
            foreach (EntityAI small : m_Small)
                small.SetInvisible(true);
            return CheckParts(truck, machine, false);
        }
        string slots[5] = {"HF_Wheel_1_1","HF_Wheel_2_1","HF_Wheel_1_2","HF_Wheel_2_2","HF_Propane"};
        for (int i = 0; i < 5; i++)
        {
            m_Part = i + 1;
            EntityAI item = machine.FindAttachmentBySlotName(slots[i]);
            if (!item)
                return false;
            if (item.GetHierarchyParent() != machine)
                return false;
            string kind = "HF_DeckTyre";
            if (i == 4)
                kind = "HF_DeckTank";
            else if (item.IsKindOf("HF_Wheel_Ruined"))
                kind = "HF_DeckFlat";
            if (!Part(truck, item, kind))
                return false;
        }
        // Commit visibility only after all six child additions succeeded.
        m_Shown = true;
        foreach (EntityAI original : m_Originals)
            original.SetInvisible(true);
        return CheckParts(truck, machine, false);
    }

    protected bool CheckParts(CarScript truck, CarScript machine, bool measure)
    {
        if (!m_Shown || m_Models.Count() != m_Part + 1 || m_Originals[0] != machine)
            return false;
        vector deck[4];
        vector shown[4];
        vector pose[4];
        if (measure)
            truck.GetRenderTransform(deck);
        for (int i = 0; i < m_Models.Count(); i++)
        {
            EntityAI model = m_Models[i];
            EntityAI original = m_Originals[i];
            if (!model || model.IsPendingDeletion())
                return false;
            if (!original || original.IsPendingDeletion())
                return false;
            if (model.GetParent() != truck)
                return false;
            if (dBodyIsSet(model) || model.IsFlagSet(EntityFlags.SOLID))
                return false;
            if (!model.IsFlagSet(EntityFlags.VISIBLE))
                return false;
            if (original.IsFlagSet(EntityFlags.VISIBLE))
                return false;
            if (i > 0 && original.GetHierarchyParent() != machine)
                return false;
            if (measure)
            {
                model.GetRenderTransform(shown);
                Math3D.MatrixInvMultiply4(deck, shown, pose);
                vector error = pose[3] - m_PartPosition[i];
                if (error.Length() > 0.10)
                    return false;
            }
        }
        return true;
    }

    void Frame(CarScript truck)
    {
        EntityAI model = m_Models[0];
        if (!model || model.IsPendingDeletion())
            return;
        vector deck[4];
        vector shown[4];
        vector pose[4];
        truck.GetRenderTransform(deck);
        model.GetRenderTransform(shown);
        Math3D.MatrixInvMultiply4(deck, shown, pose);
        float traceSum = vector.Dot(pose[0], m_Local[0]) + vector.Dot(pose[1], m_Local[1]) + vector.Dot(pose[2], m_Local[2]);
        m_Deg = Math.Acos(Math.Clamp((traceSum - 1) * 0.5, -1, 1)) * 57.29578;
    }

    // The filtered remote car may occupy a past point on the path of its
    // parked origin. Compare against actual recent travel, never speed * a
    // larger fixed tolerance. No extrapolation, including while reversing.
    protected bool Motion(CarScript truck, CarScript machine, float dt)
    {
        vector current = truck.ModelToWorld(m_Parked);
        vector actual = machine.GetPosition();
        vector best = actual - current;
        m_Residual = best.Length();
        vector up = truck.GetDirectionUp();
        if (vector.Dot(truck.GetDirection(), machine.GetDirection()) < 0.96 || vector.Dot(up, machine.GetDirectionUp()) < 0.96)
            return false;
        float speed = GetVelocity(truck).Length();
        vector travel = current - m_Path[0];
        if (dt <= 0 || dt > 0.25)
            m_Points = 0;
        else if (travel.Length() > Math.Max(speed, m_Speed) * dt + 1.0)
            return false;
        m_Speed = speed;
        if (m_Points < 4)
            m_Points++;
        for (int h = m_Points - 1; h > 0; h--)
        {
            // DayZ 1.30 rejected inline subtraction in these fixed array reads.
            int copyFrom = h - 1;
            m_Path[h] = m_Path[copyFrom];
            m_Age[h] = m_Age[copyFrom] + dt;
        }
        m_Path[0] = current;
        m_Age[0] = 0;
        for (int j = 1; j < m_Points; j++)
        {
            int segmentStart = j - 1;
            float fromAge = m_Age[segmentStart];
            if (fromAge >= 0.30)
                break;
            vector edge = m_Path[j] - m_Path[segmentStart];
            vector offset = actual - m_Path[segmentStart];
            float square = vector.Dot(edge, edge);
            float span = m_Age[j] - fromAge;
            if (square <= 0.000001 || span <= 0)
                continue;
            float fraction = Math.Clamp(vector.Dot(offset, edge) / square, 0, Math.Min(1.0, (0.30 - fromAge) / span));
            vector residual = offset - edge * fraction;
            if (residual.Length() < m_Residual)
            {
                best = residual;
                m_Residual = best.Length();
            }
        }
        if (Math.AbsFloat(vector.Dot(best, up)) > 0.25)
            return false;
        if (m_Residual > 0.50)
            return false;
        return true;
    }

    bool Check(CarScript truck, CarScript machine, float dt)
    {
        if (!Motion(truck, machine, dt))
            return false;
        if (m_Deg > 5.0)
            return false;
        m_Refresh += dt;
        if (m_Keys && m_Refresh > 0.25)
        {
            m_Refresh = 0;
            HH_View.Pose(m_Originals[0], m_Models[0], m_Keys);
            HH_View.Paint(m_Originals[0], m_Models[0]);
        }
        return CheckParts(truck, machine, true);
    }

    void End(CarScript truck)
    {
        if (m_Shown)
        {
            foreach (EntityAI original : m_Originals)
            {
                if (original && !original.IsPendingDeletion())
                {
                    original.SetInvisible(false);
                }
            }
            foreach (EntityAI small : m_Small)
            {
                if (small && !small.IsPendingDeletion())
                    small.SetInvisible(false);
            }
        }
        m_Small.Clear();
        m_Shown = false;
        foreach (EntityAI model : m_Models)
        {
            if (model && !model.IsPendingDeletion())
            {
                model.SetInvisible(true);
                if (model.GetParent() == truck)
                    truck.RemoveChild(model, true);
                g_Game.ObjectDelete(model);
            }
        }
        m_Originals.Clear();
        m_Models.Clear();
    }
}

enum HH_Command
{
    LOWER,
    RAISE,
    SECURE,
    RELEASE
}

// A machine secured beside the first one, on a deck long enough for several.
class HH_Held
{
    CarScript machine;
    PhysicsFixedJoint joint;
    dBlock pair;
    int id1;
    int id2;
    int id3;
    int id4;
    bool posed;
    vector offset;
    vector turn;

    bool Joined()
    {
        if (joint && machine)
            return true;
        return false;
    }
}

// Core's carrier with folding ramps, chain restraints for several machines and freight bays: the base of the
// H800, HD24 and SD48. Its model names (hh_ramp, hh_pivot, hh_lock ...) are those of the H800.
class DIC_Carrier : CarScript
{
    override bool DIC_GuardsExit() { return true; }

    // DayZ measures from the feet to the cap, and the caps of trucks and machines sit high.
    override float GetActionDistanceFuel()
    {
        return 2.0;
    }

    // Most machines one deck secures.
    static const int HH_MOST = 3;
    // The others beside m_HHMachine. Empty with one machine aboard.
    protected ref array<ref HH_Held> m_HHMore = new array<ref HH_Held>;
    protected int m_HHLow2;
    protected int m_HHHigh2;
    protected int m_HHLow3;
    protected int m_HHHigh3;
    protected bool m_HHDown;
    protected bool m_HHLocked;
    protected bool m_HHBound;
    protected bool m_HHBusy;
    protected bool m_HHHold;
    protected float m_HHPhase;
    protected float m_HHSync;
    protected float m_HHGrade;
    protected int m_HHLow;
    protected int m_HHHigh;
    protected int m_HHId1;
    protected int m_HHId2;
    protected int m_HHId3;
    protected int m_HHId4;
    protected CarScript m_HHMachine;
    // Only the server creates a joint between independently networked vehicles.
    protected PhysicsFixedJoint m_HHJoint;
    protected dBlock m_HHPair;
    protected dBlock m_HHTrackBlock;
    protected bool m_HHTransportReady;
    protected bool m_HHWarned;
    protected Object m_HHTracks;
    protected float m_HHTimer;
    protected bool m_HHTicking;
    protected bool m_HHRestoring;
    protected bool m_HHSettling;
    protected bool m_HHSimulated;

    override void EOnPostSimulate(IEntity other, float timeSlice)
    {
        super.EOnPostSimulate(other, timeSlice);
        if (m_HHSettling)
            m_HHSimulated = true;
        if (!g_Game.IsServer() || !DIC_Pressed())
            return;
        if (m_HHJoint)
            DIC_Bond.Press(this, m_HHMachine, timeSlice);
        foreach (HH_Held held : m_HHMore)
        {
            if (held.Joined())
                DIC_Bond.Press(this, held.machine, timeSlice);
        }
    }
    protected bool m_HHHasPose;
    protected vector m_HHOffset;
    protected vector m_HHTurn;

    // CE may restore a motionless vehicle above its supports. Zero velocity
    // alone is not evidence of suspension contact.
    static bool HH_Supported(CarScript car, float speedLimit = 0.06, float spinLimit = 0.05)
    {
        if (!dBodyIsSet(car) || GetVelocity(car).Length() > speedLimit || dBodyGetAngularVelocity(car).Length() > spinLimit)
            return false;
        int contacts;
        for (int i = 0; i < car.WheelCount(); i++)
        {
            if (!car.WheelHasContact(i))
                continue;
            // At CE insertion contacts can already be marked valid while
            // the transform still describes the body's centre of mass.
            vector contactLS = car.WorldToModel(car.WheelGetContactPosition(i));
            if (Math.AbsFloat(contactLS[1]) < 0.30)
                contacts++;
        }
        return contacts >= 2;
    }
    protected bool m_HHSurfaceFault;
    protected bool m_HHAnchored;
    protected float m_HHCabGrace;
    protected float m_HHSurfaceRetry;
    protected bool m_HHPendingSync;
    protected ref HH_DeckDisplay m_HHDisplay;
    protected int m_HHViewAttempts;
    protected float m_HHViewRetry;

    void DIC_Carrier()
    {
        RegisterNetSyncVariableBool("m_HHDown");
        RegisterNetSyncVariableBool("m_HHLocked");
        RegisterNetSyncVariableBool("m_HHBound");
        RegisterNetSyncVariableBool("m_HHTransportReady");
        RegisterNetSyncVariableBool("m_HHBusy");
        RegisterNetSyncVariableBool("m_HHHold");
        RegisterNetSyncVariableFloat("m_HHSync", 0, 1, 3);
        RegisterNetSyncVariableFloat("m_HHGrade", -0.025, 0.025, 4);
        RegisterNetSyncVariableInt("m_HHLow");
        RegisterNetSyncVariableInt("m_HHHigh");
        RegisterNetSyncVariableInt("m_HHLow2");
        RegisterNetSyncVariableInt("m_HHHigh2");
        RegisterNetSyncVariableInt("m_HHLow3");
        RegisterNetSyncVariableInt("m_HHHigh3");
        m_EngineStartOK = "Truck_01_engine_start_SoundSet";
        m_EngineStartBattery = "Truck_01_engine_failed_start_battery_SoundSet";
        // The truck has no plug-failure set in DZ_Sounds_Effects.
        m_EngineStartPlug = "offroad_engine_failed_start_sparkplugs_SoundSet";
        m_EngineStartFuel = "Truck_01_engine_failed_start_fuel_SoundSet";
        m_EngineStop = "Truck_01_engine_stop_SoundSet";
        m_EngineStopFuel = "Truck_01_engine_stop_fuel_SoundSet";
        m_CarDoorOpenSound = "Truck_01_door_open_SoundSet";
        m_CarDoorCloseSound = "Truck_01_door_close_SoundSet";
        m_LightsComponent.RegisterLight("Front", new VehicleLightData(new Truck_01LightProfileFront()));
        m_LightsComponent.RegisterLight("Rear", new VehicleLightData(new Truck_01LightProfileRear()));
        m_HornComponent.RegisterSound(VehicleHornMode.SHORT, "Truck_01_Horn_Short_SoundSet");
        m_HornComponent.RegisterSound(VehicleHornMode.LONG, "Truck_01_Horn_SoundSet");
        SetEnginePos("0 1.25 3.95");
    }

    override int GetAnimInstance() { return VehicleAnimInstances.V3S; }
    override int GetSeatAnimationType(int posIdx)
    {
        if (posIdx == 0)
            return DayZPlayerConstants.VEHICLESEAT_DRIVER;
        if (posIdx == 1)
            return DayZPlayerConstants.VEHICLESEAT_CODRIVER;
        return 0;
    }
    override int GetCrewIndex(string selection)
    {
        if (selection == "seat_driver")
            return 0;
        if (selection == "seat_codriver")
            return 1;
        return -1;
    }
    override bool CanReachSeatFromSeat(int currentSeat, int nextSeat) { return false; }

    // A missing door leaves the opening free. A closed door blocks entry and exit.
    static const string HH_DRIVER_DOORS = "HH_DriverDoors";
    static const string HH_CODRIVER_DOORS = "HH_CoDriverDoors";

    override int GetCarDoorsState(string slotType)
    {
        CarDoor carDoor;
        Class.CastTo(carDoor, FindAttachmentBySlotName(slotType));
        if (!carDoor)
            return CarDoorState.DOORS_MISSING;
        if (slotType == HH_DRIVER_DOORS)
            return TranslateAnimationPhaseToCarDoorState("DoorsDriver");
        if (slotType == HH_CODRIVER_DOORS)
            return TranslateAnimationPhaseToCarDoorState("DoorsCoDriver");
        return CarDoorState.DOORS_MISSING;
    }

    override bool CrewCanGetThrough(int posIdx)
    {
        if (posIdx == 0)
            return GetCarDoorsState(HH_DRIVER_DOORS) != CarDoorState.DOORS_CLOSED;
        if (posIdx == 1)
            return GetCarDoorsState(HH_CODRIVER_DOORS) != CarDoorState.DOORS_CLOSED;
        return false;
    }

    override string GetDoorSelectionNameFromSeatPos(int posIdx)
    {
        if (posIdx == 0)
            return "doors_driver";
        if (posIdx == 1)
            return "doors_codriver";
        return super.GetDoorSelectionNameFromSeatPos(posIdx);
    }

    override string GetDoorInvSlotNameFromSeatPos(int posIdx)
    {
        if (posIdx == 0)
            return HH_DRIVER_DOORS;
        if (posIdx == 1)
            return HH_CODRIVER_DOORS;
        return super.GetDoorInvSlotNameFromSeatPos(posIdx);
    }

    override string GetAnimSourceFromSelection(string selection)
    {
        if (selection == "doors_driver")
            return "DoorsDriver";
        if (selection == "doors_codriver")
            return "DoorsCoDriver";
        return "";
    }

    override string GetDoorConditionPointFromSelection(string selection)
    {
        if (selection == "seat_driver" || selection == "doors_driver")
            return "seat_con_1_1";
        if (selection == "seat_codriver" || selection == "doors_codriver")
            return "seat_con_2_1";
        return "";
    }

    override bool CanReachDoorsFromSeat(string pDoorsSelection, int pCurrentSeat)
    {
        if (pCurrentSeat == 0)
            return pDoorsSelection == "DoorsDriver";
        if (pCurrentSeat == 1)
            return pDoorsSelection == "DoorsCoDriver";
        return false;
    }

    override int GetSeatIndexFromDoor(string pDoorSelection)
    {
        if (pDoorSelection == "DoorsDriver")
            return 0;
        if (pDoorSelection == "DoorsCoDriver")
            return 1;
        return -1;
    }

    // Closed doors quieten the cab, as on the vanilla V3S.
    override float OnSound(CarSoundCtrl ctrl, float oldValue)
    {
        if (ctrl == CarSoundCtrl.DOORS)
        {
            float closed = 0;
            if (GetCarDoorsState(HH_DRIVER_DOORS) == CarDoorState.DOORS_CLOSED)
                closed += 0.4;
            if (GetCarDoorsState(HH_CODRIVER_DOORS) == CarDoorState.DOORS_CLOSED)
                closed += 0.4;
            return Math.Clamp(closed, 0, 1);
        }
        return super.OnSound(ctrl, oldValue);
    }

    // A modest driver-side bias lets the cab edge remain visible beside the mast.
    override float GetTransportCameraDistance()
    {
        return 17.8;
    }
    override vector GetTransportCameraOffset() { return "1.35 4.60 0.20"; }
    override bool IsVitalSparkPlug() { return false; }
    override bool IsVitalGlowPlug() { return true; }
    override bool IsVitalEngineBelt() { return false; }
    override bool IsVitalRadiator() { return false; }
    override bool NeedElectricitySourceDevice() { return true; }
    override EntityAI GetElectricitySourceDevice() { return GetInventory().FindAttachment(TruckBattery.SLOT_ID); }
    override string GetElectricitySourceDeviceType() { return "TruckBattery"; }

    override void SetActions()
    {
        super.SetActions();
        AddAction(HH_Lower);
        AddAction(HH_Raise);
        AddAction(HH_Secure);
        AddAction(HH_Release);
    }

    protected void HH_FitPart(string typeName, string slot)
    {
        if (!FindAttachmentBySlotName(slot))
            GetInventory().CreateAttachmentEx(typeName, InventorySlots.GetSlotIdFromString(slot));
    }


    override void OnDriverEnter(Human player)
    {
        super.OnDriverEnter(player);
        m_HHCabGrace = Math.Max(1.0, m_HHCabGrace);
    }

    override void OnDriverExit(Human player)
    {
        m_HHCabGrace = 1.0;
        super.OnDriverExit(player);
    }

    protected void HH_EndView()
    {
        if (!m_HHDisplay)
            return;
        m_HHDisplay.End(this);
        m_HHDisplay = null;
        m_HHViewRetry = 1.0;
    }

    protected bool HH_CanDisplay(CarScript machine)
    {
        if (!m_HHBound)
            return false;
        if (!m_HHLocked)
            return false;
        if (m_HHPendingSync)
            return false;
        if (!m_HHTransportReady)
            return false;
        if (!machine)
            return false;
        if (machine.IsPendingDeletion())
            return false;
        if (!m_HHPair)
            return false;
        if (HH_View.Kind(machine) == "")
            return false;
        if (machine != g_Game.GetObjectByNetworkId(m_HHLow, m_HHHigh))
            return false;
        if (!g_Game.GetPlayer())
            return false;
        if (!CrewDriver())
            return false;
        if (CrewDriver() != g_Game.GetPlayer())
            return false;
        if (!IsOwner())
            return false;
        if (machine.IsOwner())
            return false;
        if (m_HHBusy)
            return false;
        if (m_HHDown || m_HHPhase != 0)
            return false;
        if (!dBodyIsSet(this))
            return false;
        if (!dBodyIsSet(machine))
            return false;
        vector up = GetDirectionUp();
        if (up[1] < 0.86)
            return false;
        if (!HH_Empty(machine))
            return false;
        if (machine.EngineIsOn())
            return false;
        if (machine.FindAttachmentBySlotName("HF_Load") || machine.FindAttachmentBySlotName("HF_Load_2") || machine.FindAttachmentBySlotName("HF_Load_3"))
            return false;
        return true;
    }

    protected void HH_DisplayTick(float dt)
    {
        if (g_Game.IsServer())
            return;
        m_HHViewRetry = Math.Max(0, m_HHViewRetry - dt);
        CarScript machine = m_HHMachine;
        if (!HH_CanDisplay(machine))
        {
            if (m_HHDisplay)
                HH_EndView();
            m_HHViewAttempts = 0;
            return;
        }
        if (m_HHDisplay)
        {
            if (!m_HHDisplay.Check(this, machine, dt))
            {
                HH_EndView();
                // No oscillation or mid-drive recapture after an unsafe pose.
                m_HHViewAttempts = 3;
            }
            return;
        }
        if (m_HHViewRetry > 0)
            return;
        if (m_HHViewAttempts >= 3)
        {
            return;
        }
        if (!HH_Fits(machine))
        {
            return;
        }
        if (GetVelocity(this).Length() > 0.05)
        {
            return;
        }
        if (GetVelocity(machine).Length() > 0.10)
        {
            return;
        }
        m_HHViewAttempts++;
        m_HHDisplay = new HH_DeckDisplay;
        if (!m_HHDisplay.Begin(this, machine))
        {
            HH_EndView();
            return;
        }
    }

    // The helper origin is the hinge. Coordinates are from the serialized
    // collision faces under the ramp tread.
    protected float HH_SurfaceY(float z)
    {
        if (z >= -2.60042556)
            return z * 0.51018321 / 2.60042556;
        return -0.51018321 + (z + 2.60042556) * 0.22981679 / 2.62915030;
    }

    // A convex, seam-free top for each leaf. Box sizes are full dimensions.
    // Place the centre half a thickness BELOW the serialized top, along its
    // normal. The bottom is buried at the toe and relieved by the truck filter.
    protected PhysicsGeomDef HH_Leaf(string label, float x, float frontZ, float backZ)
    {
        vector front = Vector(x, HH_SurfaceY(frontZ), frontZ);
        vector back = Vector(x, HH_SurfaceY(backZ), backZ);
        vector axis = front - back;
        float length = axis.Length();
        vector along = axis * (1.0 / length);
        vector up = Vector(0, along[2], -along[1]);
        PhysicsGeom shape = PhysicsGeom.CreateBox(Vector(0.79, 0.10, length));
        if (!shape)
            return null;
        PhysicsGeomDef leaf = new PhysicsGeomDef(label, shape, "material/default", 0xffffffff);
        leaf.Frame[0] = "1 0 0";
        leaf.Frame[1] = up;
        leaf.Frame[2] = along;
        leaf.Frame[3] = (front + back) * 0.5 - up * 0.05;
        return leaf;
    }

    protected bool HH_InstallSupport()
    {
        // Only the fresh local helper can own this body. Install at final
        // pose. Never destroy, replace or rebuild either vehicle body.
        if (dBodyIsSet(m_HHTracks))
            dBodyDestroy(m_HHTracks);
        m_HHTracks.SetFlags(EntityFlags.SOLID, false);
        m_HHTracks.Update();
        PhysicsGeomDef lu = HH_Leaf("hh_lu", 0.505, 0, -2.60042556);
        PhysicsGeomDef ll = HH_Leaf("hh_ll", 0.505, -2.60042556, -5.22957586);
        PhysicsGeomDef ru = HH_Leaf("hh_ru", -0.505, 0, -2.60042556);
        PhysicsGeomDef rl = HH_Leaf("hh_rl", -0.505, -2.60042556, -5.22957586);
        PhysicsGeomDef defs[4] = {lu, ll, ru, rl};
        if (!lu || !ll || !ru || !rl)
        {
            for (int i = 0; i < 4; i++)
            {
                if (defs[i])
                    dGeomDestroy(defs[i].Geometry);
            }
            return false;
        }
        Physics support = Physics.CreateStaticEx(m_HHTracks, defs);
        if (!support)
            return false;
        support.ChangeSimulationState(SimulationState.COLLISION);
        dBodySetSolid(m_HHTracks, true);
        return support.GetNumGeoms() == 4 && support.GetSimulationState() == SimulationState.COLLISION && dBodyIsSolid(m_HHTracks);
    }

    protected bool HH_Parked()
    {
        return HH_Rules.Parked(EngineIsOn(), GetVelocity(this).Length());
    }

    // Native vehicle commands must run on a truck free of our static
    // override. Cover both seats and the gap before CrewMember is populated.
    protected bool HH_CabOccupied()
    {
        for (int i = 0; i < CrewSize(); i++)
        {
            if (CrewMember(i))
                return true;
        }
        return false;
    }

    void HH_BeginCabEntry()
    {
        m_HHCabGrace = 3.0;
        if (m_HHAnchored)
            HH_Anchor();
    }

    bool HH_AllowStartAction()
    {
        bool clear = !m_HHDown && !m_HHBusy && !m_HHHold && m_HHPhase <= 0 && !m_HHPendingSync;
        return clear;
    }

    protected bool HH_ShouldAnchor()
    {
        if (m_HHBound || m_HHCabGrace > 0 || HH_CabOccupied())
            return false;
        return (m_HHDown || m_HHBusy || m_HHPhase > 0) && (m_HHAnchored || HH_Parked());
    }

    // Body type and simulation mode are separate native properties. Pair
    // every controller-owned disable with an explicit enable even if the
    // underlying rigid body reports IsDynamic throughout.
    protected void HH_ReleaseAnchor()
    {
        if (!m_HHAnchored || !dBodyIsSet(this))
            return;
        dBodyDynamic(this, true);
        dBodyActive(this, ActiveState.ACTIVE);
        m_HHAnchored = false;
    }

    protected void HH_Anchor()
    {
        if (m_HHSettling || !HH_ShouldAnchor())
        {
            HH_ReleaseAnchor();
            return;
        }
        if (m_HHAnchored || !dBodyIsSet(this) || !dBodyIsDynamic(this))
            return;
        Physics body = GetPhysics();
        if (!body || body.IsKinematic() || body.GetSimulationState() != SimulationState.SIMULATION)
            return;
        dBodyDynamic(this, false);
        m_HHAnchored = true;
    }

    // PhysicsFixedJoint is a native handle (typedef int[]): DayZ refuses
    // "m_HHJoint != null" but accepts a truth test.
    protected bool HH_Joined()
    {
        if (m_HHJoint)
            return true;
        return false;
    }

    protected bool HH_Freight(int first)
    {
        if (!HH_HasBays())
            return false;
        for (int i = first; i <= 8; i++)
        {
            if (FindAttachmentBySlotName("HF_Bay_" + i.ToString()))
                return true;
        }
        return false;
    }

    // A deck with HF_CargoBays in its config also takes freight.
    bool HH_HasBays() { return HF_Freight.BayCount(this) > 0; }

    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        if (!super.CanReceiveAttachment(attachment, slotId))
            return false;
        if (!HH_HasBays() || m_HHRestoring)
            return true;
        string name = InventorySlots.GetSlotName(slotId);
        if (name.IndexOf("HF_Bay_") != 0)
            return true;
        return HH_Handling() && !HH_BayTaken(name);
    }

    // Freight moves while the carrier is parked. Restraints on freight alone hold
    // it; with a machine secured the free bays stay in use.
    protected bool HH_Handling()
    {
        return HH_Parked() && !m_HHBusy && (!m_HHLocked || m_HHBound);
    }

    // Freight bays of this deck. The flatdeck has more.
    protected int HH_Bays()
    {
        return 8;
    }

    static int HH_BayNumber(string slot)
    {
        TStringArray parts = new TStringArray;
        slot.Split("_", parts);
        if (parts.Count() < 3)
            return 0;
        return parts[2].ToInt();
    }

    // True when the machine on deck, or a tool on it, stands in this bay's space.
    protected bool HH_BayTaken(string slot)
    {
        array<CarScript> aboard = new array<CarScript>;
        CarScript machine = HH_OnDeck();
        // One working at the front of the deck serves the bays there, as ever.
        if (m_HHBound || (machine && !machine.EngineIsOn() && HH_Empty(machine)))
            HH_Aboard(aboard);
        else if (machine)
            aboard.Insert(machine);
        if (aboard.Count() == 0)
            return false;
        int bay = HH_BayNumber(slot);
        // A machine working on the deck reaches into the bay it serves. The two
        // front bays are out of the way of its wheels.
        if (!m_HHBound && machine && (machine.EngineIsOn() || !HH_Empty(machine)))
            return bay > 2;
        array<Object> ignored = new array<Object>;
        ignored.Insert(this);
        if (m_HHTracks)
            ignored.Insert(m_HHTracks);
        array<Object> met = new array<Object>;
        vector centre = ModelToWorld(GetMemoryPointPos("hf_bay_" + bay.ToString()) + "0 0.98 0");
        if (!g_Game.IsBoxCollidingGeometry(centre, GetOrientation(), "1.16 1.80 0.96", ObjIntersectFire, ObjIntersectGeom, ignored, met))
            return false;
        // Another machine may be loading this bay. Only the one on deck counts.
        foreach (Object obj : met)
        {
            EntityAI thing = EntityAI.Cast(obj);
            if (thing && aboard.Find(CarScript.Cast(thing.GetHierarchyRoot())) >= 0)
                return true;
        }
        return false;
    }

    // The first loaded bay the machine reaches into, or 0.
    protected int HH_Crowded()
    {
        if (!HH_HasBays())
            return 0;
        for (int i = 1; i <= HH_Bays(); i++)
        {
            string slot = "HF_Bay_" + i.ToString();
            if (FindAttachmentBySlotName(slot) && HH_BayTaken(slot))
                return i;
        }
        return 0;
    }

    override bool CanReleaseAttachment(EntityAI attachment)
    {
        if (!super.CanReleaseAttachment(attachment))
            return false;
        if (attachment && attachment.IsKindOf("HF_LoadBase"))
            return HH_Handling();
        if (attachment && attachment.IsKindOf("TruckBattery") && EngineIsOn())
            return false;
        return true;
    }

    // A real vehicle remains in the world. Its native persistent identity,
    // wheels, damage, bottle and inventory never become a freight surrogate.
    protected bool HH_Fits(CarScript machine)
    {
        return HH_ZoneAdvice(machine) == "";
    }

    protected bool HH_Fixture(CarScript machine)
    {
        DIC_Deck deck = DIC_AsDeck();
        DIC_Machine kind = machine.DIC_AsMachine();
        return deck && kind && DIC_Plan.Fixed(deck, kind);
    }

    // ------------------------------------------------------------ several machines
    // What fits where is stated by deck and machine in config and judged by Core (DIC_Plan).


    // Rear end, front end and half width of a machine as it stands, with its tool.
    // hhSize[]={back, front, half width} in the machine's config or in CfgHHMachines;
    // hhReach in a tool's config: how far the machine reaches with it.

    // Standing level on this deck and facing the cab, all of it inside the zone.
    protected bool HH_InZone(CarScript machine)
    {
        return HH_ZoneAdvice(machine) == "";
    }

    protected string HH_ZoneAdvice(CarScript machine)
    {
        array<ref DIC_Stand> none = new array<ref DIC_Stand>;
        DIC_Deck deck = DIC_AsDeck();
        DIC_Stand stand = machine.DIC_StandOn(this);
        if (!deck || !stand)
            return "This deck has no restraints for " + HH_Name(machine) + ".";
        // Held machines settle a little in their chains, and older saves stood further back.
        float slack = 0;
        if (m_HHBound)
            slack = 0.15;
        if (m_HHRestoring || HH_Matches(machine))
            slack = 0.80;
        return DIC_Plan.Refusal(deck, stand, none, slack, m_HHMore.Count() == 0);
    }

    // Without the livery in brackets.
    static string HH_Name(CarScript machine)
    {
        string name = machine.GetDisplayName();
        int bracket = name.IndexOf(" (");
        if (bracket > 0)
            name = name.Substring(0, bracket);
        return name;
    }

    // Every machine on the deck, the rearmost first.
    protected void HH_Aboard(array<CarScript> machines)
    {
        machines.Clear();
        DIC_Deck deck = DIC_AsDeck();
        if (!deck)
        {
            CarScript first = HH_OnDeck();
            if (!first)
                return;
            machines.Insert(first);
            CarScript second = HH_OnDeck(false, first);
            if (second)
                machines.Insert(second);
            return;
        }
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        float middle = (deck.m_Back + deck.m_Front) * 0.5;
        g_Game.GetObjectsAtPosition3D(ModelToWorld(Vector(0, 1.16, middle)), deck.Length() * 0.5 + 2.5, nearby, proxies);
        foreach (Object obj : nearby)
        {
            CarScript machine = CarScript.Cast(obj);
            if (!machine || machine == this || machine.IsPendingDeletion() || !machine.DIC_AsMachine())
                continue;
            vector p = WorldToModel(machine.GetPosition());
            if (Math.AbsFloat(p[0]) > 1.44 || p[1] < 0.46 || p[1] > 2.1 || p[2] < deck.m_Back - 0.4 || p[2] > deck.m_Front)
                continue;
            int at = 0;
            while (at < machines.Count())
            {
                vector q = WorldToModel(machines[at].GetPosition());
                if (q[2] > p[2])
                    break;
                at++;
            }
            machines.InsertAt(machine, at);
        }
    }

    // Is this very machine secured here?
    bool HH_Holds(CarScript machine)
    {
        if (!m_HHBound || !machine)
            return false;
        if (machine == m_HHMachine)
            return true;
        foreach (HH_Held held : m_HHMore)
        {
            if (held.machine == machine)
                return true;
        }
        return false;
    }

    override bool DIC_OwnRestraint()
    {
        return true;
    }

    override bool DIC_Carries(CarScript machine)
    {
        return HH_Holds(machine);
    }

    // The chain set modelled on the deck, for one machine at its marks. Core draws all others.
    override bool DIC_DrawsTies(CarScript machine)
    {
        return m_HHBound && m_HHMore.Count() == 0 && HH_Fixture(machine);
    }

    override void DIC_Mates(array<CarScript> machines)
    {
        HH_Others(machines);
    }

    // The machines secured beside the first, for whoever draws them.
    void HH_Others(array<CarScript> machines)
    {
        machines.Clear();
        foreach (HH_Held held : m_HHMore)
        {
            if (held.machine && !held.machine.IsPendingDeletion())
                machines.Insert(held.machine);
        }
    }

    protected void HH_LetGo(HH_Held held)
    {
        if (held.pair && held.machine && dBodyIsSet(this) && dBodyIsSet(held.machine))
            dBodyRemoveBlock(this, held.pair);
        held.pair = null;
        if (held.joint)
        {
            held.joint.Destroy();
            if (g_Game.IsServer() && held.machine && !held.machine.IsPendingDeletion() && dBodyIsSet(held.machine))
                dBodyActive(held.machine, ActiveState.ACTIVE);
        }
        held.joint = null;
        held.machine = null;
    }

    protected void HH_LetGoAll()
    {
        foreach (HH_Held held : m_HHMore)
            HH_LetGo(held);
        m_HHMore.Clear();
        m_HHLow2 = 0;
        m_HHHigh2 = 0;
        m_HHLow3 = 0;
        m_HHHigh3 = 0;
    }

    protected PhysicsFixedJoint HH_Fix(CarScript machine)
    {
        if (!dBodyIsSet(this) || !dBodyIsSet(machine) || !dBodyIsDynamic(this) || !dBodyIsDynamic(machine) || m_HHAnchored)
            return null;
        // Joint points are relative to the rigid bodies' mass centres.
        vector mine = dBodyGetCenterOfMass(this);
        vector its = dBodyGetCenterOfMass(machine);
        vector anchor = WorldToModel(machine.ModelToWorld(its)) - mine;
        return DIC_Bond.Tie(this, machine, anchor);
    }

    protected bool HH_Hold(HH_Held held, CarScript machine)
    {
        if (!machine || machine.IsPendingDeletion() || !HH_InZone(machine))
            return false;
        held.joint = HH_Fix(machine);
        if (!held.joint)
            return false;
        held.machine = machine;
        machine.GetPersistentID(held.id1, held.id2, held.id3, held.id4);
        HH_ShareOthers();
        return true;
    }

    // Server: network identities of the others.
    protected void HH_ShareOthers()
    {
        int low2 = 0;
        int high2 = 0;
        int low3 = 0;
        int high3 = 0;
        if (m_HHMore.Count() > 0 && m_HHMore[0].machine)
            m_HHMore[0].machine.GetNetworkID(low2, high2);
        if (m_HHMore.Count() > 1 && m_HHMore[1].machine)
            m_HHMore[1].machine.GetNetworkID(low3, high3);
        if (low2 == m_HHLow2 && high2 == m_HHHigh2 && low3 == m_HHLow3 && high3 == m_HHHigh3)
            return;
        m_HHLow2 = low2;
        m_HHHigh2 = high2;
        m_HHLow3 = low3;
        m_HHHigh3 = high3;
        SetSynchDirty();
    }

    // Client: no contacts between the deck and what is secured on it.
    protected void HH_FollowOthers()
    {
        int wanted = 0;
        if (m_HHBound && (m_HHLow2 != 0 || m_HHHigh2 != 0))
            wanted = 1;
        if (wanted == 1 && (m_HHLow3 != 0 || m_HHHigh3 != 0))
            wanted = 2;
        while (m_HHMore.Count() > wanted)
        {
            HH_LetGo(m_HHMore[m_HHMore.Count() - 1]);
            m_HHMore.Remove(m_HHMore.Count() - 1);
        }
        while (m_HHMore.Count() < wanted)
            m_HHMore.Insert(new HH_Held);
        for (int i = 0; i < wanted; i++)
        {
            int low = m_HHLow2;
            int high = m_HHHigh2;
            if (i == 1)
            {
                low = m_HHLow3;
                high = m_HHHigh3;
            }
            HH_Held held = m_HHMore[i];
            CarScript found = CarScript.Cast(g_Game.GetObjectByNetworkId(low, high));
            if (found && held.machine == found && held.pair && dBodyIsSet(this) && dBodyIsSet(found))
                continue;
            HH_LetGo(held);
            if (!found || found.IsPendingDeletion() || !dBodyIsSet(this) || !dBodyIsSet(found))
                continue;
            held.pair = dBodyCollisionBlock(this, found);
            if (held.pair)
                held.machine = found;
        }
    }

    // Server: after a restart, or when a joint was lost, hold the same machines again.
    protected void HH_RestoreOthers()
    {
        if (!g_Game.IsServer())
        {
            HH_FollowOthers();
            return;
        }
        if (!m_HHBound || m_HHSettling || m_HHMore.Count() == 0)
            return;
        array<CarScript> aboard;
        foreach (HH_Held held : m_HHMore)
        {
            if (held.Joined() && !held.machine.IsPendingDeletion() && dBodyIsSet(held.machine))
                continue;
            HH_LetGo(held);
            if (!aboard)
            {
                aboard = new array<CarScript>;
                HH_Aboard(aboard);
            }
            foreach (CarScript machine : aboard)
            {
                int a, b, c, d;
                machine.GetPersistentID(a, b, c, d);
                if ((a == 0 && b == 0 && c == 0 && d == 0) || a != held.id1 || b != held.id2 || c != held.id3 || d != held.id4)
                    continue;
                if (!HH_Empty(machine) || machine.EngineIsOn() || !HH_Supported(machine) || !dBodyIsDynamic(machine))
                    break;
                if (held.posed)
                {
                    held.posed = false;
                    HH_Reseat(machine, held.offset, held.turn);
                }
                HH_Hold(held, machine);
                break;
            }
        }
    }

    // Put a restored machine back exactly where it was secured.
    protected void HH_Reseat(CarScript machine, vector offset, vector turn)
    {
        vector truck[4], load[4];
        GetTransform(truck);
        vector basis[3];
        vector relative[4];
        Math3D.YawPitchRollMatrix(turn, basis);
        relative[0] = basis[0];
        relative[1] = basis[1];
        relative[2] = basis[2];
        relative[3] = offset;
        Math3D.MatrixMultiply4(truck, relative, load);
        machine.SetTransform(load);
        SetVelocity(machine, GetVelocity(this));
        dBodyActive(machine, ActiveState.ACTIVE);
        machine.Synchronize();
    }

    protected void HH_Seat(CarScript machine, out vector offset, out vector turn)
    {
        vector truck[4], load[4];
        GetTransform(truck);
        machine.GetTransform(load);
        vector relative[4];
        vector basis[3];
        Math3D.MatrixInvMultiply4(truck, load, relative);
        basis[0] = relative[0];
        basis[1] = relative[1];
        basis[2] = relative[2];
        offset = relative[3];
        turn = Math3D.MatrixToAngles(basis);
    }

    // Stopped, empty and stowed for the road, or what is missing.
    protected string HH_Stowed(CarScript machine)
    {
        if (!HH_Empty(machine) || !HH_Rules.Parked(machine.EngineIsOn(), GetVelocity(machine).Length()))
            return "Stop, switch off and get out of the machine.";
        return machine.DIC_StowRefusal();
    }

    // Several machines: each in the zone, none reaching into the next.
    protected string HH_Arranged(array<CarScript> aboard)
    {
        DIC_Deck deck = DIC_AsDeck();
        if (!deck)
            return "This deck has no restraints.";
        int most = Math.Min(HH_MOST, deck.m_Most);
        if (aboard.Count() > most)
            return "This deck secures " + most.ToString() + " at a time.";
        array<ref DIC_Stand> held = new array<ref DIC_Stand>;
        foreach (CarScript machine : aboard)
        {
            DIC_Stand stand = machine.DIC_StandOn(this);
            if (!stand)
                return HH_Name(machine) + " cannot be secured.";
            string advice = DIC_Plan.Refusal(deck, stand, held, 0, aboard.Count() == 1);
            if (advice != "")
            {
                if (aboard.Count() > 1)
                    advice = HH_Name(machine) + ": " + advice;
                return advice;
            }
            held.Insert(stand);
        }
        return "";
    }

    // How to reach the marks from here.

    protected bool HH_Matches(CarScript machine)
    {
        int a, b, c, d;
        machine.GetPersistentID(a, b, c, d);
        if (a == 0 && b == 0 && c == 0 && d == 0)
            return false;
        return a == m_HHId1 && b == m_HHId2 && c == m_HHId3 && d == m_HHId4;
    }

    protected CarScript HH_Saved()
    {
        if (m_HHMore.Count() == 0)
            return HH_OnDeck(true);
        array<CarScript> aboard = new array<CarScript>;
        HH_Aboard(aboard);
        foreach (CarScript machine : aboard)
        {
            if (HH_Matches(machine))
                return machine;
        }
        return null;
    }

    protected CarScript HH_OnDeck(bool savedOnly = false, CarScript skip = null)
    {
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        vector heel = GetMemoryPointPos("hh_pivot");
        g_Game.GetObjectsAtPosition3D(ModelToWorld("0 1.16 -1.95"), 4.9, nearby, proxies);
        foreach (Object obj : nearby)
        {
            CarScript machine = CarScript.Cast(obj);
            if (!machine || machine == this || machine == skip || machine.IsPendingDeletion() || !machine.DIC_AsMachine())
                continue;
            if (savedOnly && !HH_Matches(machine))
                continue;
            vector p = WorldToModel(machine.GetPosition());
            if (Math.AbsFloat(p[0]) < 1.44 && p[1] > 0.46 && p[1] < 2.1 && p[2] > heel[2] - 0.22 && p[2] < 1.94)
                return machine;
        }
        return null;
    }

    protected bool HH_Empty(CarScript machine)
    {
        for (int i = 0; i < machine.CrewSize(); i++)
        {
            if (machine.CrewMember(i))
                return false;
        }
        return true;
    }

    protected void HH_Detach()
    {
        if (m_HHDisplay)
            HH_EndView();
        m_HHViewAttempts = 0;
        bool changed = false;
        if (m_HHPair)
        {
            if (m_HHMachine && dBodyIsSet(this) && dBodyIsSet(m_HHMachine))
            {
                dBodyRemoveBlock(this, m_HHPair);
            }
            changed = true;
        }
        m_HHPair = null;
        if (m_HHJoint)
        {
            m_HHJoint.Destroy();
            changed = true;
        }
        m_HHJoint = null;
        if (changed && !IsPendingDeletion())
        {
            if (g_Game.IsServer() && m_HHMachine && !m_HHMachine.IsPendingDeletion() && dBodyIsSet(m_HHMachine))
                dBodyActive(m_HHMachine, ActiveState.ACTIVE);
            if (!m_HHAnchored && dBodyIsSet(this) && dBodyIsDynamic(this))
                dBodyActive(this, ActiveState.ACTIVE);
        }
        m_HHMachine = null;
    }

    // DayZ's springs push a machine up without pushing the deck down. Tied down level, a
    // machine on hard springs then lifts a light trailer. Such a machine states as ride the
    // height above the deck at which its springs hang free: the deck carries it all.
    protected float HH_Perch(CarScript machine)
    {
        DIC_Machine kind = machine.DIC_AsMachine();
        DIC_Deck deck = DIC_AsDeck();
        if (!kind || !deck || kind.m_Ride < 0 || DIC_TakesWeight())
            return 0;
        vector at = WorldToModel(machine.GetPosition());
        return Math.Clamp(deck.m_Floor + kind.m_Ride - at[1], 0, 0.08);
    }

    protected bool HH_Bind(CarScript machine)
    {
        if (!g_Game.IsServer())
            return false;
        if (!machine || machine.IsPendingDeletion())
            return false;
        if (!dBodyIsSet(this) || !dBodyIsSet(machine))
            return false;
        if (!HH_Fits(machine))
            return false;
        if (!dBodyIsDynamic(this))
            return false;
        if (!dBodyIsDynamic(machine))
            return false;
        if (m_HHJoint || m_HHMachine || m_HHAnchored)
            return false;
        // Joint points are relative to the rigid bodies' mass centres.
        // Choose the parked forklift COM as the common world point. Rotate
        // its offset through the forklift frame before entering truck space.
        vector truckCOM = dBodyGetCenterOfMass(this);
        vector forkCOM = dBodyGetCenterOfMass(machine);
        vector anchor = WorldToModel(machine.ModelToWorld(forkCOM)) - truckCOM;
        anchor[1] = anchor[1] + HH_Perch(machine);
        m_HHJoint = DIC_Bond.Tie(this, machine, anchor);
        if (!m_HHJoint)
            return false;
        m_HHMachine = machine;
        machine.GetNetworkID(m_HHLow, m_HHHigh);
        machine.GetPersistentID(m_HHId1, m_HHId2, m_HHId3, m_HHId4);
        SetSynchDirty();
        return true;
    }

    // Replicate the result, never a native handle. Keep the tight pose gate on
    // the server where the joint is solved. Clients see two interpolated poses.
    protected void HH_RefreshReady()
    {
        if (!g_Game.IsServer())
            return;
        bool ready = m_HHBound && m_HHLocked && HH_Joined() && m_HHMachine && !m_HHMachine.IsPendingDeletion();
        if (ready)
            ready = dBodyIsSet(this) && dBodyIsSet(m_HHMachine) && dBodyIsDynamic(this) && dBodyIsDynamic(m_HHMachine);
        if (ready)
            ready = HH_Empty(m_HHMachine) && !m_HHMachine.EngineIsOn() && HH_Fits(m_HHMachine);
        foreach (HH_Held held : m_HHMore)
        {
            if (!ready)
                break;
            ready = held.Joined() && !held.machine.IsPendingDeletion() && dBodyIsSet(held.machine) && dBodyIsDynamic(held.machine);
            if (ready)
                ready = HH_Empty(held.machine) && !held.machine.EngineIsOn() && HH_InZone(held.machine);
        }
        if (ready != m_HHTransportReady)
        {
            m_HHTransportReady = ready;
            SetSynchDirty();
        }
    }

    protected void HH_RestoreJoint()
    {
        HH_RestoreFirst();
        HH_RestoreOthers();
    }

    protected void HH_RestoreFirst()
    {
        if (!m_HHBound)
        {
            if (m_HHMachine || m_HHJoint || m_HHPair)
                HH_Detach();
            return;
        }
        CarScript found;
        if (!g_Game.IsServer())
        {
            // No constraint between a predicting truck and a remote pawn.
            // Suppress mutual contacts only for the exact replicated pair.
            if (m_HHLow != 0 || m_HHHigh != 0)
                found = CarScript.Cast(g_Game.GetObjectByNetworkId(m_HHLow, m_HHHigh));
            if (!found || found.IsPendingDeletion() || !found.DIC_AsMachine())
            {
                HH_Detach();
                return;
            }
            if (m_HHMachine == found && m_HHPair && dBodyIsSet(this) && dBodyIsSet(found))
                return;
            HH_Detach();
            if (!dBodyIsSet(this) || !dBodyIsSet(found))
            {
                return;
            }
            m_HHPair = dBodyCollisionBlock(this, found);
            if (!m_HHPair)
            {
                return;
            }
            m_HHMachine = found;
            return;
        }
        if (m_HHMachine && !m_HHMachine.IsPendingDeletion() && m_HHJoint && dBodyIsSet(this) && dBodyIsSet(m_HHMachine))
            return;
        HH_Detach();
        if (m_HHSettling)
            return;
        found = HH_Saved();
        if (found && !found.IsPendingDeletion() && HH_Empty(found) && !found.EngineIsOn())
        {
            if (!HH_Supported(found) || !dBodyIsDynamic(found))
                return;
            if (m_HHHasPose)
            {
                // Only the exact unoccupied saved machine, still over the
                // deck. Consume the pose once, even if joint creation fails.
                vector truck[4], load[4];
                GetTransform(truck);
                vector basis[3];
                vector relative[4];
                Math3D.YawPitchRollMatrix(m_HHTurn, basis);
                relative[0] = basis[0];
                relative[1] = basis[1];
                relative[2] = basis[2];
                relative[3] = m_HHOffset;
                Math3D.MatrixMultiply4(truck, relative, load);
                m_HHHasPose = false;
                found.SetTransform(load);
                SetVelocity(found, GetVelocity(this));
                dBodyActive(found, ActiveState.ACTIVE);
                found.Synchronize();
            }
            HH_Bind(found);
        }
    }

    protected string HH_Restrain()
    {
        array<CarScript> aboard = new array<CarScript>;
        HH_Aboard(aboard);
        if (aboard.Count() > 0)
        {
            string refusal = HH_Arranged(aboard);
            if (refusal != "")
                return refusal;
            foreach (CarScript each : aboard)
            {
                refusal = HH_Stowed(each);
                if (refusal != "")
                {
                    if (aboard.Count() > 1)
                        refusal = HH_Name(each) + ": " + refusal;
                    return refusal;
                }
            }
            int crowded = HH_Crowded();
            if (crowded > 0)
                return "Clear freight bay " + crowded.ToString() + ". A machine reaches into it.";
            HH_ReleaseAnchor();
            for (int n = 1; n < aboard.Count(); n++)
                m_HHMore.Insert(new HH_Held);
            bool held = HH_Bind(aboard[0]);
            for (int i = 1; i < aboard.Count() && held; i++)
                held = HH_Hold(m_HHMore[i - 1], aboard[i]);
            if (!held)
            {
                HH_Detach();
                HH_LetGoAll();
                HH_Anchor();
                return "No physics connection. Keep the truck parked.";
            }
            m_HHBound = true;
        }
        else if (!HH_Freight(1))
            return "There is no freight or machine on the deck.";
        m_HHLocked = true;
        HH_RefreshReady();
        if (aboard.Count() > 1)
            return aboard.Count().ToString() + " machines secured. The free freight bays stay in use.";
        if (m_HHBound)
            return "Machine secured. The free freight bays stay in use.";
        return "Deck restraints engaged.";
    }

    // Why this truck cannot drive now, or "". Only what blocks the truck itself.
    protected string HH_StartRefusal()
    {
        if (m_HHBusy || m_HHHold)
            return "The loading ramps are still moving.";
        if (m_HHDown || m_HHPhase > 0)
            return "Fold the loading ramps first.";
        if (m_HHPendingSync || !dBodyIsSet(this) || m_HHAnchored || !dBodyIsDynamic(this) || m_HHTracks || m_HHTrackBlock)
            return "The deck is not ready yet. Try again in a moment.";
        return "";
    }

    // Server: what on this deck is not secured, or "". It never keeps an engine from starting.
    string HH_LoadWarning()
    {
        array<CarScript> aboard = new array<CarScript>;
        HH_Aboard(aboard);
        foreach (CarScript each : aboard)
        {
            if (!HH_Holds(each))
                return HH_Name(each) + " is NOT secured on the deck and can slide off. Stop and secure it before driving on.";
        }
        if (m_HHBound)
        {
            HH_RefreshReady();
            if (!m_HHTransportReady)
                return "The secured machine is in use or its restraints do not hold. Leave it switched off and empty, or release and secure it again.";
        }
        if (HH_Freight(1) && !m_HHLocked)
            return "The freight on the deck is NOT secured. Use Secure load before driving on.";
        return "";
    }

    // Only the secured machine itself is kept from starting (DIC_Carried.c), never its carrier.
    override bool OnBeforeEngineStart()
    {
        if (!super.OnBeforeEngineStart())
            return false;
        string reason = HH_StartRefusal();
        if (reason != "")
        {
            DI_TellDriver(GetDisplayName(), reason);
            return false;
        }
        if (g_Game.IsServer())
            DI_TellDriver("Load not secured", HH_LoadWarning());
        return true;
    }

    protected bool HH_Clear()
    {
        array<Object> ignore = new array<Object>;
        ignore.Insert(this);
        if (m_HHTracks)
            ignore.Insert(m_HHTracks);
        vector pivot = GetMemoryPointPos("hh_pivot");
        vector centre = ModelToWorld(Vector(0, 1.93, pivot[2] - 2.70));
        return !g_Game.IsBoxCollidingGeometry(centre, GetOrientation(), "2.36 3.62 6.20", ObjIntersectFire, ObjIntersectGeom, ignore);
    }

    protected bool HH_Ground()
    {
        float total = 0;
        float previous = 0;
        int count = 0;
        // A parked truck pitches as the HF25 transfers its rear axle from
        // the ground-supported tracks to the fixed tail. Allow extra trim
        // only after both leaves have reached their down stops.
        float limit = 0.095;
        if (m_HHDown && !m_HHBusy && m_HHPhase >= 1)
            limit = 0.130;
        array<string> toes = {"hh_left_toe", "hh_right_toe"};
        foreach (string point : toes)
        {
            // Stay outside the HF25 tyre track when it crosses the toe.
            vector sample = GetMemoryPointPos(point);
            sample[0] = sample[0] * 1.68;
            vector p = ModelToWorld(sample);
            vector contact, normal;
            int component;
            if (!DayZPhysics.RaycastRV(p + "0 0.3 0", p - "0 0.3 0", contact, normal, component, null, this, m_HHTracks, true, false, ObjIntersectGeom))
                return false;
            vector relative = WorldToModel(contact);
            if (relative[1] < -0.095 || relative[1] > limit || g_Game.GetWaterDepth(contact) > 0.03)
                return false;
            if (count > 0 && Math.AbsFloat(relative[1] - previous) > 0.03)
                return false;
            previous = relative[1];
            total += previous;
            count++;
        }
        vector heel = GetMemoryPointPos("hh_pivot");
        vector tip = GetMemoryPointPos("hh_left_toe");
        float grade = HH_Rules.Trim(total * 0.5, heel[2] - tip[2], heel[1] - tip[1]);
        if (Math.AbsFloat(grade - m_HHGrade) > 0.0004)
            m_HHGrade = grade;
        return true;
    }

    bool HH_Permit(PlayerBase player, ActionTarget target, int command)
    {
        if (!player || !target || player.GetCommand_Vehicle())
            return false;
        if (m_HHBusy || !HH_Parked() || IsRuined())
            return false;
        if ((command == HH_Command.SECURE || command == HH_Command.RELEASE) && HH_AtLoad(player, target))
            return m_HHLocked == (command == HH_Command.RELEASE);
        if (target.GetObject() != this)
            return false;
        vector pos = WorldToModel(player.GetPosition());
        float side = Math.AbsFloat(pos[0]);
        float dx = side - 1.23;
        float dz = pos[2] + 3.34;
        if (side < 1.06 || dx * dx + dz * dz > 2.1025 || Math.AbsFloat(pos[1]) > 1.1)
            return false;
        array<string> list = new array<string>;
        GetActionComponentNameList(target.GetComponentIndex(), list);
        if (list.Find("hh_control") < 0)
            return false;
        if (command == HH_Command.LOWER)
            return !m_HHDown;
        if (command == HH_Command.RAISE)
            return m_HHDown;
        if (command == HH_Command.SECURE)
            return !m_HHLocked;
        return command == HH_Command.RELEASE && m_HHLocked;
    }

    // Beside the deck, on either side, looking at the load or at the deck under it.
    protected bool HH_AtLoad(PlayerBase player, ActionTarget target)
    {
        CarScript machine = HH_OnDeck();
        if (!machine && !HH_Freight(1) && !m_HHBound)
            return false;
        CarScript root = HH_Root(target);
        if (!root || (root != this && root != machine && !HH_Loaded(root)))
            return false;
        float front = 1.9;
        if (HH_HasBays())
        {
            vector bay = GetMemoryPointPos("hf_bay_1");
            front = bay[2] + 0.7;
        }
        vector pos = WorldToModel(player.GetPosition());
        return Math.AbsFloat(pos[0]) < 3.2 && pos[2] > -6.8 && pos[2] < front && Math.AbsFloat(pos[1]) < 2.0;
    }

    bool HH_Loaded(CarScript machine)
    {
        array<CarScript> aboard = new array<CarScript>;
        HH_Aboard(aboard);
        return aboard.Find(machine) >= 0;
    }

    static CarScript HH_Root(ActionTarget target)
    {
        EntityAI thing = EntityAI.Cast(target.GetObject());
        if (!thing)
            return null;
        return CarScript.Cast(thing.GetHierarchyRoot());
    }

    // The carrier an action is aimed at: itself, or the one under the machine aimed at.
    static DIC_Carrier HH_Carrier(ActionTarget target)
    {
        if (!target)
            return null;
        CarScript machine = HH_Root(target);
        DIC_Carrier truck = DIC_Carrier.Cast(machine);
        if (truck)
            return truck;
        if (!machine || !machine.DIC_AsMachine())
            return null;
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        g_Game.GetObjectsAtPosition3D(machine.GetPosition(), 9, nearby, proxies);
        foreach (Object obj : nearby)
        {
            truck = DIC_Carrier.Cast(obj);
            if (truck && !truck.IsPendingDeletion() && (truck.HH_OnDeck() == machine || truck.HH_Loaded(machine)))
                return truck;
        }
        return null;
    }

    // What the prompt names.
    string HH_LoadName()
    {
        array<CarScript> aboard = new array<CarScript>;
        HH_Aboard(aboard);
        if (aboard.Count() > 1)
            return aboard.Count().ToString() + " machines";
        if (aboard.Count() == 1)
            return HH_Name(aboard[0]);
        return "freight";
    }

    protected string HH_Change(int command)
    {
        if (command == HH_Command.SECURE)
            return HH_Restrain();
        if (command == HH_Command.RELEASE)
        {
            HH_Detach();
            HH_LetGoAll();
            m_HHLocked = false;
            m_HHBound = false;
            m_HHHasPose = false;
            HH_RefreshReady();
            m_HHLow = 0;
            m_HHHigh = 0;
            m_HHId1 = 0;
            m_HHId2 = 0;
            m_HHId3 = 0;
            m_HHId4 = 0;
            return "Deck restraints released.";
        }
        if (!HH_Clear())
            return "Clear the area behind the truck.";
        if (command == HH_Command.LOWER && !HH_Ground())
            return "Park on firm level ground with both ramp tips supported.";
        m_HHDown = command == HH_Command.LOWER;
        m_HHBusy = true;
        m_HHHold = false;
        return "Tracks moving. Keep the sweep clear until both leaves stop.";
    }

    void HH_Operate(PlayerBase player, ActionTarget target, int command)
    {
        if (!g_Game.IsServer() || !HH_Permit(player, target, command))
            return;
        string message = HH_Change(command);
        HH_Publish();
        NotificationSystem.SendNotificationToPlayerExtended(player, 4, "H800", message);
    }

    protected void HH_Publish()
    {
        m_HHSync = m_HHPhase;
        SetSynchDirty();
        HH_Apply();
    }

    protected void HH_Apply()
    {
        SetAnimationPhase("hh_grade", 0.5 + m_HHGrade * m_HHPhase / 0.05);
        SetAnimationPhase("hh_ramp", m_HHPhase);
        SetAnimationPhase("hh_fold", m_HHPhase);
        if (m_HHLocked)
            SetAnimationPhase("hh_lock", 1);
        else
            SetAnimationPhase("hh_lock", 0);
        // These chains fit the HF25. A machine with marks of its own stands elsewhere.
        CarScript held = m_HHMachine;
        if (m_HHBound && !held)
            held = HH_OnDeck();
        if (m_HHBound && m_HHMore.Count() == 0 && (!held || HH_Fixture(held)))
            SetAnimationPhase("hh_machine", 0);
        else
            SetAnimationPhase("hh_machine", 1);
        if (m_HHBusy || !m_HHDown || m_HHPhase < 1)
            HH_RemoveTracks();
        // One balanced transition per change of the loading state.
        if (HH_ShouldAnchor() != m_HHAnchored)
            HH_Anchor();
    }

    protected void HH_RemoveTracks()
    {
        if (m_HHTrackBlock && m_HHTracks && dBodyIsSet(this) && dBodyIsSet(m_HHTracks))
            dBodyRemoveBlock(this, m_HHTrackBlock);
        m_HHTrackBlock = null;
        if (m_HHTracks)
        {
            g_Game.ObjectDelete(m_HHTracks);
        }
        m_HHTracks = null;
    }

    protected void HH_Surface()
    {
        if (m_HHSettling || !m_HHDown || m_HHBusy || m_HHPhase < 1)
            return;
        vector matrix[4];
        GetTransform(matrix);
        matrix[3] = ModelToWorld(GetMemoryPointPos("hh_pivot"));
        vector up = matrix[1];
        vector forward = matrix[2];
        float sine = Math.Sin(m_HHGrade);
        float cosine = Math.Cos(m_HHGrade);
        matrix[1] = up * cosine - forward * sine;
        matrix[2] = forward * cosine + up * sine;
        if (m_HHTracks && (!dBodyIsSet(m_HHTracks) || !m_HHTrackBlock || !dBodyIsSet(this)))
            HH_RemoveTracks();
        if (!m_HHTracks && (m_HHSurfaceRetry > 0 || !dBodyIsSet(this)))
            return;
        if (!m_HHTracks)
        {
            int flags = ECE_LOCAL | ECE_SETUP | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD;
            m_HHTrackBlock = null;
            m_HHTracks = g_Game.CreateObjectEx("HH_Tracks", matrix[3], flags);
            // Only suppress self-contact at the shared edge. Wheels still
            // collide with both the truck and the independent ramp body.
            if (m_HHTracks && dBodyIsSet(this))
            {
                m_HHTracks.SetTransform(matrix);
                if (HH_InstallSupport())
                    m_HHTrackBlock = dBodyCollisionBlock(this, m_HHTracks);
            }
            if (!m_HHTrackBlock)
            {
                HH_RemoveTracks();
                m_HHSurfaceRetry = 1.0;
            }
        }
        if (m_HHTracks)
        {
            vector drift = matrix[3] - m_HHTracks.GetPosition();
            vector turn = matrix[2] - m_HHTracks.GetDirection();
            vector roll = matrix[1] - m_HHTracks.GetDirectionUp();
            if (drift.Length() > 0.0005 || turn.Length() > 0.00005 || roll.Length() > 0.00005)
            {
                m_HHTracks.SetTransform(matrix);
                m_HHTracks.Update();
            }
            m_HHSurfaceFault = false;
        }
        else if (!m_HHSurfaceFault)
        {
            m_HHSurfaceFault = true;
            Print("[Ardenfell H800] HH_Tracks creation or self-collision filter failed. No collision support. Retrying.");
        }
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        if (!g_Game.IsServer())
        {
            // Replication can arrive before either physics body or the new owner.
            m_HHPendingSync = true;
        }
    }

    override void EEInit()
    {
        super.EEInit();
        if (!m_HHTicking)
        {
            g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(HH_Update);
            m_HHTicking = true;
        }
    }

    protected void HH_AdjustSurface(bool server)
    {
        if (server && !m_HHSettling && m_HHDown && !m_HHBusy && HH_Parked())
        {
            float oldGrade = m_HHGrade;
            if (HH_Ground() && oldGrade != m_HHGrade)
                HH_Publish();
        }
        HH_Surface();
    }

    protected bool HH_RestoreSupported()
    {
        return HH_Supported(this);
    }

    protected void HH_OnSupported()
    {
        HH_RestoreJoint();
    }

    protected void HH_Update(float dt)
    {
        if (IsPendingDeletion() || GetIsSimulationDisabled())
            return;
        if (m_HHSettling && m_HHSimulated && !m_HHRestoring && HH_RestoreSupported())
        {
            m_HHSettling = false;
            HH_OnSupported();
            if (m_HHDown)
            {
                HH_Ground();
                HH_Publish();
            }
        }
        m_HHSurfaceRetry = Math.Max(0, m_HHSurfaceRetry - dt);
        if (HH_CabOccupied())
        {
            m_HHCabGrace = 1.0;
            if (m_HHAnchored)
                HH_Anchor();
        }
        else if (m_HHCabGrace > 0)
            m_HHCabGrace = Math.Max(0, m_HHCabGrace - dt);
        if (m_HHPendingSync)
        {
            m_HHPhase = m_HHSync;
            m_HHPendingSync = false;
            HH_Apply();
            HH_RestoreJoint();
            HH_Surface();
        }
        if (m_HHDisplay)
            m_HHDisplay.Frame(this);
        m_HHTimer += dt;
        bool server = g_Game.IsServer();
        if (server && m_HHBusy && m_HHTimer >= 0.15)
        {
            m_HHHold = !HH_Parked() || !HH_Clear();
            if (!m_HHHold && m_HHDown && !HH_Ground())
            {
                // Terrain or truck attitude changed after the operator's check.
                m_HHDown = false;
                Print("[H800] Ground changed before deployment. Returning to stow.");
            }
        }
        if (m_HHBusy && !m_HHHold)
        {
            m_HHPhase = HH_Rules.Advance(m_HHPhase, m_HHDown, dt);
            if (server && HH_Rules.AtStop(m_HHPhase, m_HHDown))
            {
                m_HHBusy = false;
                HH_Publish();
            }
            HH_Apply();
        }
        if (m_HHTimer < 0.15)
        {
            if (m_HHTracks && m_HHDown && !m_HHBusy)
            {
                // Re-align on the first frame of hinge motion. Avoid new
                // physics writes or raycasts each frame for a still truck.
                vector delta = ModelToWorld(GetMemoryPointPos("hh_pivot")) - m_HHTracks.GetPosition();
                if (delta.Length() > 0.0005)
                    HH_AdjustSurface(server);
            }
            return;
        }
        float tick = m_HHTimer;
        m_HHTimer = 0;
        if (server && m_HHBusy)
            HH_Publish();
        HH_Anchor();
        HH_DisplayTick(tick);
        HH_AdjustSurface(server);
        HH_RestoreJoint();
        HH_RefreshReady();
        if (server && m_HHBound)
        {
            if (m_HHMachine && m_HHMachine.EngineIsOn())
            {
                m_HHMachine.EngineStop();
            }
            foreach (HH_Held other : m_HHMore)
            {
                if (other.machine && other.machine.EngineIsOn())
                    other.machine.EngineStop();
            }
            // Someone climbed into the secured machine on the road, or its joint is gone.
            if (m_HHTransportReady || !EngineIsOn())
                m_HHWarned = false;
            else if (!m_HHWarned)
            {
                m_HHWarned = true;
                DI_TellDriver("Load not secured", HH_LoadWarning());
            }
        }
    }

    override void EEDelete(EntityAI parent)
    {
        if (m_HHTicking)
        {
            g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(HH_Update);
            m_HHTicking = false;
        }
        HH_EndView();
        HH_RemoveTracks();
        HH_Detach();
        HH_LetGoAll();
        HH_ReleaseAnchor();
        super.EEDelete(parent);
    }

    override void OnStoreSave(ParamsWriteContext ctx)
    {
        super.OnStoreSave(ctx);
        // Newly spawned vehicles can acquire their persistent ID after binding.
        if (m_HHBound && m_HHMachine)
            m_HHMachine.GetPersistentID(m_HHId1, m_HHId2, m_HHId3, m_HHId4);
        // The older record as long as it says everything, so that a rollback can read it.
        if (m_HHMore.Count() > 0)
            ctx.Write("HH800/3");
        else
            ctx.Write("HH800/2");
        ctx.Write(m_HHDown);
        ctx.Write(m_HHLocked);
        ctx.Write(m_HHBound);
        ctx.Write(m_HHId1);
        ctx.Write(m_HHId2);
        ctx.Write(m_HHId3);
        ctx.Write(m_HHId4);
        if (m_HHBound && m_HHMachine && m_HHJoint)
        {
            HH_Seat(m_HHMachine, m_HHOffset, m_HHTurn);
            m_HHHasPose = true;
        }
        bool savedPose = m_HHBound && m_HHHasPose;
        ctx.Write(savedPose);
        if (savedPose)
        {
            ctx.Write(m_HHOffset);
            ctx.Write(m_HHTurn);
        }
        if (m_HHMore.Count() == 0)
            return;
        ctx.Write(m_HHMore.Count());
        foreach (HH_Held held : m_HHMore)
        {
            if (held.Joined())
            {
                held.machine.GetPersistentID(held.id1, held.id2, held.id3, held.id4);
                HH_Seat(held.machine, held.offset, held.turn);
                held.posed = true;
            }
            ctx.Write(held.id1);
            ctx.Write(held.id2);
            ctx.Write(held.id3);
            ctx.Write(held.id4);
            ctx.Write(held.posed);
            ctx.Write(held.offset);
            ctx.Write(held.turn);
        }
    }

    override bool OnStoreLoad(ParamsReadContext ctx, int version)
    {
        m_HHRestoring = true;
        m_HHSettling = true;
        if (!super.OnStoreLoad(ctx, version))
            return false;
        string schema;
        if (!ctx.Read(schema) || (schema != "HH800/1" && schema != "HH800/2" && schema != "HH800/3"))
            return false;
        if (!ctx.Read(m_HHDown) || !ctx.Read(m_HHLocked) || !ctx.Read(m_HHBound))
            return false;
        if (!ctx.Read(m_HHId1) || !ctx.Read(m_HHId2) || !ctx.Read(m_HHId3) || !ctx.Read(m_HHId4))
            return false;
        if (schema != "HH800/1")
        {
            if (!ctx.Read(m_HHHasPose))
                return false;
            if (m_HHHasPose && (!ctx.Read(m_HHOffset) || !ctx.Read(m_HHTurn)))
                return false;
        }
        if (schema == "HH800/3")
        {
            int count;
            if (!ctx.Read(count) || count < 0 || count > 8)
                return false;
            for (int i = 0; i < count; i++)
            {
                HH_Held held = new HH_Held;
                if (!ctx.Read(held.id1) || !ctx.Read(held.id2) || !ctx.Read(held.id3) || !ctx.Read(held.id4))
                    return false;
                if (!ctx.Read(held.posed) || !ctx.Read(held.offset) || !ctx.Read(held.turn))
                    return false;
                m_HHMore.Insert(held);
            }
        }
        return !m_HHBound || m_HHLocked;
    }

    override void AfterStoreLoad()
    {
        super.AfterStoreLoad();
        m_HHRestoring = false;
        if (g_Game.IsServer())
        {
            if (EngineIsOn())
                EngineStop();
            if (m_HHDown)
                m_HHPhase = 1;
            // Rebuild the support from the settled body's pivot and grade.
            HH_Publish();
            if (dBodyIsSet(this))
                dBodyActive(this, ActiveState.ACTIVE);
        }
    }
}

// Retain vanilla action registration, commands and completion paths. Only
// the H800 and its descendants opt into the anchor and ignition policies.
modded class ActionGetInTransport
{
    override void Start(ActionData action_data)
    {
        if (action_data.m_Target)
        {
            DIC_Carrier truck = DIC_Carrier.Cast(action_data.m_Target.GetObject());
            if (truck)
                truck.HH_BeginCabEntry();
        }
        super.Start(action_data);
    }
}

modded class ActionStartEngine
{
    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!super.ActionCondition(player, target, item))
            return false;
        if (!player || !player.GetCommand_Vehicle())
            return true;
        DIC_Carrier truck = DIC_Carrier.Cast(player.GetCommand_Vehicle().GetTransport());
        if (truck)
            return truck.HH_AllowStartAction();
        return true;
    }
}
