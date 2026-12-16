#pragma once
#include "ZeroFloat.h"

namespace Zero
{
enum class EMemory { Stable, Uneasy, Distorted, Recovery };

struct Distortion
{
    EMemory Phase = EMemory::Stable;

    void PowerOn() { if (Phase == EMemory::Stable) Phase = EMemory::Uneasy; }
    bool Revisit()
    {
        if (Phase != EMemory::Uneasy) return false;
        Phase = EMemory::Distorted;
        return true;
    }
    void Recover() { if (Phase == EMemory::Distorted) Phase = EMemory::Recovery; }
};

enum class EResult { NoChange, Taken, Full, LampFirst, NeedFuse, NeedPanel,
                     NeedPower, NeedCard, NeedLog, Powered, Unlocked, Note,
                     Camera, Win, Empty, Reloaded, Light };

struct Run
{
    // Stable IDs for the checkpoint. The position, monster and light are reset
    // to the safe side of the airlock, not to a potentially lethal encounter.
    enum : int { Lamp=1, Card=2, Fuse=4, Panel=8, Power=16, Read=32, Feed=64,
                 Open=128, SpareA=256, SpareB=512, Changed=1024, Spare=2048 };
    int Flags = 0;
    float Charge = 0;
    bool Lit = false;
    Distortion Memory;

    bool Has(int bits) const { return (Flags & bits) == bits; }
    bool Gone(char id) const
    {
        switch (id)
        {
        case 'L': return Has(Lamp);
        case 'K': return Has(Card);
        case 'F': return Has(Fuse);
        case 'B': return Has(SpareA);
        case 'b': return Has(SpareB);
        default: return false;
        }
    }

    char Objective() const
    {
        if (!Has(Lamp)) return 'L';
        if (!Has(Card)) return 'K';
        if (!Has(Fuse)) return 'F';
        if (!Has(Panel)) return 'P';
        if (!Has(Power)) return 'G';
        if (!Has(Feed)) return 'T';
        return Has(Open) ? 'X' : 'D';
    }

    bool Revisit()
    {
        if (!Memory.Revisit()) return false;
        Flags |= Changed;
        return true;
    }

    EResult Use(char id)
    {
        if (Gone(id)) return EResult::NoChange;
        switch (id)
        {
        case 'L': Flags |= Lamp; Charge = 180.f; Lit = true; break;
        case 'K': Flags |= Card; break;
        case 'F': Flags |= Fuse; break;
        case 'N': Flags |= Read; return EResult::Note;
        case 'B': case 'b':
            if (Has(Spare)) return EResult::Full;
            Flags |= Spare | (id == 'B' ? SpareA : SpareB);
            break;
        case 'P':
            if (!Has(Fuse)) return EResult::NeedFuse;
            if (Has(Panel)) return EResult::NoChange;
            Flags |= Panel;
            break;
        case 'G':
            if (!Has(Panel)) return EResult::NeedPanel;
            if (!Has(Lamp)) return EResult::LampFirst;
            if (Has(Power)) return EResult::NoChange;
            Flags |= Power;
            Memory.PowerOn();
            return EResult::Powered;
        case 'T':
            if (!Has(Power)) return EResult::NeedPower;
            Revisit(); // alternate path, even if the sign wasn't approached
            Flags |= Feed;
            return EResult::Camera;
        case 'D':
            if (!Has(Power)) return EResult::NeedPower;
            if (!Has(Card)) return EResult::NeedCard;
            if (!Has(Feed)) return EResult::NeedLog;
            if (Has(Open)) return EResult::NoChange;
            Flags |= Open;
            Memory.Recover();
            return EResult::Unlocked;
        case 'X': return Has(Open) ? EResult::Win : EResult::NeedLog;
        default: return EResult::NoChange;
        }
        return EResult::Taken;
    }

    EResult Torch(bool replace)
    {
        if (!Has(Lamp)) return EResult::LampFirst;
        if (replace)
        {
            if (!Has(Spare)) return EResult::Empty;
            if (Charge >= 179.f) return EResult::Full;
            Charge = 180.f;
            Flags &= ~Spare;
            Lit = true;
            return EResult::Reloaded;
        }
        if (Charge <= 0.f) return EResult::Empty;
        Lit = !Lit;
        return EResult::Light;
    }

    void Drain(float dt)
    {
        if (!Lit || !Finite(dt) || !(dt > 0.f)) return;
        Charge = dt >= Charge ? 0.f : Charge - dt;
        if (Charge == 0.f) Lit = false;
    }

    bool Restore(int version, int bits, float seconds)
    {
        if (version != 1 || bits < 0 || bits > 4095 || !Finite(seconds)
            || seconds < 0.f || seconds > 180.f) return false;
        Run candidate;
        candidate.Flags = bits;
        if (!candidate.Has(Power | Panel | Fuse | Lamp)
            || (candidate.Has(Feed) && !candidate.Has(Changed))
            || (candidate.Has(Open) && !candidate.Has(Feed | Card))
            || (candidate.Has(Spare) && !(bits & (SpareA | SpareB)))) return false;
        candidate.Charge = seconds;
        candidate.Memory.PowerOn();
        if (candidate.Has(Changed)) candidate.Memory.Revisit();
        if (candidate.Has(Open)) candidate.Memory.Recover();
        *this = candidate;
        return true;
    }
};
}
