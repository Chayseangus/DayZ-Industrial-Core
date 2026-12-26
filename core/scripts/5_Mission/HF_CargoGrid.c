// The vanilla cargo layout holds its rows in a spacer with 100 cells, one of
// them taken by the bottom line. A grid of 100 or more rows does not fit.
// Taller HF loads place the same vanilla rows on a plain frame instead, at the
// spacing the item icons already use. Every other container is untouched.
modded class CargoContainer
{
    protected const int HF_SPACER_ROWS = 99;

    override void InitGridHeight()
    {
        #ifndef PLATFORM_CONSOLE
        if (HF_LoadBase.Cast(m_Entity) && m_Cargo && m_Cargo.GetHeight() > HF_SPACER_ROWS && HF_InitTallGrid())
            return;
        #endif
        super.InitGridHeight();
    }

    #ifndef PLATFORM_CONSOLE
    protected bool HF_InitTallGrid()
    {
        int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNOREPOINTER | WidgetFlags.HEXACTPOS | WidgetFlags.VEXACTPOS | WidgetFlags.HEXACTSIZE | WidgetFlags.VEXACTSIZE;
        Widget frame = g_Game.GetWorkspace().CreateWidget(FrameWidgetTypeID, 0, 0, 1, 1, flags, 0xffffffff, 0);
        if (!frame)
            return false;

        m_Rows.Clear();
        m_ShowedItemPositions.Clear();
        m_CargoContainer.AddChild(frame, false);

        // Rows attach themselves to the current main widget.
        Widget main = m_MainWidget;
        m_MainWidget = frame;
        int count = m_Cargo.GetHeight();
        CargoContainerRow row;
        for (int i = 0; i < count; i++)
        {
            row = new CargoContainerRow(this);
            row.SetNumber(i);
            row.SetEntity(m_Entity);
            row.SetWidth(m_Cargo.GetWidth(), false);
            m_Rows.Insert(row);
        }
        m_MainWidget = main;

        float width, height, unused;
        Widget first = m_Rows[0].GetRootWidget();
        first.Update();
        first.FindAnyWidget("Icon0").GetScreenSize(unused, m_IconSize);
        first.FindAnyWidget("Spacer0").GetScreenSize(m_SpaceSize, unused);
        first.GetScreenSize(width, height);
        float pitch = m_IconSize + m_SpaceSize;
        for (int j = 0; j < count; j++)
            m_Rows[j].GetRootWidget().SetPos(0, j * pitch, false);
        frame.SetSize(width, count * pitch);

        m_Resizer2.ResizeParentToChild();
        m_Resizer1.ResizeParentToChild();
        return true;
    }
    #endif
}
