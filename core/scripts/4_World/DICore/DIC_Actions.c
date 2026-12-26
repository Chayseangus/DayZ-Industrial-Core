// The prompts of Core's own restraint. Looking at a machine means that machine, looking at the
// deck means everything on it.
class DIC_TieAction : ActionInteractBase
{
    override void CreateConditionComponents()
    {
        m_ConditionItem = new CCINone();
        // A machine in the middle of a wide deck is out of the usual 2 m reach.
        m_ConditionTarget = new CCTCursor(3.5);
    }

    static CarScript Root(ActionTarget target)
    {
        if (!target)
            return null;
        CarScript car = CarScript.Cast(target.GetObject());
        EntityAI thing = EntityAI.Cast(target.GetObject());
        if (!car && thing)
            car = CarScript.Cast(thing.GetHierarchyRoot());
        return car;
    }

    // The deck this is about, and the machine looked at or null.
    static CarScript Find(ActionTarget target, out CarScript machine)
    {
        machine = null;
        CarScript car = Root(target);
        if (!car)
            return null;
        if (car.DIC_AsMachine())
        {
            CarScript under = car.DIC_FindDeck();
            if (under)
            {
                machine = car;
                car = under;
            }
        }
        if (!car.DIC_UsesCore())
            return null;
        return car;
    }

    protected bool Fits(CarScript deck, CarScript machine)
    {
        return false;
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!player || player.GetCommand_Vehicle())
            return false;
        CarScript machine;
        CarScript deck = Find(target, machine);
        if (!deck || deck.IsRuined() || GetVelocity(deck).Length() > 0.3)
            return false;
        return Fits(deck, machine);
    }

    protected static bool Any(CarScript deck, bool tied)
    {
        array<CarScript> aboard = new array<CarScript>;
        deck.DIC_Aboard(aboard);
        foreach (CarScript each : aboard)
        {
            if (deck.DIC_Carries(each) == tied)
                return true;
        }
        return false;
    }

    protected static void Tell(PlayerBase player, CarScript deck, string message)
    {
        NotificationSystem.SendNotificationToPlayerExtended(player, 5, deck.DIC_Name(), message);
    }
}

class DIC_SecureAction : DIC_TieAction
{
    void DIC_SecureAction()
    {
        m_Text = "Secure machine";
    }

    override protected bool Fits(CarScript deck, CarScript machine)
    {
        if (!machine)
        {
            m_Text = "Secure everything on the deck";
            return Any(deck, false);
        }
        m_Text = "Secure " + machine.DIC_Name();
        return !deck.DIC_Carries(machine);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        CarScript machine;
        CarScript deck = Find(action_data.m_Target, machine);
        if (deck)
            Tell(action_data.m_Player, deck, deck.DIC_Secure(machine));
    }
}

class DIC_ReleaseAction : DIC_TieAction
{
    void DIC_ReleaseAction()
    {
        m_Text = "Release machine";
    }

    override protected bool Fits(CarScript deck, CarScript machine)
    {
        if (!machine)
        {
            m_Text = "Release everything on the deck";
            return Any(deck, true);
        }
        m_Text = "Release " + machine.DIC_Name();
        return deck.DIC_Carries(machine);
    }

    override void OnExecuteServer(ActionData action_data)
    {
        CarScript machine;
        CarScript deck = Find(action_data.m_Target, machine);
        if (deck)
            Tell(action_data.m_Player, deck, deck.DIC_Release(machine));
    }
}

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(DIC_SecureAction);
        actions.Insert(DIC_ReleaseAction);
    }
}
