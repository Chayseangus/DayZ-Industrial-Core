// Base of all freight. A mod adds its own by deriving a config class from HF_LoadBase; see docs/FREIGHT.md.
class HF_LoadBase : Container_Base
{
    protected float m_HFHeight;

    // The one load a server freight transfer is moving. Every interactive
    // attach, detach, receive and release check for freight requires it.
    static HF_LoadBase m_HFTransfer;

    // Height of the top surface. A load of another mod states hfHeight in its config.
    float HF_Height()
    {
        if (m_HFHeight <= 0)
        {
            m_HFHeight = 0.141;
            if (ConfigIsExisting("hfHeight"))
                m_HFHeight = ConfigGetFloat("hfHeight");
        }
        return m_HFHeight;
    }

    override bool CanPutIntoHands(EntityAI parent)
    {
        return false;
    }

    override bool CanPutInCargo(EntityAI parent)
    {
        return false;
    }

    // Forks, stacks and carrier bays all go through the same transfer.
    override bool CanPutAsAttachment(EntityAI parent)
    {
        return m_HFTransfer == this && super.CanPutAsAttachment(parent);
    }

    override bool CanDetachAttachment(EntityAI parent)
    {
        return m_HFTransfer == this && super.CanDetachAttachment(parent);
    }

    // The HF_Stack slot on top. Persistence uses the separate CanLoad...
    // callbacks, so a saved stack is restored without a transfer.
    override bool CanReceiveAttachment(EntityAI attachment, int slotId)
    {
        if (IsRuined() || m_HFTransfer != attachment)
            return false;
        return super.CanReceiveAttachment(attachment, slotId);
    }

    override bool CanReleaseAttachment(EntityAI attachment)
    {
        return m_HFTransfer == attachment && super.CanReleaseAttachment(attachment);
    }

    override bool CanDisplayAttachmentSlot(int slot_id)
    {
        return false;
    }

    // Only the inventory screen asks for this. The one slot is never shown, so
    // report none, as vanilla weapons do. The screen then uses the plain cargo
    // panel of a vanilla crate instead of an attachment panel with no slots.
    override int GetSlotsCountCorrect()
    {
        return 0;
    }

    // A load stacked on this one collides as part of it, the way a tent
    // takes in its camouflage net. Needs the hf_stack proxy in Geometry.
    override void EEItemAttached(EntityAI item, string slot_name)
    {
        super.EEItemAttached(item, slot_name);
        if (InventorySlots.GetSlotIdFromString(slot_name) == InventorySlots.GetSlotIdFromString("HF_Stack"))
            AddProxyPhysics("hf_stack");
    }

    override void EEItemDetached(EntityAI item, string slot_name)
    {
        super.EEItemDetached(item, slot_name);
        if (InventorySlots.GetSlotIdFromString(slot_name) == InventorySlots.GetSlotIdFromString("HF_Stack"))
            RemoveProxyPhysics("hf_stack");
    }

    override void EEItemLocationChanged(notnull InventoryLocation oldLoc, notnull InventoryLocation newLoc)
    {
        super.EEItemLocationChanged(oldLoc, newLoc);
        // A load back on the ground gets new physics. Include its stack.
        if (newLoc.GetType() == InventoryLocationType.GROUND && FindAttachmentBySlotName("HF_Stack"))
            AddProxyPhysics("hf_stack");
        // Raise the bay level bones of the carriers it left and entered.
        HF_Freight.ColumnPhases(oldLoc.GetParent());
        HF_Freight.ColumnPhases(newLoc.GetParent());
    }

    // A load restored from storage, or created on a joining client, reaches
    // its slot without a location change. Pose the carrier's levels then.
    override void EEInit()
    {
        super.EEInit();
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(HF_Column, 500, false);
    }

    override void EEDelete(EntityAI parent)
    {
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(HF_Column);
        super.EEDelete(parent);
    }

    void HF_Column()
    {
        HF_Freight.ColumnPhases(GetHierarchyParent());
    }

    // Loading from persistence uses the separate CanLoad... callbacks.
    override bool CanDisplayCargo()
    {
        return !GetHierarchyParent() && super.CanDisplayCargo();
    }

    override bool CanReceiveItemIntoCargo(EntityAI item)
    {
        if (GetHierarchyParent() || IsRuined())
            return false;
        return super.CanReceiveItemIntoCargo(item);
    }

    override bool CanReleaseCargo(EntityAI cargo)
    {
        return !GetHierarchyParent() && super.CanReleaseCargo(cargo);
    }

    override bool CanSwapItemInCargo(EntityAI child_entity, EntityAI new_entity)
    {
        return !GetHierarchyParent() && super.CanSwapItemInCargo(child_entity, new_entity);
    }
}
