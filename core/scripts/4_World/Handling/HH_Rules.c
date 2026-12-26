// Ramp motion, alignment and restraint limits.
class HH_Rules
{
    static const float DECK = 1.16;
    static float Advance(float phase, bool down, float dt)
    {
        float step = Math.Clamp(dt, 0, 0.1) / 4.5;
        if (down)
            return Math.Min(1.0, phase + step);
        return Math.Max(0.0, phase - step);
    }

    static bool AtStop(float phase, bool down)
    {
        return (down && phase >= 1.0) || (!down && phase <= 0.0);
    }

    static float Trim(float rise, float run, float drop)
    {
        // Correct the first estimate for a hinge above the nominal ground.
        float a = -rise / run;
        float s = Math.Sin(a);
        float c = Math.Cos(a);
        return a + (drop * (1.0 - c) - run * s - rise) / (run * c - drop * s);
    }

    static bool Parked(bool powered, float metresPerSecond)
    {
        return !powered && metresPerSecond < 0.10;
    }

    static bool Fit(float lateral, float vertical, float longitudinal, float alignment, float upright)
    {
        if (Math.AbsFloat(lateral) > 0.105 || Math.AbsFloat(vertical - 1.16) > 0.13)
            return false;
        if (Math.AbsFloat(longitudinal + 2.10) > 0.10)
            return false;
        return alignment >= 0.99756 && upright >= 0.99862;
    }

    static bool Transfer(bool stopped, bool locked, bool moving, bool front, bool occupied)
    {
        return stopped && !locked && !moving && (front || !occupied);
    }

    static bool Ready(bool stowed, bool freight, bool locked, bool onDeck, bool bound, bool joint)
    {
        if (!stowed || (freight && !locked))
            return false;
        if (bound)
            return locked && onDeck && joint;
        return !onDeck;
    }
}
