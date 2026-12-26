// DayZ Industrial hitch interface 1. docs/HITCH_INTERFACE.md describes the data.
// The joint uses the declared coupling types and knows no vehicle by name.

// One towing position offered by a vehicle.
class DI_HitchPoint
{
    string m_Id;
    string m_Type;
    vector m_At;
    float m_TowKg;
    float m_NoseKg;
    float m_Yaw;
    float m_Tilt;
    bool m_Brake;
    bool m_Lights;
}

// The coupler of a trailer. m_Low and m_High bound its height adjustment in
// model space; equal values mean a fixed coupler.
class DI_Coupler
{
    ref TStringArray m_Accepts = new TStringArray;
    vector m_At;
    float m_Low;
    float m_High;
    float m_Capture;
    float m_Yaw;
}

class DI_Hitch
{
    static const int VERSION = 1;

    static vector Vec(string path)
    {
        TFloatArray v = new TFloatArray;
        g_Game.ConfigGetFloatArray(path, v);
        if (v.Count() != 3)
            return vector.Zero;
        return Vector(v[0], v[1], v[2]);
    }

    static float Number(string path, float fallback)
    {
        if (!g_Game.ConfigIsExisting(path))
            return fallback;
        return g_Game.ConfigGetFloat(path);
    }

    // point[] in model metres, or the name of a memory point.
    static vector Position(EntityAI owner, string path)
    {
        if (g_Game.ConfigIsExisting(path + " memoryPoint"))
        {
            string name;
            g_Game.ConfigGetText(path + " memoryPoint", name);
            if (owner.MemoryPointExists(name))
                return owner.GetMemoryPointPos(name);
        }
        return Vec(path + " point");
    }

    protected static void Read(EntityAI vehicle, string path, array<ref DI_HitchPoint> points)
    {
        int n = g_Game.ConfigGetChildrenCount(path);
        for (int i = 0; i < n; i++)
        {
            string id;
            g_Game.ConfigGetChildName(path, i, id);
            string entry = path + " " + id;
            DI_HitchPoint p = new DI_HitchPoint;
            p.m_Id = id;
            g_Game.ConfigGetText(entry + " type", p.m_Type);
            p.m_At = Position(vehicle, entry);
            p.m_TowKg = Number(entry + " maxTowKg", 0);
            p.m_NoseKg = Number(entry + " maxNoseKg", 0);
            p.m_Yaw = Number(entry + " yawLimit", 60);
            p.m_Tilt = Number(entry + " tiltLimit", 15);
            TStringArray services = new TStringArray;
            g_Game.ConfigGetTextArray(entry + " services", services);
            p.m_Brake = services.Find("brake") >= 0;
            p.m_Lights = services.Find("lights") >= 0;
            // A hitch without a type, position or rating is not usable.
            if (p.m_Type != "" && p.m_At != vector.Zero && p.m_TowKg > 0)
                points.Insert(p);
        }
    }

    // Every towing position of a vehicle: its own DI_Hitches class, else the
    // adapter table entry of its class or nearest listed base class.
    static void Points(EntityAI vehicle, array<ref DI_HitchPoint> points)
    {
        points.Clear();
        if (!vehicle)
            return;
        string kind = vehicle.GetType();
        string own = "CfgVehicles " + kind + " DI_Hitches";
        if (g_Game.ConfigIsExisting(own))
        {
            Read(vehicle, own, points);
            return;
        }
        for (int depth = 0; depth < 16 && kind != ""; depth++)
        {
            string path = "CfgDIHitchAdapters " + kind;
            if (g_Game.ConfigIsExisting(path))
            {
                Read(vehicle, path, points);
                return;
            }
            string parent;
            if (!g_Game.ConfigGetBaseName("CfgVehicles " + kind, parent) || parent == kind)
                return;
            kind = parent;
        }
    }

    static DI_HitchPoint Find(EntityAI vehicle, string id)
    {
        array<ref DI_HitchPoint> points = new array<ref DI_HitchPoint>;
        Points(vehicle, points);
        foreach (DI_HitchPoint p : points)
        {
            if (p.m_Id == id)
                return p;
        }
        return null;
    }

    static DI_Coupler ReadCoupler(EntityAI trailer)
    {
        string path = "CfgVehicles " + trailer.GetType() + " DI_Coupler";
        if (!g_Game.ConfigIsExisting(path))
            return null;
        DI_Coupler c = new DI_Coupler;
        g_Game.ConfigGetTextArray(path + " accepts", c.m_Accepts);
        c.m_At = Position(trailer, path);
        c.m_Low = Number(path + " heightMin", c.m_At[1]);
        c.m_High = Number(path + " heightMax", c.m_At[1]);
        c.m_Capture = Number(path + " capture", 0.35);
        c.m_Yaw = Number(path + " yawLimit", 60);
        return c;
    }

