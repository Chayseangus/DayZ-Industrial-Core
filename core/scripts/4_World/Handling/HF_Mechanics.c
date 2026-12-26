// Hydraulic travel and handling limits.
class HF_Mechanics
{
    static float StepSeconds(float dt)
    {
        return Math.Clamp(dt, 0.0, 0.1);
    }

    static float Axis(bool positive, bool negative)
    {
        if (positive == negative)
            return 0.0;
        if (positive)
            return 1.0;
        return -1.0;
    }

    // Start with a 40.5 mm blade underside clearance. A degree of
    // forward tilt uses up at most 23.5 mm over the pivot-to-tip run.
    static float MinLift(float tilt)
    {
        return Math.Max(0.0, tilt * 0.024 - 0.018);
    }

    // Carriage travel of the HF 25 Generation 2 duplex mast, in metres of
    // stored height. Also the divisor of the hf_lift and hf_chain phases.
    // The level blade top then reaches 3.5695 m above the model datum.
    static float Travel()
    {
        return 3.48;
    }

    static float Lift(float height, float tilt, float demand, float dt)
    {
        float speed = 0.34;
        if (demand < 0)
            speed = 0.41;
        return Math.Clamp(height + Math.Clamp(demand, -1, 1) * speed * StepSeconds(dt), MinLift(tilt), Travel());
    }

    static float Tilt(float tilt, float height, float demand, bool level, float dt)
    {
        float step = 4.2 * StepSeconds(dt);
        float limit = Math.Min(6, (height + 0.018) / 0.024);
        if (level)
            return tilt - Math.Clamp(tilt, -step, step);
        return Math.Clamp(tilt + Math.Clamp(demand, -1, 1) * step, -6, limit);
    }

    // Rotation about the mast foot in the fore/aft plane. Y and Z are
    // engine model coordinates before rotation and the lift is in metres.
    static float MastY(float y, float z, float lift, float tilt)
    {
        float a = tilt * Math.DEG2RAD;
        return 0.34 + (y + lift - 0.34) * Math.Cos(a) - (z - 1.17) * Math.Sin(a);
    }

    static float MastZ(float y, float z, float lift, float tilt)
    {
        float a = tilt * Math.DEG2RAD;
        return 1.17 + (z - 1.17) * Math.Cos(a) + (y + lift - 0.34) * Math.Sin(a);
    }

    static float Consumption(float rpm, bool pumping, float lineHealth)
    {
        float grams = 1.65 + Math.Clamp((rpm - 800) / 2050, 0, 1) * 3.5;
        if (pumping)
            grams += 1.35;
        if (lineHealth < 0.5)
            grams += 3.0;
        return grams;
    }

    // Stance codes: 0 ready, 1 moving, 2 truck slope. The mast angle is not
    // required to be level. Freight compares the forks with the load instead.
    static int Stance(float speed, float pitch, float roll)
    {
        if (Math.AbsFloat(speed) > 1.0)
            return 1;
        if (Math.AbsFloat(pitch) > 6.0 || Math.AbsFloat(roll) > 6.0)
            return 2;
        return 0;
    }

    // Largest lateral pocket error for a yaw error in degrees. The outer
    // blade edge at 324.5 mm must stay inside the 442 mm runner gap with
    // 6 mm to spare across the first half metre of insertion.
    static float SideLimit(float yaw)
    {
        float a = Math.AbsFloat(yaw) * Math.DEG2RAD;
        return Math.Min(0.103, 0.436 * Math.Cos(a) - 0.3245 - 0.5 * Math.Sin(a));
    }

    // Leave the near edge ahead of the heels. Require at least 70 cm of
    // blade insertion. The load then moves at most 355 mm onto the heels.
    static float NearLimit(float yaw)
    {
        return 0.55 * Math.Sin(Math.AbsFloat(yaw) * Math.DEG2RAD) - 0.05;
    }

    static float FarLimit()
    {
        return 0.355;
    }

    // Vertical pocket window, load origin minus fork anchor: the blade tops
    // may sit at most 35 mm into the deck, the blades at most 92 mm low.
    static float PocketHigh()
    {
        return 0.092;
    }

    static float PocketLow()
    {
        return -0.035;
    }

    // Metres of correction before the forks would fit these pockets: zero
    // inside every window, otherwise the excess on each axis, with each
    // degree of yaw beyond the limit counted as 1 cm. Ranks candidates.
    static float Misfit(float side, float longitudinal, float vertical, float yaw)
    {
        float s = Math.Max(0, Math.AbsFloat(side) - SideLimit(yaw));
        float v = Math.Max(0, vertical - PocketHigh()) + Math.Max(0, PocketLow() - vertical);
        float l = Math.Max(0, NearLimit(yaw) - longitudinal) + Math.Max(0, longitudinal - FarLimit());
        float y = Math.Max(0, Math.AbsFloat(yaw) - 10.0) * 0.01;
        return Math.Sqrt(s * s + v * v + l * l) + y;
    }

    // Fit codes, ordered by what a driver should correct first:
    // 0 fits, 1 yaw, 2 side, 3 too high, 4 too low, 5 roll, 6 pitch,
    // 7 too deep, 8 too shallow. Angles are degrees relative to the forks.
    // Lengths are metres in the fork frame, load origin minus pocket anchor.
    static int Fit(float side, float longitudinal, float vertical, float yaw, float pitch, float roll)
    {
        if (Math.AbsFloat(yaw) > 10.0)
            return 1;
        if (Math.AbsFloat(side) > SideLimit(yaw))
            return 2;
        if (vertical > PocketHigh())
            return 3;
        if (vertical < PocketLow())
            return 4;
        if (Math.AbsFloat(roll) > 5.0)
            return 5;
        if (Math.AbsFloat(pitch) > 5.0)
            return 6;
        if (longitudinal < NearLimit(yaw))
            return 7;
        if (longitudinal > FarLimit())
            return 8;
        return 0;
    }

    // Extra depth a load base may stand below the fork anchor when the forks
    // are at their lowest. Inside buildings the wheels can ride a few cm
    // above the floor a load rests on. A set-down already drops a load up to
    // 10 cm onto that floor, so pickup at the minimum reaches the same 10 cm.
    static float FloorSlack(float height, float tilt)
    {
        if (height > MinLift(tilt) + 0.005)
            return 0;
        return 0.065;
    }

    // Raise of the HF_Load_2 and HF_Load_3 bones at phase 1. Covers the
    // two tallest loads below the third, 2 x 1.04 m industrial bins.
    static float StackReach()
    {
        return 2.5;
    }

    // Loads in one stack, counted from the ground or the cargo bay floor.
    static int MaxStack()
    {
        return 3;
    }

    // How far a lowered load may sink below a stack top or bay floor before
    // the hydraulics stop it. Within the set-down tolerance of 40 mm.
    static float Seat()
    {
        return -0.035;
    }

    // Rated capacity of the HF 25 in kilograms, including stacked loads.
    static float Capacity()
    {
        return 2500;
    }

    // Largest slope, in degrees, on which freight may be set down.
    static float GroundLimit()
    {
        return 15.0;
    }

    // Largest gap under a hanging corner after settling, in metres.
    static float RockLimit()
    {
        return 0.08;
    }
}
