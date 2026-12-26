// Everything with a driver that lifts freight: hydraulics, carriage, fuel from a gas cylinder,
// sounds and saving. The names HF_ are kept from the forklift this came from, for saves and packs.
class DIC_Lifter : CarScript
{
    // Physical state in metres and degrees. Positive tilt means forward.
    protected float m_HFHeight;
    protected float m_HFTilt;
    protected float m_HFLiftDemand;
    protected float m_HFTiltDemand;
    protected float m_HFPublishTime;
    protected float m_HFCoupleTime;
    protected bool m_HFCoupleHeld;
    protected string m_HFNotice;
    protected float m_HFNoticeTime;
    protected float m_HFFuelTime;
    protected float m_HFUsed;
    protected HF_LoadBase m_HFMoving;
    protected int m_HFMovingAt;
    protected float m_HFSteering;
    protected float m_HFVisualHeight;
    protected float m_HFVisualTilt;
    protected bool m_HFReceived;
    protected bool m_HFTicking;
    protected bool m_HFReverseActive;
    protected float m_HFClearTime;
    protected float m_HFCheckLift;
    protected float m_HFCheckPitch;
    protected bool m_HFPathOpen;
    protected HF_LoadBase m_HFCheckLoad;
    protected ref array<Object> m_HFExcluded = new array<Object>;
    protected ref EffectSound m_HFPumpLoop;
    protected ref EffectSound m_HFReverseLoop;

    void DIC_Lifter()
    {
        RegisterNetSyncVariableBool("m_HFReverseActive");
        RegisterNetSyncVariableFloat("m_HFHeight", 0, 3.48, 3);
        RegisterNetSyncVariableFloat("m_HFTilt", -6, 6, 2);
        RegisterNetSyncVariableFloat("m_HFLiftDemand", -1, 1, 1);
        RegisterNetSyncVariableFloat("m_HFTiltDemand", -1, 1, 1);
        m_EngineStartOK = "offroad_engine_start_SoundSet";
        m_EngineStartBattery = "offroad_engine_failed_start_battery_SoundSet";
        m_EngineStartPlug = "offroad_engine_failed_start_sparkplugs_SoundSet";
        m_EngineStartFuel = "offroad_engine_failed_start_fuel_SoundSet";
        m_EngineStop = "offroad_engine_stop_SoundSet";
        m_EngineStopFuel = "offroad_engine_stop_fuel_SoundSet";
        m_CarSeatShiftInSound = "Offroad_SeatShiftIn_SoundSet";
        m_CarSeatShiftOutSound = "Offroad_SeatShiftOut_SoundSet";
        m_LightsComponent.RegisterLight("Front", new VehicleLightData(new OffroadHatchbackLightProfileFront()));
        m_LightsComponent.RegisterLight("Rear", new VehicleLightData(new OffroadHatchbackLightProfileRear()));
        m_HornComponent.RegisterSound(VehicleHornMode.SHORT, "Offroad_Horn_Short_SoundSet");
        m_HornComponent.RegisterSound(VehicleHornMode.LONG, "Offroad_Horn_SoundSet");
        SetEnginePos("0 0.695 -0.47");
    }

    override int GetAnimInstance()
    {
        return VehicleAnimInstances.HATCHBACK;
    }

    override int GetSeatAnimationType(int posIdx)
    {
        return DayZPlayerConstants.VEHICLESEAT_DRIVER;
    }

    override int GetCrewIndex(string selection)
    {
        if (selection == "seat_driver")
            return 0;
        return -1;
    }

    override float GetTransportCameraDistance()
    {
        return 4.1;
    }

    override bool CrewCanGetThrough(int posIdx)
    {
        return posIdx == 0;
    }

    override bool CanReachSeatFromSeat(int currentSeat, int nextSeat)
    {
        return false;
    }

    override bool CanReachDoorsFromSeat(string pDoorsSelection, int pCurrentSeat)
    {
        return false;
    }