    static bool Identity(EntityAI v, out int a, out int b, out int c, out int d)
    {
        a = 0;
        b = 0;
        c = 0;
        d = 0;
        if (v)
            v.GetPersistentID(a, b, c, d);
        return a || b || c || d;
    }

    // Slope of a trailer's folding ramps that puts both tips on the ground behind
    // it, whatever way the trailer leans. Tips are measured outside the wheel
    // lanes. Returns what is wrong, or "".
    static const float GRADE = 0.07;

    static string RampGrade(EntityAI trailer, Object ramps, out float grade)
    {
        float total = 0;
        float first = 0;
        for (int i = 0; i < 2; i++)
        {
            string name = "hh_left_toe";
            if (i == 1)
                name = "hh_right_toe";
            vector sample = trailer.GetMemoryPointPos(name);
            sample[0] = sample[0] * 1.68;
            vector p = trailer.ModelToWorld(sample);
            vector contact;
            vector normal;
            int component;
            if (!DayZPhysics.RaycastRV(p + "0 0.6 0", p - "0 0.6 0", contact, normal, component, null, trailer, ramps, true, false, ObjIntersectGeom))
                return "There is no solid ground within 60 cm of the ramp tips.";
            if (g_Game.GetWaterDepth(contact) > 0.03)
                return "The ramp tips would stand in water.";
            vector seen = trailer.WorldToModel(contact);
            float rise = seen[1];
            if (rise > 0.30)
                return "The ground behind is " + Cm(rise) + " too high for the ramps.";
            if (rise < -0.30)
                return "The ground behind falls away " + Cm(rise) + " below the ramps.";
            if (i == 1 && Math.AbsFloat(rise - first) > 0.12)
                return "The ground behind leans sideways. One ramp tip would hang " + Cm(rise - first) + " in the air.";
            first = rise;
            total += rise;
        }
        vector heel = trailer.GetMemoryPointPos("hh_pivot");
        vector tip = trailer.GetMemoryPointPos("hh_left_toe");
        grade = Math.Clamp(Trim(total * 0.5, heel[2] - tip[2], heel[1] - tip[1]), -GRADE, GRADE);
        return "";
    }

    // An animation moves a visible leg but not its physics shape: switch the shape
    // off while the leg is up, or it drags along the road. The shapes meant are those
    // straight above or below the point whose centre is no higher than it.
    static void Shape(EntityAI trailer, vector at, bool on, inout int layer)
    {
        Physics body = trailer.GetPhysics();
        if (!body)
            return;
        for (int i = 0; i < body.GetNumGeoms(); i++)
        {
            vector p = body.GetGeomPosition(i);
            if (p[1] > at[1] || Math.AbsFloat(p[0] - at[0]) > 0.05 || Math.AbsFloat(p[2] - at[2]) > 0.05)
                continue;
            if (layer == 0)
                layer = body.GetGeomInteractionLayer(i);
            if (on)
                body.SetGeomInteractionLayer(i, layer);
            else
                body.SetGeomInteractionLayer(i, PhxInteractionLayers.NOCOLLISION);
        }
    }

    // Ramp angle that puts a tip at this height, for a hinge above the nominal ground.
    static float Trim(float rise, float run, float drop)
    {
        float a = -rise / run;
        float s = Math.Sin(a);
        float c = Math.Cos(a);
        return a + (drop * (1.0 - c) - run * s - rise) / (run * c - drop * s);
    }

    static string Cm(float metres)
    {
        int n = Math.Round(Math.AbsFloat(metres) * 100);
        return n.ToString() + " cm";
    }

    static string Kg(float kg)
    {
        int n = Math.Round(kg);
        return n.ToString() + " kg";
    }
}

// The connection of one trailer to one towing vehicle. The trailer owns it.
// The server holds the only native joint. An observer holds a collision filter
// for the replicated pair. Neither side ever writes a transform.
class DI_HitchLink : Managed
{
    static const float DRAW_TIME = 2.0;

    protected CarScript m_Trailer;
    protected CarScript m_Tractor;
    protected ref DI_HitchPoint m_Hitch;
    protected ref DI_Coupler m_Coupler;
    protected PhysicsBallSocketJoint m_Joint;
    protected dBlock m_Filter;
    protected vector m_Eye;
    protected vector m_From;
    protected float m_Draw;
    protected float m_Limit;

