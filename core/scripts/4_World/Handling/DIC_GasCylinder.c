// Metered gas supply of a lifter.
class DIC_GasCylinder : Inventory_Base
{
    protected bool m_HFMetering;

    void HF_Consume(float grams)
    {
        if (!g_Game.IsServer() || grams <= 0)
            return;
        m_HFMetering = true;
        SetQuantity(Math.Max(0, GetQuantity() - grams), false);
        m_HFMetering = false;
        SetSynchDirty();
    }

    // ItemBase normally queues an attachment sound on every quantity decrease.
    override void StartItemSoundServer(int id, int slotId)
    {
        if (!m_HFMetering)
            super.StartItemSoundServer(id, slotId);
    }

    override bool CanBeSplit()
    {
        return false;
    }

    override bool CanBeCombined(EntityAI other_item, bool reservation_check = true, bool stack_max_limit = false)
    {
        return false;
    }

    override bool CanPutAsAttachment(EntityAI parent)
    {
        DIC_Lifter truck = DIC_Lifter.Cast(parent);
        return truck && !truck.EngineIsOn() && super.CanPutAsAttachment(parent);
    }

    override bool CanDetachAttachment(EntityAI parent)
    {
        DIC_Lifter truck = DIC_Lifter.Cast(parent);
        if (truck && truck.EngineIsOn())
            return false;
        return super.CanDetachAttachment(parent);
    }
}

