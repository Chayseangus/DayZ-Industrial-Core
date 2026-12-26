// What is tied down where, kept beside the mission's own storage and not inside any vehicle's save.
// Core may therefore be added to or taken from a running server without touching a saved vehicle,
// and a storage wipe clears this file as well.
class DIC_LedgerEntry
{
    string deck;
    string machine;
    // The machine's place in the deck's frame: position, then yaw, pitch and roll.
    ref array<float> place = new array<float>;
}

class DIC_LedgerBook
{
    int version = 1;
    ref array<ref DIC_LedgerEntry> ties = new array<ref DIC_LedgerEntry>;
}

class DIC_Ledger
{
    protected static ref DIC_LedgerBook s_Book;

    static string Id(EntityAI thing)
    {
        int a, b, c, d;
        thing.GetPersistentID(a, b, c, d);
        if (a == 0 && b == 0 && c == 0 && d == 0)
            return "";
        return a.ToString() + ":" + b.ToString() + ":" + c.ToString() + ":" + d.ToString();
    }

    protected static string Path()
    {
        string folder = "$mission:storage_" + g_Game.ServerConfigGetInt("instanceId").ToString();
        if (!FileExist(folder))
            MakeDirectory(folder);
        return folder + "/dicore_ties.json";
    }

    protected static DIC_LedgerBook Book()
    {
        if (s_Book)
            return s_Book;
        string path = Path();
        string problem;
        if (FileExist(path) && !JsonFileLoader<ref DIC_LedgerBook>.LoadFile(path, s_Book, problem))
        {
            Print("[DICore] " + path + " cannot be read, nothing is tied down again: " + problem);
            CopyFile(path, path + ".unreadable");
            s_Book = null;
        }
        if (!s_Book)
            s_Book = new DIC_LedgerBook;
        if (!s_Book.ties)
            s_Book.ties = new array<ref DIC_LedgerEntry>;
        return s_Book;
    }

    protected static void Save()
    {
        string problem;
        if (!JsonFileLoader<ref DIC_LedgerBook>.SaveFile(Path(), s_Book, problem))
            Print("[DICore] ties are not saved: " + problem);
    }

    // The entries of one deck.
    static void Of(EntityAI deck, array<DIC_LedgerEntry> found)
    {
        found.Clear();
        string id = Id(deck);
        if (id == "")
            return;
        DIC_LedgerBook book = Book();
        foreach (DIC_LedgerEntry entry : book.ties)
        {
            if (entry && entry.deck == id && entry.place && entry.place.Count() == 6)
                found.Insert(entry);
        }
    }

    // A machine is tied down in one place at most.
    static void Tie(EntityAI deck, EntityAI machine, vector at, vector turn)
    {
        string mine = Id(deck);
        string its = Id(machine);
        if (mine == "" || its == "")
            return;
        Strike(its);
        DIC_LedgerEntry entry = new DIC_LedgerEntry;
        entry.deck = mine;
        entry.machine = its;
        for (int i = 0; i < 3; i++)
            entry.place.Insert(at[i]);
        for (int k = 0; k < 3; k++)
            entry.place.Insert(turn[k]);
        Book().ties.Insert(entry);
        Save();
    }

    static void Untie(EntityAI machine)
    {
        string its = Id(machine);
        if (its != "" && Strike(its))
            Save();
    }

    protected static bool Strike(string machine)
    {
        bool any = false;
        DIC_LedgerBook book = Book();
        for (int i = book.ties.Count() - 1; i >= 0; i--)
        {
            if (!book.ties[i] || book.ties[i].machine == machine)
            {
                book.ties.RemoveOrdered(i);
                any = true;
            }
        }
        return any;
    }
}
