// What holds a machine on a deck, for every restraint in Core and in the packs. Server only.
class DIC_Bond
{
    static const float GRAVITY = 9.81;
    // From this speed on, in m/s, a trailer has the whole weight of its load.
    static const float FULL_WEIGHT_FROM = 2.0;

    // A rigid joint that holds the machine exactly as it stands. at: the common point in the deck's
    // frame, measured from the deck's centre of mass; it is the machine's centre of mass.
    //
    // CreateFixed() reads both bodies as if they faced backwards: the turn on the deck is kept, but a
    // machine standing nose up is pulled nose down, and one leaning left leans right. So the machine
    // is shown to it with exactly that undone, and stands as before in the same step.
    static PhysicsFixedJoint Tie(CarScript deck, CarScript machine, vector at)
    {
        vector stands[4];
        vector under[4];
        vector seen[4];
        vector shown[4];
        machine.GetTransform(stands);
        deck.GetTransform(under);
        Math3D.MatrixInvMultiply4(under, stands, seen);
        Math3D.MatrixOrthogonalize4(seen);
        vector aside = seen[0];
        vector up = seen[1];
        vector ahead = seen[2];
        seen[0] = Vector(aside[0], -aside[1], aside[2]);
        seen[1] = Vector(-up[0], up[1], -up[2]);
        seen[2] = Vector(ahead[0], -ahead[1], ahead[2]);
        seen[3] = vector.Zero;
        Math3D.MatrixMultiply4(under, seen, shown);
        shown[3] = stands[3];
        machine.SetTransform(shown);
        PhysicsFixedJoint joint = PhysicsJoint.CreateFixed(deck, machine, at, vector.Zero, true, -1);
        machine.SetTransform(stands);
        return joint;
    }

    // DayZ's wheel springs hold a machine up without pressing on what it stands on. The trailer
    // under it has the machine's mass to pull round a bend, and none of its weight on the tyres:
    // it slides. This is the missing half of that pair of forces, once per physics step. It fades out
    // towards standstill: pulling away stays as light as it was, and nothing presses on a parked deck.
    static void Press(CarScript deck, CarScript machine, float dt)
    {
        if (!machine || dt <= 0 || !dBodyIsSet(deck) || !dBodyIsSet(machine))
            return;
        if (!dBodyIsDynamic(deck) || !dBodyIsDynamic(machine) || !dBodyIsActive(deck) || !Stands(machine))
            return;
        float share = Math.Min(1.0, GetVelocity(deck).Length() / FULL_WEIGHT_FROM);
        float push = GRAVITY * dBodyGetMass(machine) * share * Math.Min(dt, 0.1);
        dBodyApplyImpulseAt(deck, deck.GetDirectionUp() * -push, machine.ModelToWorld(dBodyGetCenterOfMass(machine)));
    }

    // With no wheel on the deck the joint carries the machine, and the deck feels it already.
    static bool Stands(CarScript machine)
    {
        for (int i = 0; i < machine.WheelCount(); i++)
        {
            if (machine.WheelHasContact(i))
                return true;
        }
        return false;
    }
}