    void DI_HitchLink(CarScript trailer)
    {
        m_Trailer = trailer;
        m_Coupler = DI_Hitch.ReadCoupler(trailer);
        if (m_Coupler)
            m_Eye = m_Coupler.m_At;
    }

    CarScript Tractor() { return m_Tractor; }
    DI_HitchPoint Hitch() { return m_Hitch; }
    DI_Coupler Coupler() { return m_Coupler; }
    // Coupler position after height adjustment, in trailer model space.
    vector Eye() { return m_Eye; }
    void SetEyeHeight(float y) { m_Eye[1] = y; }
    bool Drawing() { return m_Tractor && m_Draw < 1; }

    bool Joined()
    {
        if (m_Joint && m_Tractor)
            return true;
        return false;
    }

    float Gap()
    {
        if (!m_Tractor || !m_Hitch)
            return 0;
        return vector.Distance(m_Trailer.ModelToWorld(m_Eye), m_Tractor.ModelToWorld(m_Hitch.m_At));
    }

    // Degrees between the two vehicles, positive when the tractor points to
    // the right of the trailer.
    static float Fold(CarScript trailer, CarScript tractor)
    {
        vector d = trailer.WorldToModel(tractor.ModelToWorld(vector.Forward)) - trailer.WorldToModel(tractor.GetPosition());
        return Math.Atan2(d[0], d[2]) * Math.RAD2DEG;
    }

    // Nearest usable hitch to the coupler, whether or not it is close enough.
    CarScript Search(out DI_HitchPoint hitch, out vector error)
    {
        hitch = null;
        if (!m_Coupler)
            return null;
        array<Object> nearby = new array<Object>;
        array<CargoBase> proxies = new array<CargoBase>;
        vector at = m_Trailer.ModelToWorld(m_Coupler.m_At);
        g_Game.GetObjectsAtPosition3D(at, 10, nearby, proxies);
        CarScript best;
        float score = 3.0;
        array<ref DI_HitchPoint> points = new array<ref DI_HitchPoint>;
        foreach (Object obj : nearby)
        {
            CarScript car = CarScript.Cast(obj);
            if (!car || car == m_Trailer || car.IsPendingDeletion())
                continue;
            DI_Hitch.Points(car, points);
            foreach (DI_HitchPoint p : points)
            {
                if (m_Coupler.m_Accepts.Find(p.m_Type) < 0)
                    continue;
                vector d = m_Trailer.WorldToModel(car.ModelToWorld(p.m_At)) - m_Coupler.m_At;
                float flat = Math.Sqrt(d[0] * d[0] + d[2] * d[2]);
                if (flat < score)
                {
                    score = flat;
                    best = car;
                    hitch = p;
                    error = d;
                }
            }
        }
        return best;
    }

    // Empty when the pair can be coupled as it stands, else what to correct.
    string Refusal(CarScript tractor, DI_HitchPoint hitch, vector error, float grossKg, float noseKg)
    {
        if (!tractor || !hitch)
            return "No matching hitch at the coupler. Back a towing vehicle up to it.";
        if (tractor.IsRuined())
            return "The towing vehicle is wrecked.";
        if (GetVelocity(tractor).Length() > 0.10)
            return "Stop the towing vehicle first.";
        if (tractor.DI_TowAt(hitch.m_Id))
            return "That hitch already has a trailer.";
        if (error[2] > m_Coupler.m_Capture)
            return "Reverse the towing vehicle " + DI_Hitch.Cm(error[2]) + " more.";
        if (error[2] < -m_Coupler.m_Capture)
            return "Pull the towing vehicle forward " + DI_Hitch.Cm(error[2]) + ".";
        // The driver faces away from the trailer in line with it: +X is right.
        if (error[0] > m_Coupler.m_Capture)
            return "The hitch is " + DI_Hitch.Cm(error[0]) + " too far right of the coupler, seen from the trailer.";
        if (error[0] < -m_Coupler.m_Capture)
            return "The hitch is " + DI_Hitch.Cm(error[0]) + " too far left of the coupler, seen from the trailer.";
        float y = m_Coupler.m_At[1] + error[1];
        if (y > m_Coupler.m_High + 0.15)
            return "The hitch is " + DI_Hitch.Cm(y - m_Coupler.m_High) + " above the coupler's top setting.";
        if (y < m_Coupler.m_Low - 0.15)
            return "The hitch is " + DI_Hitch.Cm(m_Coupler.m_Low - y) + " below the coupler's lowest setting.";
        if (Math.AbsFloat(Fold(m_Trailer, tractor)) > Math.Min(m_Coupler.m_Yaw, hitch.m_Yaw) - 5)
            return "The towing vehicle stands at too sharp an angle.";
        if (grossKg > hitch.m_TowKg)
            return "The trailer weighs " + DI_Hitch.Kg(grossKg) + ". This hitch is rated for " + DI_Hitch.Kg(hitch.m_TowKg) + ".";
        if (hitch.m_NoseKg > 0 && noseKg > hitch.m_NoseKg)
            return "The load puts " + DI_Hitch.Kg(noseKg) + " on the hitch, rated for " + DI_Hitch.Kg(hitch.m_NoseKg) + ". Move freight back.";
        return "";
    }

