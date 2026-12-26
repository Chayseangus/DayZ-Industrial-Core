// What a vehicle can do is read from config, never from a list of class names in script.
//
// A vehicle states it itself:       CfgVehicles <class> DICore Machine | Deck
// or another mod states it for it:  CfgDICore Machines | Decks <class or base class>

// Something that can stand on a deck and be tied down.
class DIC_Machine
{
    string m_Source;
    // Rear end, front end and half width around the model's origin, in metres.
    float m_Rear;
    float m_Front;
    float m_Half;
    // Mass in kg for the capacity check when the body gives none. 0: ask the physics.
    float m_Mass;
    // Origin height above the deck when tied down. Negative: as it stands.
    float m_Ride = -1;
    // Static model for the driver's own view, "" for none.
    string m_View;
    // Name of a chain set it was built for, see DIC_Deck.m_Fixture.
    string m_Fixture;
    // Tie-down eyes in the machine's frame. Empty: the corners of its size.
    ref array<vector> m_Eyes = new array<vector>;

    float Length()
    {
        return m_Front - m_Rear;
    }
}

// A surface that carries machines.
class DIC_Deck
{
    string m_Source;
    // Usable floor in the carrier's frame.
    float m_Back;
    float m_Front;
    float m_Half;
    float m_Floor;
    // Greatest total mass of machines, in kg. 0: no limit stated.
    float m_Capacity;
    int m_Most = 1;
    // Clear space kept between two machines, in metres.
    float m_Gap = 0.10;
    // Greatest angle between machine and carrier, in degrees.
    float m_Turn = 4;
    // Whether the deck is given the weight of what stands on it, which DayZ's springs keep from it.
    bool m_Weigh = true;
    // Whether a machine may stand facing backwards.
    bool m_Reverse;
    // Limits for a machine's origin along the deck, when the carrier's own restraint has any.
    float m_PlaceBack = -1000;
    float m_PlaceFront = 1000;
    // Greatest distance of a machine's origin from the middle, in metres. 0: only the edges count.
    float m_Side;
    // A chain set modelled at one fixed place. A machine of the same set goes exactly there.
    string m_Fixture;
    ref TFloatArray m_FixtureAt = new TFloatArray;
    // Anchor points in the carrier's frame. Empty: along both edges.
    ref array<vector> m_Anchors = new array<vector>;

    float Length()
    {
        return m_Front - m_Back;
    }

    // Is this point, in the carrier's frame, on or just above the floor? Counts from the ramps on.
    bool Over(vector at)
    {
        if (Math.AbsFloat(at[0]) > m_Half + 0.25 || at[2] < m_Back - 2.2 || at[2] > m_Front)
            return false;
        return at[1] > m_Floor - 0.75 && at[1] < m_Floor + 1.0;
    }
}

class DIC_Registry
{
    protected static ref map<string, ref DIC_Machine> s_Machines = new map<string, ref DIC_Machine>;
    protected static ref map<string, string> s_Views = new map<string, string>;
    protected static ref map<string, float> s_Reach = new map<string, float>;
    protected static ref map<string, ref DIC_Deck> s_Decks = new map<string, ref DIC_Deck>;

    // null when the class is no machine that Core knows.
    static DIC_Machine Machine(string type)
    {
        DIC_Machine known;
        if (s_Machines.Find(type, known))
            return known;
        string path = Path(type, "Machine", "Machines");
        if (path != "")
            known = ReadMachine(path);
        s_Machines.Insert(type, known);
        return known;
    }

    static DIC_Deck Deck(string type)
    {
        DIC_Deck known;
        if (s_Decks.Find(type, known))
            return known;
        string path = Path(type, "Deck", "Decks");
        if (path != "")
            known = ReadDeck(path);
        s_Decks.Insert(type, known);
        return known;
    }

    // How far a tool or load on a machine reaches ahead of the machine's origin, or 0.
    static float Reach(string type)
    {
        float reach;
        if (s_Reach.Find(type, reach))
            return reach;
        string path = Path(type, "Part", "Parts");
        if (path != "")
            reach = Number(path + " reach", 0);
        s_Reach.Insert(type, reach);
        return reach;
    }

    // The copy that the driver of a towing vehicle sees in place of this vehicle or part, or "".
    // CfgDICore Views names one for vehicles whose own mod has none, by class or base class. It only
    // counts while the model is the same: a mod's car built on a vanilla one may look different.
    static string View(string type)
    {
        string view;
        if (s_Views.Find(type, view))
            return view;
        g_Game.ConfigGetText("CfgVehicles " + type + " hhView", view);
        if (view == "")
        {
            string path = Path(type, "Look", "Views");
            if (path != "")
                g_Game.ConfigGetText(path + " view", view);
            if (view != "" && Model(view) != Model(type))
                view = "";
        }
        s_Views.Insert(type, view);
        return view;
    }

