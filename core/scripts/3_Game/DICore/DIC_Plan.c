// Where machines may stand on a deck. Numbers only: no entities, so it can be tested on its own
// and gives the server, the prompts and the driver's advice the same answer.

// One machine as it stands, in the deck's frame.
class DIC_Stand
{
    ref DIC_Machine m_Machine;
    string m_Name;
    float m_Mass;
    vector m_At;
    // Angle to the deck in degrees, -180 to 180.
    float m_Turn;
    // Angle between both floors in degrees.
    float m_Tilt;
    // Front end with the tools it wears.
    float m_Ahead;

    void DIC_Stand(DIC_Machine machine, string name, float mass, vector at, float turn, float tilt)
    {
        m_Machine = machine;
        m_Name = name;
        m_Mass = mass;
        m_At = at;
        m_Turn = turn;
        m_Tilt = tilt;
        m_Ahead = machine.m_Front;
    }

    bool Backwards()
    {
        return Math.AbsFloat(m_Turn) > 90;
    }

    float Rear()
    {
        if (Backwards())
            return m_At[2] - m_Ahead;
        return m_At[2] + m_Machine.m_Rear;
    }

    float Front()
    {
        if (Backwards())
            return m_At[2] - m_Machine.m_Rear;
        return m_At[2] + m_Ahead;
    }
}

class DIC_Plan
{
    static const float HEIGHT = 0.13;
    static const float TILT = 3;
    // Metres off centre a machine may always stand, even one as wide as the deck: nobody can
    // steer it truer than that, and its tyres then pass the edge by less than their own width.
    static const float ASIDE = 0.15;

    static string Cm(float metres)
    {
        int cm = Math.Max(1, Math.Round(Math.AbsFloat(metres) * 100));
        return cm.ToString() + " cm";
    }

    // Does this machine use the deck's own fixed chain set?
    static bool Fixed(DIC_Deck deck, DIC_Machine machine)
    {
        return deck.m_Fixture != "" && deck.m_Fixture == machine.m_Fixture;
    }

    // Why this machine cannot be tied down beside those already held, or "".
    // alone: no other machine shares the deck, so one that fits the deck's own chains goes to them.
    // slack: metres forgiven to a machine that is already tied down and has settled in its chains.
    static string Refusal(DIC_Deck deck, DIC_Stand stand, array<ref DIC_Stand> held, float slack = 0, bool alone = true)
    {
        DIC_Machine m = stand.m_Machine;
        float length = m.Length() + stand.m_Ahead - m.m_Front;
        if (length > deck.Length())
            return stand.m_Name + " is " + Cm(length - deck.Length()) + " too long for this deck.";
        if (m.m_Half > deck.m_Half)
            return stand.m_Name + " is " + Cm(2 * (m.m_Half - deck.m_Half)) + " too wide for this deck.";
        float total = stand.m_Mass;
        foreach (DIC_Stand other : held)
            total += other.m_Mass;
        if (deck.m_Capacity > 0 && total > deck.m_Capacity)
            return "Too heavy: " + Math.Round(total).ToString() + " kg on a deck for " + Math.Round(deck.m_Capacity).ToString() + " kg.";
        if (held.Count() >= deck.m_Most)
        {
            if (deck.m_Most == 1)
                return "Only one machine can be secured on this deck.";
            return "This deck holds " + deck.m_Most.ToString() + " machines.";
        }
        float turn = Math.AbsFloat(stand.m_Turn);
        if (stand.Backwards())
        {
            if (!deck.m_Reverse)
                return "Turn the machine round: front towards the tractor.";
            turn = 180 - turn;
        }
        if (turn > deck.m_Turn)
            return "Straighten the machine on the deck.";
        float room = Math.Max(deck.m_Half - m.m_Half, ASIDE) + slack;
        if (deck.m_Side > 0)
            room = Math.Min(room, deck.m_Side + slack);
        if (stand.m_At[0] > room)
            return "The machine stands " + Cm(stand.m_At[0] - room) + " too far right.";
        if (stand.m_At[0] < -room)
            return "The machine stands " + Cm(-room - stand.m_At[0]) + " too far left.";
        if (alone && held.Count() == 0 && Fixed(deck, m))
        {
            float off = stand.m_At[2] - deck.m_FixtureAt[0];
            if (off < -deck.m_FixtureAt[1] - slack)
                return "Move the machine " + Cm(off) + " towards the tractor.";
            if (off > deck.m_FixtureAt[1] + slack)
                return "Move the machine " + Cm(off) + " towards the rear.";
            if (stand.m_At[0] > deck.m_FixtureAt[2] + slack)
                return "The machine stands " + Cm(stand.m_At[0]) + " too far right.";
            if (stand.m_At[0] < -deck.m_FixtureAt[2] - slack)
                return "The machine stands " + Cm(stand.m_At[0]) + " too far left.";
        }
        if (stand.m_At[2] < deck.m_PlaceBack - slack)
            return "Move the machine " + Cm(deck.m_PlaceBack - stand.m_At[2]) + " towards the tractor.";
        if (stand.m_At[2] > deck.m_PlaceFront + slack)
            return "Move the machine " + Cm(stand.m_At[2] - deck.m_PlaceFront) + " towards the rear.";
        if (stand.Rear() < deck.m_Back - slack)
            return "Move the machine " + Cm(deck.m_Back - stand.Rear()) + " towards the tractor.";
        if (stand.Front() > deck.m_Front + slack)
            return "Move the machine " + Cm(stand.Front() - deck.m_Front) + " towards the rear.";
        float gap = deck.m_Gap - 2 * slack;
        foreach (DIC_Stand near : held)
        {
            if (stand.Rear() < near.Front() + gap && stand.Front() > near.Rear() - gap)
            {
                if (0.5 * (stand.Rear() + stand.Front()) < 0.5 * (near.Rear() + near.Front()))
                    return "Move the machine " + Cm(stand.Front() - near.Rear() + deck.m_Gap) + " towards the rear, clear of the " + near.m_Name + ".";
                return "Move the machine " + Cm(near.Front() - stand.Rear() + deck.m_Gap) + " towards the tractor, clear of the " + near.m_Name + ".";
            }
        }
        if (Math.AbsFloat(stand.m_At[1] - deck.m_Floor) > HEIGHT || stand.m_Tilt > TILT)
            return "The machine must stand flat on the deck.";
        return "";
    }
}
