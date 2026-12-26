class HH_DeckAction : ActionInteractBase
{
    protected int m_HHCommand;

    override void CreateConditionComponents()
    {
        // The controls are 3.6 m from the vehicle origin. Test the local hit. A forklift
        // in the middle of the deck is out of the usual 2 m reach.
        m_ConditionItem = new CCINone();
        m_ConditionTarget = new CCTCursor(3.5);
    }

    override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
    {
        if (!target)
            return false;
        DIC_Carrier truck = DIC_Carrier.HH_Carrier(target);
        if (!truck || !truck.HH_Permit(player, target, m_HHCommand))
            return false;
        HH_Label(truck);
        return true;
    }

    protected void HH_Label(DIC_Carrier truck) {}

    override void OnExecuteServer(ActionData action_data)
    {
        DIC_Carrier truck = DIC_Carrier.HH_Carrier(action_data.m_Target);
        if (truck)
            truck.HH_Operate(action_data.m_Player, action_data.m_Target, m_HHCommand);
    }
}

class HH_Lower : HH_DeckAction
{
    void HH_Lower()
    {
        m_HHCommand = HH_Command.LOWER;
        m_Text = "Lower loading ramps";
    }
}

class HH_Raise : HH_DeckAction
{
    void HH_Raise()
    {
        m_HHCommand = HH_Command.RAISE;
        m_Text = "Fold loading ramps";
    }
}

class HH_Secure : HH_DeckAction
{
    void HH_Secure()
    {
        m_HHCommand = HH_Command.SECURE;
        m_Text = "Secure load";
    }

    override protected void HH_Label(DIC_Carrier truck)
    {
        m_Text = "Secure " + truck.HH_LoadName() + " with chains";
    }
}

class HH_Release : HH_DeckAction
{
    void HH_Release()
    {
        m_HHCommand = HH_Command.RELEASE;
        m_Text = "Release restraints";
    }

    override protected void HH_Label(DIC_Carrier truck)
    {
        m_Text = "Release " + truck.HH_LoadName() + " restraints";
    }
}

modded class ActionConstructor
{
    override void RegisterActions(TTypenameArray actions)
    {
        super.RegisterActions(actions);
        actions.Insert(HH_Lower);
        actions.Insert(HH_Raise);
        actions.Insert(HH_Secure);
        actions.Insert(HH_Release);
    }
}

// Any registered vehicle offers the deck's restraints where it stands.
modded class CarScript
{
    override void SetActions()
    {
        super.SetActions();
        AddAction(HH_Secure);
        AddAction(HH_Release);
    }
}