    protected bool Make(vector onTractor)
    {
        if (m_Joint)
            m_Joint.Destroy();
        m_Joint = null;
        // Native joint points are measured from each body's centre of mass.
        vector a = onTractor - dBodyGetCenterOfMass(m_Tractor);
        vector b = m_Eye - dBodyGetCenterOfMass(m_Trailer);
        m_Joint = PhysicsJoint.CreateBallSocket(m_Tractor, m_Trailer, a, b, true, -1);
        if (m_Joint)
            return true;
        return false;
    }

    // Server. Joins the two bodies where they stand, then Tick() draws the
    // coupler onto the hitch over DRAW_TIME seconds.
    bool Connect(CarScript tractor, DI_HitchPoint hitch)
    {
        if (!g_Game.IsServer() || m_Tractor || !m_Coupler || !tractor || !hitch)
            return false;
        if (!dBodyIsSet(m_Trailer) || !dBodyIsSet(tractor) || !dBodyIsDynamic(m_Trailer) || !dBodyIsDynamic(tractor))
            return false;
        vector want = m_Trailer.WorldToModel(tractor.ModelToWorld(hitch.m_At));
        m_Eye = m_Coupler.m_At;
        m_Eye[1] = Math.Clamp(want[1], m_Coupler.m_Low, m_Coupler.m_High);
        m_Tractor = tractor;
        m_Hitch = hitch;
        m_From = tractor.WorldToModel(m_Trailer.ModelToWorld(m_Eye));
        m_Limit = Math.Min(m_Coupler.m_Yaw, hitch.m_Yaw);
        m_Draw = 0;
        if (!Make(m_From))
        {
            m_Tractor = null;
            m_Hitch = null;
            return false;
        }
        tractor.DI_AddTow(this);
        dBodyActive(m_Tractor, ActiveState.ACTIVE);
        dBodyActive(m_Trailer, ActiveState.ACTIVE);
        return true;
    }

    void Release()
    {
        if (m_Joint)
            m_Joint.Destroy();
        m_Joint = null;
        if (m_Filter && m_Tractor && dBodyIsSet(m_Trailer) && dBodyIsSet(m_Tractor))
            dBodyRemoveBlock(m_Trailer, m_Filter);
        m_Filter = null;
        if (m_Tractor)
            m_Tractor.DI_RemoveTow(this);
        m_Tractor = null;
        m_Hitch = null;
        m_Draw = 0;
    }

    // Server. False once the towing vehicle is gone.
    bool Tick(float dt)
    {
        if (!m_Tractor || m_Tractor.IsPendingDeletion() || !dBodyIsSet(m_Tractor) || !dBodyIsSet(m_Trailer) || !Joined())
        {
            Release();
            return false;
        }
        if (m_Draw < 1 && dBodyIsDynamic(m_Trailer) && dBodyIsDynamic(m_Tractor))
        {
            m_Draw = Math.Min(1, m_Draw + dt / DRAW_TIME);
            float s = m_Draw * m_Draw * (3 - 2 * m_Draw);
            if (!Make(m_From + (m_Hitch.m_At - m_From) * s))
            {
                Release();
                return false;
            }
        }
        Stop(dt);
        return true;
    }