    protected static string Model(string type)
    {
        string model;
        g_Game.ConfigGetText("CfgVehicles " + type + " model", model);
        model.ToLower();
        if (model.IndexOf("\\") == 0)
            model = model.Substring(1, model.Length() - 1);
        return model;
    }

    // The vehicle's own statement first, then the nearest class of its line in the table.
    protected static string Path(string type, string part, string table)
    {
        string own = "CfgVehicles " + type + " DICore " + part;
        if (g_Game.ConfigIsExisting(own))
            return own;
        string listed = "CfgDICore " + table + " " + type;
        if (g_Game.ConfigIsExisting(listed))
            return listed;
        TStringArray line = new TStringArray;
        g_Game.ConfigGetFullPath("CfgVehicles " + type, line);
        for (int i = 0; i < line.Count(); i++)
        {
            listed = "CfgDICore " + table + " " + line[i];
            if (g_Game.ConfigIsExisting(listed))
                return listed;
        }
        return "";
    }

    protected static bool Numbers(string path, int count, out TFloatArray values)
    {
        values = new TFloatArray;
        if (!g_Game.ConfigIsExisting(path))
            return false;
        g_Game.ConfigGetFloatArray(path, values);
        return values.Count() >= count;
    }

    protected static float Number(string path, float otherwise)
    {
        if (!g_Game.ConfigIsExisting(path))
            return otherwise;
        return g_Game.ConfigGetFloat(path);
    }

    // Points are written as one flat list: x,y,z,x,y,z.
    protected static void Points(string path, array<vector> points)
    {
        TFloatArray flat;
        if (!Numbers(path, 3, flat))
            return;
        for (int i = 0; i + 2 < flat.Count(); i += 3)
            points.Insert(Vector(flat[i], flat[i + 1], flat[i + 2]));
    }

    protected static DIC_Machine ReadMachine(string path)
    {
        TFloatArray size;
        if (!Numbers(path + " size", 3, size) || size[1] <= size[0] || size[2] <= 0)
        {
            ErrorEx("[DICore] " + path + ": size[] must be {rear, front, half width}", ErrorExSeverity.WARNING);
            return null;
        }
        DIC_Machine m = new DIC_Machine;
        m.m_Source = path;
        m.m_Rear = size[0];
        m.m_Front = size[1];
        m.m_Half = size[2];
        m.m_Mass = Number(path + " mass", 0);
        m.m_Ride = Number(path + " ride", -1);
        g_Game.ConfigGetText(path + " view", m.m_View);
        g_Game.ConfigGetText(path + " fixture", m.m_Fixture);
        Points(path + " eyes", m.m_Eyes);
        return m;
    }

    protected static DIC_Deck ReadDeck(string path)
    {
        TFloatArray zone;
        if (!Numbers(path + " zone", 3, zone) || zone[1] <= zone[0] || zone[2] <= 0)
        {
            ErrorEx("[DICore] " + path + ": zone[] must be {back, front, half width}", ErrorExSeverity.WARNING);
            return null;
        }
        DIC_Deck d = new DIC_Deck;
        d.m_Source = path;
        d.m_Back = zone[0];
        d.m_Front = zone[1];
        d.m_Half = zone[2];
        d.m_Floor = Number(path + " floor", 0);
        d.m_Capacity = Number(path + " capacity", 0);
        d.m_Most = Math.Max(1, Number(path + " most", 1));
        d.m_Gap = Number(path + " gap", 0.10);
        d.m_Turn = Number(path + " turn", 4);
        d.m_Side = Number(path + " side", 0);
        d.m_Weigh = Number(path + " weigh", 1) > 0;
        d.m_Reverse = Number(path + " reverse", 0) > 0;
        TFloatArray place;
        if (Numbers(path + " place", 2, place))
        {
            d.m_PlaceBack = place[0];
            d.m_PlaceFront = place[1];
        }
        // Centre along the deck, slack along it, slack across it.
        TFloatArray fixed;
        if (Numbers(path + " fixtureAt", 3, fixed))
        {
            d.m_FixtureAt = fixed;
            g_Game.ConfigGetText(path + " fixture", d.m_Fixture);
        }
        Points(path + " anchors", d.m_Anchors);
        // Rows of anchors along both sides, such as stake pockets: x,y,first z,step,count.
        TFloatArray rows;
        if (Numbers(path + " anchorRows", 5, rows))
        {
            for (int r = 0; r + 4 < rows.Count(); r += 5)
            {
                for (int k = 0; k < rows[r + 4]; k++)
                {
                    float along = rows[r + 2] + k * rows[r + 3];
                    d.m_Anchors.Insert(Vector(rows[r], rows[r + 1], along));
                    d.m_Anchors.Insert(Vector(-rows[r], rows[r + 1], along));
                }
            }
        }
        return d;
    }
}