    override bool IsVitalGlowPlug()
    {
        return false;
    }

    override bool IsVitalRadiator()
    {
        return false;
    }

    override bool IsVitalEngineBelt()
    {
        return false;
    }

    override bool NeedElectricitySourceDevice()
    {
        return true;
    }

    override EntityAI GetElectricitySourceDevice()
    {
        return GetInventory().FindAttachment(CarBattery.SLOT_ID);
    }

    override string GetElectricitySourceDeviceType()
    {
        return "CarBattery";
    }

    override bool DIC_GuardsExit() { return true; }

    // DayZ measures from the feet to the cap, and the caps of trucks and machines sit high.
    override float GetActionDistanceFuel()
    {
        return 2.0;
    }

    // The cylinder is the source of fuel. Keep the virtual native tank
    // supplied for CarScript's simulation. Never offer the gasoline action.
    override string GetActionCompNameFuel()
    {
        return "hf_no_gasoline_filler";
    }

    override void FillScript(ETransportFluid fluidType, float amount)
    {
        if (fluidType != ETransportFluid.FUEL)
            super.FillScript(fluidType, amount);
    }

    protected DIC_GasCylinder HF_Bottle()
    {
        return DIC_GasCylinder.Cast(FindAttachmentBySlotName("HF_Propane"));
    }

    // With NetworkMoveStrategy.PHYSICS, ActionStartEngine calls EngineStart()
    // on the driver's client and C++ runs OnBeforeEngineStart there too.
    // Exact zone health exists only on the server, so this check must use
    // the replicated health level or a real driver is always refused.
    protected bool HF_RegulatorWorks()
    {
        return GetHealthLevel("FuelTank") < GameConstants.STATE_RUINED;
    }

    protected bool HF_HasGas()
    {
        DIC_GasCylinder bottle = HF_Bottle();
        return bottle && !bottle.IsRuined() && bottle.GetQuantity() > 0 && HF_RegulatorWorks();
    }

    override float GetFluidFractionScript(ETransportFluid fluidType)
    {
        if (fluidType != ETransportFluid.FUEL)
            return super.GetFluidFractionScript(fluidType);
        if (!HF_HasGas())
            return 0;
        DIC_GasCylinder bottle = HF_Bottle();
        return Math.Clamp(bottle.GetQuantity() / bottle.GetQuantityMax(), 0, 1);
    }

    override int CheckOperationalRequirements()
    {
        int state = super.CheckOperationalRequirements();
        // The native gasoline snapshot can lag an exchange on a sleeping
        // vehicle. Keep all other vanilla failure flags, including battery.
        if (HF_HasGas())
            state &= ~ECarOperationalState.NO_FUEL;
        else
            state |= ECarOperationalState.NO_FUEL;
        return state;
    }

    override bool OnBeforeEngineStart()
    {
        if (g_Game.IsServer() && HF_HasGas())
            HF_UpdateNativeFuel();
        return super.OnBeforeEngineStart();
    }

    protected void HF_UpdateNativeFuel()
    {
        if (!g_Game.IsServer())
            return;
        // Only keep the native engine supplied while the propane circuit
        // is usable. Chasing fractional differences against an old native
        // snapshot can queue multiple drains before the next physics step.
        float fraction = GetFluidFraction(CarFluid.FUEL);
        if (!HF_HasGas())
        {
            if (EngineIsOn())
                EngineStop();
            if (fraction > 0)
                LeakAll(CarFluid.FUEL);
        }
        else if (fraction < 0.5)
            Fill(CarFluid.FUEL, GetFluidCapacity(CarFluid.FUEL) * (1 - fraction));
    }

    protected void HF_Debit()
    {
        DIC_GasCylinder bottle = HF_Bottle();
        if (bottle && m_HFUsed > 0)
            bottle.HF_Consume(m_HFUsed);
        m_HFUsed = 0;
        m_HFFuelTime = 0;
    }