    // The ball socket has no end stop. Past the lower of the two yaw limits,
    // push both vehicles apart with one equal and opposite torque.
    protected void Stop(float dt)
    {
        float fold = Fold(m_Trailer, m_Tractor);
        float over = Math.AbsFloat(fold) - m_Limit;
        if (over <= 0 || !dBodyIsDynamic(m_Trailer))
            return;
        vector up = m_Trailer.GetDirectionUp();
        float way = 1;
        if (fold < 0)
            way = -1;
        float rate = vector.Dot(dBodyGetAngularVelocity(m_Tractor) - dBodyGetAngularVelocity(m_Trailer), up) * way;
        float push = Math.Clamp(over * 30000 + rate * 60000, 0, 400000) * Math.Min(dt, 0.05);
        dBodyApplyTorqueImpulse(m_Trailer, up * (push * way));
        dBodyApplyTorqueImpulse(m_Tractor, up * (-push * way));
    }

    // Observer. Suppress contact between the replicated pair; their two
    // interpolated poses can overlap at the drawbar.
    void Observe(CarScript tractor)
    {
        if (tractor && (tractor.IsPendingDeletion() || !dBodyIsSet(tractor)))
            tractor = null;
        if (tractor == m_Tractor && (!tractor || m_Filter))
            return;
        Release();
        if (!tractor || !dBodyIsSet(m_Trailer))
            return;
        m_Filter = dBodyCollisionBlock(m_Trailer, tractor);
        if (!m_Filter)
            return;
        m_Tractor = tractor;
        // The server seats the coupler. An observer has nothing to wait for.
        m_Draw = 1;
        tractor.DI_AddTow(this);
    }

    // Observer. Hitch position on the shown towing vehicle: the server does not
    // send its name, and the nearest matching one is it.
    vector ShownHitch()
    {
        if (!m_Tractor || !m_Coupler)
            return vector.Zero;
        array<ref DI_HitchPoint> points = new array<ref DI_HitchPoint>;
        DI_Hitch.Points(m_Tractor, points);
        vector best = vector.Zero;
        float score = 1000;
        foreach (DI_HitchPoint p : points)
        {
            if (m_Coupler.m_Accepts.Find(p.m_Type) < 0)
                continue;
            vector d = m_Trailer.WorldToModel(m_Tractor.ModelToWorld(p.m_At)) - m_Coupler.m_At;
            if (d.Length() < score)
            {
                score = d.Length();
                best = p.m_At;
            }
        }
        return best;
    }

    // The trailer decides. A towing vehicle will not start while this is false.
    string NotReady()
    {
        if (!m_Trailer)
            return "";
        return m_Trailer.DI_TowRefusal();
    }

    // What its driver should know, although nothing stops the vehicle.
    string Warning()
    {
        if (!m_Trailer)
            return "";
        return m_Trailer.DI_TowWarning();
    }
}

modded class CarScript
{
    // Weak references: each link belongs to its trailer.
    protected ref array<DI_HitchLink> m_DITows;

    void DI_AddTow(DI_HitchLink link)
    {
        if (!m_DITows)
            m_DITows = new array<DI_HitchLink>;
        if (m_DITows.Find(link) < 0)
            m_DITows.Insert(link);
    }

    void DI_RemoveTow(DI_HitchLink link)
    {
        if (m_DITows)
            m_DITows.RemoveItem(link);
    }

    // The trailer link at one hitch of this vehicle, or null.
    DI_HitchLink DI_TowAt(string id)
    {
        if (!m_DITows)
            return null;
        foreach (DI_HitchLink link : m_DITows)
        {
            if (link && link.Hitch() && link.Hitch().m_Id == id)
                return link;
        }
        return null;
    }

    // Overridden by a trailer: why it cannot be moved now, or "". For what blocks the wheels
    // or the ground, such as lowered ramps. A loose load is a warning, never a refusal.
    string DI_TowRefusal() { return ""; }

    // Overridden by a trailer: what is not secured on it, or "". The towing vehicle starts all the same.
    string DI_TowWarning() { return ""; }

    // Server: tell whoever sits at the wheel.
    void DI_TellDriver(string title, string text)
    {
        PlayerBase driver = PlayerBase.Cast(CrewMember(0));
        if (g_Game.IsServer() && driver && text != "")
            NotificationSystem.SendNotificationToPlayerExtended(driver, 7, title, text);
    }

    override bool OnBeforeEngineStart()
    {
        if (!super.OnBeforeEngineStart())
            return false;
        if (!m_DITows)
            return true;
        foreach (DI_HitchLink link : m_DITows)
        {
            if (!link)
                continue;
            string reason = link.NotReady();
            if (reason != "")
            {
                DI_TellDriver("Trailer", reason);
                return false;
            }
            DI_TellDriver("Trailer: load not secured", link.Warning());
        }
        return true;
    }
}
