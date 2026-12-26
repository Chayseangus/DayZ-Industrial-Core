// The vanilla needle reads CarFluid.FUEL directly. On an HF truck the
// synchronized inventory cylinder is the source of truth, even at rest.
modded class CarHud
{
    override void RefreshVehicleHud(float timeslice)
    {
        super.RefreshVehicleHud(timeslice);
        DIC_Lifter truck = DIC_Lifter.Cast(m_CurrentVehicle);
        if (truck && m_VehicleFuelPointer)
        {
            float fill = truck.GetFluidFractionScript(ETransportFluid.FUEL);
            m_VehicleFuelPointer.SetRotation(0, 0, fill * 260 - 130, true);
        }
    }
}