    protected void HF_FuelTick(float dt)
    {
        if (EngineIsOn())
        {
            m_HFFuelTime += dt;
            if (!HF_HasGas())
            {
                HF_UpdateNativeFuel();
                return;
            }
            bool pumping = m_HFLiftDemand != 0 || m_HFTiltDemand != 0;
            m_HFUsed += dt * HF_Mechanics.Consumption(EngineGetRPM(), pumping, GetHealth01("FuelTank", "Health"));
            if (m_HFFuelTime >= 0.5 || m_HFUsed >= HF_Bottle().GetQuantity())
            {
                HF_Debit();
                HF_UpdateNativeFuel();
            }
        }
        else if (m_HFUsed > 0)
        {
            HF_Debit();
            HF_UpdateNativeFuel();
        }
    }

    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item, slot_name);
        HF_StackPhases();
        if (g_Game.IsServer() && slot_name == "HF_Propane")
        {
            m_HFUsed = 0;
            HF_UpdateNativeFuel();
            Synchronize();
        }
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item, slot_name);
        HF_StackPhases();
        if (g_Game.IsServer() && slot_name == "HF_Propane")
        {
            DIC_GasCylinder bottle = DIC_GasCylinder.Cast(item);
            if (bottle && m_HFUsed > 0)
                bottle.HF_Consume(m_HFUsed);
            m_HFUsed = 0;
            if (EngineIsOn())
                EngineStop();
            LeakAll(CarFluid.FUEL);
            Synchronize();
        }
    }

    override void EEOnCECreate()
    {
        // Base behaviour would add a random amount of gasoline.
        HF_UpdateNativeFuel();
    }

    static bool HF_IsCarriage(int slotId)
    {
        return slotId == InventorySlots.GetSlotIdFromString("HF_Load") || slotId == InventorySlots.GetSlotIdFromString("HF_Load_2") || slotId == InventorySlots.GetSlotIdFromString("HF_Load_3");
    }

    override bool CanDisplayAttachmentSlot(int slot_id)
    {
        if (HF_IsCarriage(slot_id))
            return false;
        return super.CanDisplayAttachmentSlot(slot_id);
    }

    bool HF_IsTransferring(EntityAI item)
    {
        return g_Game.IsServer() && m_HFMoving && m_HFMoving == item;
    }

    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        if (HF_IsCarriage(slotId) && !HF_IsTransferring(attachment))
            return false;
        if (EngineIsOn() && DIC_GasCylinder.Cast(attachment))
            return false;
        return super.CanReceiveAttachment(attachment, slotId);
    }

    override bool CanReleaseAttachment(EntityAI attachment)
    {
        if (HF_LoadBase.Cast(attachment) && !HF_IsTransferring(attachment))
            return false;
        if (EngineIsOn() && (DIC_GasCylinder.Cast(attachment) || CarBattery.Cast(attachment) || SparkPlug.Cast(attachment)))
            return false;
        return super.CanReleaseAttachment(attachment);
    }

    // One load from one place to another. A move takes no time: if one still seems to be running
    // from an earlier moment, a script error (any mod's) cut it short, and must not block the next.
    bool HF_MoveFreight(HF_LoadBase load, InventoryLocation src, InventoryLocation dst)
    {
        if (!g_Game.IsServer() || !load || !dst.IsValid())
            return false;
        int now = g_Game.GetTime();
        if (m_HFMoving && m_HFMovingAt == now)
            return false;
        if (m_HFMoving)
            Print("[DI freight] " + GetType() + ": an earlier transfer of " + m_HFMoving + " was cut short by a script error, continuing");
        bool moved = false;
        m_HFMoving = load;
        m_HFMovingAt = now;
        HF_LoadBase.m_HFTransfer = load;
        bool allowed = GameInventory.LocationCanMoveEntity(src, dst);
        // Something thin on the floor: a little higher will do, the load settles by itself.
        for (int i = 0; i < 3 && !allowed && dst.GetType() == InventoryLocationType.GROUND; i++)
        {
            float turn[4];
            dst.GetDir(turn);
            dst.SetGroundEx(load, dst.GetPos() + "0 0.03 0", turn);
            allowed = GameInventory.LocationCanMoveEntity(src, dst);
        }
        if (allowed)
            moved = ServerTakeToDst(src, dst);
        HF_LoadBase.m_HFTransfer = null;
        m_HFMoving = null;
        if (moved)
        {
            Synchronize();
            SetSynchDirty();
        }
        return moved;
    }

    protected void HF_Fit(string typeName, string slot)
    {
        if (!FindAttachmentBySlotName(slot))
            GetInventory().CreateAttachmentEx(typeName, InventorySlots.GetSlotIdFromString(slot));
    }

    // Preserve vanilla vehicle networking. Supply the opposite steering demand
    // because the simulation's steering hubs are behind the centre of mass.
    override void OnInput(float dt)
    {
        super.OnInput(dt);
        PlayerBase driver = PlayerBase.Cast(CrewDriver());
        if (!driver || !driver.IsControllingVehicle())
            return;
        if (!g_Game.IsServer() && driver != g_Game.GetPlayer())
            return;
        UAInterface controls = driver.GetInputInterface();
        if (!controls)
            return;
        float left = controls.SyncedValue("UACarLeft");
        float right = controls.SyncedValue("UACarRight");
        float limit = Math.Clamp(1.20 - GetVelocity(this).Length() * 3.6 * 0.052, 0.4, 1);
        float wanted = Math.Clamp(left - right, -1, 1) * limit;
        float slew = HF_Mechanics.StepSeconds(dt) * 1.95;
        m_HFSteering += Math.Clamp(wanted - m_HFSteering, -slew, slew);
        SetSteering(m_HFSteering);
    }

    // Raise each carried upper load's bone by the loads below it. Runs on
    // the server and every client from the synchronized attachments.
    void HF_StackPhases()
    {
        float below = 0;
        for (int level = 0; level < HF_Mechanics.MaxStack(); level++)
        {
            HF_LoadBase load = HF_LoadBase.Cast(FindAttachmentBySlotName(HF_Freight.CarriedSlot(level)));
            int number = level + 1;
            if (level > 0)
                SetAnimationPhase("hf_stack_" + number.ToString(), Math.Clamp(below / HF_Mechanics.StackReach(), 0, 1));
            while (load)
            {
                below += load.HF_Height();
                load = HF_LoadBase.Cast(load.FindAttachmentBySlotName("HF_Stack"));
            }
        }
    }

    protected void HF_Apply(float height, float tilt)
    {
        // Each model animation needs its own source. Duplicate sources in a
        // raw model cause DayZ to write later phases to the wrong bones.
        SetAnimationPhase("hf_tilt", 0.5 + tilt / 12.0);
        SetAnimationPhase("hf_ram", 0.5 + tilt / 12.0);
        // One shared phase. The model's offsets give the head half the travel.
        float phase = Math.Clamp(height / HF_Mechanics.Travel(), 0, 1);
        SetAnimationPhase("hf_lift", phase);
        SetAnimationPhase("hf_chain", phase);
        SetAnimationPhase("hf_pump", 0.5 + m_HFLiftDemand * 0.5);
        SetAnimationPhase("hf_pitch", 0.5 - m_HFTiltDemand * 0.5);
        HF_StackPhases();
    }

    protected void HF_Publish()
    {
        HF_Apply(m_HFHeight, m_HFTilt);
        SetSynchDirty();
        m_HFPublishTime = 0;
    }

    protected void HF_StopValves()
    {
        m_HFClearTime = 0;
        if (m_HFLiftDemand != 0 || m_HFTiltDemand != 0)
        {
            m_HFLiftDemand = 0;
            m_HFTiltDemand = 0;
            HF_Publish();
        }
    }

    // A carried proxy is not a rigid pushing surface, and the moving mast has
    // no collider. Query their approaching volumes before admitting hydraulic
    // movement, including on reversal. The duplex crown reaches 4.0 m and the
    // backrest 4.54 m, so the mast is checked even without a load.
    protected bool HF_CheckTravel(float dt, float up, float pitch, bool level, float liftAxis, float tiltAxis)
    {
        m_HFClearTime -= dt;
        if (liftAxis == 0 && tiltAxis == 0)
        {
            m_HFClearTime = 0;
            return true;
        }
        HF_LoadBase load = HF_LoadBase.Cast(FindAttachmentBySlotName("HF_Load"));
        bool rising = liftAxis > 0 || tiltAxis != 0;
        if (!load && !rising)
        {
            m_HFClearTime = 0;
            return true;
        }
        if (m_HFCheckLoad == load && m_HFClearTime > 0 && m_HFCheckLift == liftAxis && m_HFCheckPitch == tiltAxis)
            return m_HFPathOpen;

        m_HFCheckLoad = load;
        m_HFCheckLift = liftAxis;
        m_HFCheckPitch = tiltAxis;
        m_HFClearTime = 0.095;
        float lookLift = HF_Mechanics.Lift(m_HFHeight, m_HFTilt, up, 0.1);
        float lookTilt = HF_Mechanics.Tilt(m_HFTilt, lookLift, pitch, level, 0.1);
        vector pose[4];
        GetTransform(pose);
        vector vertical = pose[1];
        vector nose = pose[2];
        float cosine = Math.Cos(lookTilt * Math.DEG2RAD);
        float sine = Math.Sin(lookTilt * Math.DEG2RAD);
        pose[1] = vertical * cosine + nose * sine;
        pose[2] = nose * cosine - vertical * sine;
        m_HFExcluded.Clear();
        m_HFExcluded.Insert(this);
        HF_LoadBase member = load;
        while (member)
        {
            m_HFExcluded.Insert(member);
            member = HF_Freight.Above(member);
        }
        // Lowering over a stack or cargo bay that the load is lined up with:
        // let the base come down onto that surface, then stop it there.
        if (liftAxis < 0)
        {
            vector side;
            vector carriageUp;
            vector forward;
            HF_Freight.Axes(this, lookTilt, side, carriageUp, forward);
            float above;
            EntityAI landing = HF_Freight.Landing(HF_Freight.Anchor(this, lookLift, lookTilt), side, forward, above);
            if (landing && above < HF_Mechanics.Seat())
            {
                m_HFExcluded.Clear();
                m_HFPathOpen = false;
                return false;
            }
            HF_LoadBase below = HF_LoadBase.Cast(landing);
            if (below)
            {
                HF_LoadBase lowest = HF_Freight.Bottom(below);
                array<HF_LoadBase> under = new array<HF_LoadBase>;
                HF_Freight.Chain(lowest, under);
                foreach (HF_LoadBase piece : under)
                    m_HFExcluded.Insert(piece);
                landing = lowest.GetHierarchyParent();
            }
            if (landing)
                m_HFExcluded.Insert(landing);
        }
        vector angles = Math3D.MatrixToAngles(pose);
        m_HFPathOpen = true;
        if (load)
        {
            // Allow the bottom runners to be on a floor during the initial lift.
            float top = HF_Freight.StackHeight(load) + 0.015;
            float bottom = 0.07;
            vector centre = HF_Freight.Anchor(this, lookLift, lookTilt) + pose[1] * ((top + bottom) * 0.5);
            m_HFPathOpen = !g_Game.IsBoxCollidingGeometry(centre, angles, Vector(1.12, top - bottom, 1.05), ObjIntersectFire, ObjIntersectGeom, m_HFExcluded);
        }
        if (m_HFPathOpen && rising)
        {
            // Top 12 cm of the backrest (carriage, full lift) and of the inner
            // rail crown (head, half lift), from the Generation 2 model.
            vector backrest = ModelToWorld(Vector(0, HF_Mechanics.MastY(1.0045, 1.287, lookLift, lookTilt), HF_Mechanics.MastZ(1.0045, 1.287, lookLift, lookTilt)));
            vector crown = ModelToWorld(Vector(0, HF_Mechanics.MastY(2.2, 1.151, lookLift * 0.5, lookTilt), HF_Mechanics.MastZ(2.2, 1.151, lookLift * 0.5, lookTilt)));
            m_HFPathOpen = !g_Game.IsBoxCollidingGeometry(backrest, angles, Vector(1.01, 0.12, 0.12), ObjIntersectFire, ObjIntersectGeom, m_HFExcluded);
            if (m_HFPathOpen)
                m_HFPathOpen = !g_Game.IsBoxCollidingGeometry(crown, angles, Vector(0.86, 0.12, 0.16), ObjIntersectFire, ObjIntersectGeom, m_HFExcluded);
        }
        m_HFExcluded.Clear();
        return m_HFPathOpen;
    }

    protected void HF_Hydraulics(float dt, float up, float pitch, bool level)
    {
        float lift = HF_Mechanics.Lift(m_HFHeight, m_HFTilt, up, dt);
        float tilt = HF_Mechanics.Tilt(m_HFTilt, lift, pitch, level, dt);
        float liftAxis = HF_Mechanics.Axis(lift > m_HFHeight, lift < m_HFHeight);
        float tiltAxis = HF_Mechanics.Axis(tilt > m_HFTilt, tilt < m_HFTilt);
        if (!HF_CheckTravel(dt, up, pitch, level, liftAxis, tiltAxis))
        {
            lift = m_HFHeight;
            tilt = m_HFTilt;
            liftAxis = 0;
            tiltAxis = 0;
        }
        bool changed = liftAxis != m_HFLiftDemand || tiltAxis != m_HFTiltDemand;
        m_HFLiftDemand = liftAxis;
        m_HFTiltDemand = tiltAxis;
        m_HFHeight = lift;
        m_HFTilt = tilt;
        m_HFPublishTime += dt;
        if (changed || ((liftAxis != 0 || tiltAxis != 0) && m_HFPublishTime >= 0.09))
            HF_Publish();
    }

    protected void HF_Controls(PlayerBase driver, float dt)
    {
        UAInterface controls = driver.GetInputInterface();
        if (!controls)
        {
            if (g_Game.IsServer())
                HF_StopValves();
            return;
        }
        // Read the same actions on the driver client to prime DayZ's synced stream.
        bool up = controls.SyncedValue("UAHFUp") > 0.5;
        bool down = controls.SyncedValue("UAHFDown") > 0.5;
        bool forward = controls.SyncedValue("UAHFForward") > 0.5;
        bool back = controls.SyncedValue("UAHFBack") > 0.5;
        bool couple = controls.SyncedValue("UAHFCouple") > 0.5;
        if (!g_Game.IsServer())
            return;

        bool request = couple && !m_HFCoupleHeld && m_HFCoupleTime <= 0;
        m_HFCoupleHeld = couple;
        if (request)
            m_HFCoupleTime = 0.65;
        if (!EngineIsOn() || !HF_HasGas() || IsDamageDestroyed() || GetHealth01("Mast", "Health") <= 0)
        {
            HF_StopValves();
            if (request)
                HF_Notify(driver, "Start the engine. Check the propane and the lift circuit.");
            return;
        }
        HF_Hydraulics(dt, HF_Mechanics.Axis(up, down), HF_Mechanics.Axis(forward, back), forward && back);
        if (request)
        {
            string message = "Release the hydraulic levers first.";
            if (m_HFLiftDemand == 0 && m_HFTiltDemand == 0)
                message = HF_Freight.Transfer(this, m_HFHeight, m_HFTilt);
            HF_Notify(driver, message);
        }
    }

    string DI_AssistFreight(string message, float height, float tilt)
    {
        if (message.IndexOf("Freight ") == 0 || m_HFLiftDemand != 0 || m_HFTiltDemand != 0)
            return message;
        return DI_FreightHelp.Try(this, height, tilt, message);
    }

    // The same advice is not repeated while it is still on screen.
    protected void HF_Notify(PlayerBase driver, string message)
    {
        // Every answer to the freight key passes here on the server.
        if (g_Game.IsServer() && EngineIsOn() && HF_HasGas() && GetHealth01("Mast", "Health") > 0)
            message = DI_AssistFreight(message, m_HFHeight, m_HFTilt);
        if (message == m_HFNotice && m_HFNoticeTime > 0)
            return;
        m_HFNotice = message;
        m_HFNoticeTime = 3.5;
        NotificationSystem.SendNotificationToPlayerExtended(driver, 3, "DayZ Forklift", message);
    }

    override void EEInit()
    {
        super.EEInit();
        if (!m_HFTicking)
        {
            g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Insert(HF_GameplayTick);
            m_HFTicking = true;
        }
    }

    // Transport.OnUpdate did not run on the unoccupied Linux server, even
    // during simulation. Use the mission's gameplay update once per frame.
    // This also keeps one-shot inventory moves outside replayed physics.
    protected void HF_GameplayTick(float dt)
    {
        if (IsPendingDeletion() || GetIsSimulationDisabled())
            return;
        bool server = g_Game.IsServer();
        PlayerBase driver = PlayerBase.Cast(CrewDriver());
        bool active = driver && driver.IsAlive() && driver.IsControllingVehicle() && !driver.IsUnconscious();
        if (server)
        {
            m_HFCoupleTime = Math.Max(0, m_HFCoupleTime - dt);
            m_HFNoticeTime = Math.Max(0, m_HFNoticeTime - dt);
            if (active && g_Game.IsMultiplayer() && !driver.GetIdentity())
                active = false;
            if (!active)
            {
                HF_StopValves();
                m_HFCoupleHeld = true;
                if (EngineIsOn())
                    EngineStop();
            }
            HF_FuelTick(dt);
            // Remote observers cannot rely on the native owner's engine state.
            bool reverse = EngineIsOn() && GearboxGetMode() == CarAutomaticGearboxMode.R;
            if (m_HFReverseActive != reverse)
            {
                m_HFReverseActive = reverse;
                SetSynchDirty();
            }
        }
        if (active && (server || driver == g_Game.GetPlayer()))
            HF_Controls(driver, dt);
        if (!g_Game.IsHeadlessOrDedicatedServer())
            HF_ClientUpdate(dt);
    }

    override void OnDriverExit(Human player)
    {
        super.OnDriverExit(player);
        m_HFSteering = 0;
        if (g_Game.IsServer())
        {
            m_HFCoupleHeld = true;
            HF_StopValves();
            if (EngineIsOn())
                EngineStop();
            SetBrakesActivateWithoutDriver(true);
            Synchronize();
        }
    }

    override void OnEngineStop()
    {
        super.OnEngineStop();
        if (g_Game.IsServer())
        {
            HF_StopValves();
            HF_Debit();
        }
    }

    override void OnVariablesSynchronized()
    {
        super.OnVariablesSynchronized();
        if (!m_HFReceived)
        {
            // A late join starts at the current pose, with no sweep from zero.
            m_HFVisualHeight = m_HFHeight;
            m_HFVisualTilt = m_HFTilt;
            m_HFReceived = true;
        }
        HF_Apply(m_HFVisualHeight, m_HFVisualTilt);
    }

    protected void HF_ClientUpdate(float dt)
    {
        if (m_HFVisualHeight != m_HFHeight || m_HFVisualTilt != m_HFTilt)
        {
            float t = Math.Clamp(dt * 14.0, 0, 1);
            m_HFVisualHeight = Math.Lerp(m_HFVisualHeight, m_HFHeight, t);
            m_HFVisualTilt = Math.Lerp(m_HFVisualTilt, m_HFTilt, t);
            if (Math.AbsFloat(m_HFVisualHeight - m_HFHeight) < 0.0005)
                m_HFVisualHeight = m_HFHeight;
            if (Math.AbsFloat(m_HFVisualTilt - m_HFTilt) < 0.005)
                m_HFVisualTilt = m_HFTilt;
            HF_Apply(m_HFVisualHeight, m_HFVisualTilt);
        }
        bool pumping = m_HFLiftDemand != 0 || m_HFTiltDemand != 0;
        bool reversing = m_HFReverseActive;
        if (pumping && !m_HFPumpLoop)
        {
            m_HFPumpLoop = SEffectManager.PlaySoundOnObject("HF_Hydraulic_SoundSet", this, 0.06, 0.12, true);
            if (m_HFPumpLoop)
                m_HFPumpLoop.SetAutodestroy(true);
        }
        if (!pumping && m_HFPumpLoop)
        {
            m_HFPumpLoop.SoundStop();
            m_HFPumpLoop = null;
        }
        if (reversing && !m_HFReverseLoop)
        {
            m_HFReverseLoop = SEffectManager.PlaySoundOnObject("HF_Reverse_SoundSet", this, 0.01, 0.05, true);
            if (m_HFReverseLoop)
                m_HFReverseLoop.SetAutodestroy(true);
        }
        if (!reversing && m_HFReverseLoop)
        {
            m_HFReverseLoop.SoundStop();
            m_HFReverseLoop = null;
        }
    }

    override void EEDelete(EntityAI parent)
    {
        if (m_HFTicking && g_Game)
        {
            g_Game.GetUpdateQueue(CALL_CATEGORY_GAMEPLAY).Remove(HF_GameplayTick);
            m_HFTicking = false;
        }
        if (m_HFPumpLoop)
            m_HFPumpLoop.SoundStop();
        if (m_HFReverseLoop)
            m_HFReverseLoop.SoundStop();
        super.EEDelete(parent);
    }

    override void OnStoreSave(ParamsWriteContext ctx)
    {
        super.OnStoreSave(ctx);
        ctx.Write("HF25/v1");
        ctx.Write(m_HFHeight);
        ctx.Write(m_HFTilt);
    }

    override bool OnStoreLoad(ParamsReadContext ctx, int version)
    {
        if (!super.OnStoreLoad(ctx, version))
            return false;
        string schema;
        float height;
        float tilt;
        if (!ctx.Read(schema) || schema != "HF25/v1")
            return false;
        if (!ctx.Read(height) || !ctx.Read(tilt))
            return false;
        // Saved metres stay valid across the stroke change: 1.48 m remains 1.48 m.
        m_HFHeight = Math.Clamp(height, 0, HF_Mechanics.Travel());
        m_HFTilt = HF_Mechanics.Tilt(tilt, m_HFHeight, 0, false, 0);
        return true;
    }

    override void AfterStoreLoad()
    {
        super.AfterStoreLoad();
        if (g_Game.IsServer())
        {
            if (EngineIsOn())
                EngineStop();
            HF_UpdateNativeFuel();
            HF_Publish();
            Synchronize();
            // A stack saved nested on the forks by 0.2.x: spread it once the
            // world has finished loading, so its upper loads are drawn.
            g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(HF_SpreadCarried, 2000, false);
        }
    }

    void HF_SpreadCarried()
    {
        HF_LoadBase load = HF_LoadBase.Cast(FindAttachmentBySlotName("HF_Load"));
        if (load && load.FindAttachmentBySlotName("HF_Stack"))
            HF_Freight.Spread(this, this, 0);
    }
}
