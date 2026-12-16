#include "../Source/PROJECT_ZERO/ZeroRun.h"
#include "../Source/PROJECT_ZERO/ZeroLayout.h"

#include <array>
#include <cassert>
#include <cstdio>
#include <limits>
#include <queue>
#include <string_view>

#ifdef NDEBUG
#error Run these logic checks with assertions enabled
#endif

namespace
{
using namespace Zero;
using Result = EResult;
using Phase = EMemory;

// Independent flood fill, no monster pathfinding or movement code.
using Reachable = std::array<std::array<bool, Width>, Height>;

Reachable Explore(bool open, char avoid = '#')
{
    Reachable seen{};
    std::queue<Cell> pending;
    pending.push(Find('S'));
    while (!pending.empty())
    {
        const auto [x, y] = pending.front();
        pending.pop();
        if (x < 0 || x >= Width || y < 0 || y >= Height || seen[y][x]) continue;
        const char tile = Sector[y][x];
        if (tile == '#' || tile == 'H' || tile == avoid || (!open && tile == 'D')) continue;
        seen[y][x] = true;
        pending.push({x + 1, y});
        pending.push({x - 1, y});
        pending.push({x, y + 1});
        pending.push({x, y - 1});
    }
    return seen;
}

void CheckLayout()
{
    for (const char* row : Sector)
        assert(std::string_view(row).size() == Width);
    for (char id : std::string_view("SLNKFPGBbTRDAMWX"))
    {
        int count = 0;
        for (const char* row : Sector)
            for (char c : std::string_view(row))
                count += c == id;
        assert(count == 1 && Find(id).X >= 0);
    }
    const auto closed = Explore(false);
    const auto opened = Explore(true);
    const auto exit = Find('X');
    assert(Explore(true, 'M')[exit.Y][exit.X]); // Alternate passage around ECHO.
    for (int y = 0; y < Height; ++y)
        for (int x = 0; x < Width; ++x)
        {
            const bool floor = Sector[y][x] != '#' && Sector[y][x] != 'H';
            if (y == 0 || x == 0 || x == Width - 1 || y == Height - 1) assert(!floor);
            assert(opened[y][x] == floor);
            assert(closed[y][x] == (floor && x < Find('D').X));
        }
}

void CheckInventory()
{
    Run r;
    assert(r.Torch(false) == Result::LampFirst && r.Torch(true) == Result::LampFirst);
    assert(r.Use('B') == Result::Taken && r.Gone('B'));
    assert(r.Use('B') == Result::NoChange);
    assert(r.Use('b') == Result::Full && !r.Gone('b'));
    for (char id : std::string_view("LFK"))
    {
        assert(r.Use(id) == Result::Taken && r.Gone(id));
        assert(r.Use(id) == Result::NoChange);
    }
    assert(r.Lit && r.Charge == 180.f);
    assert(r.Torch(true) == Result::Full && r.Has(Run::Spare));
    r.Drain(-100.f);
    r.Drain(std::numeric_limits<float>::quiet_NaN());
    assert(r.Charge == 180.f);
    r.Drain(40.f);
    assert(r.Torch(false) == Result::Light && !r.Lit);
    r.Drain(400.f);
    assert(r.Charge == 140.f);
    assert(r.Torch(false) == Result::Light && r.Lit);
    r.Drain(141.f);
    assert(!r.Lit && r.Charge == 0.f && r.Torch(false) == Result::Empty);
    assert(r.Torch(true) == Result::Reloaded && r.Lit && r.Charge == 180.f);
    assert(r.Torch(true) == Result::Empty && !r.Has(Run::Spare));
    assert(r.Use('b') == Result::Taken && r.Gone('b'));
    r.Drain(180.f);
    assert(r.Torch(true) == Result::Reloaded);
    assert(!r.Has(Run::Spare) && r.Gone('B') && r.Gone('b'));
}

void CheckPlaythroughs()
{
    Run fast;
    for (char id : std::string_view("LKFPGTDX"))
    {
        assert(fast.Objective() == id);
        fast.Drain(2.f);
        assert((fast.Use(id) == Result::Win) == (id == 'X'));
    }
    assert(!fast.Has(Run::Read) && fast.Charge > 0.f && fast.Memory.Phase == Phase::Recovery);

    Run slow;
    assert(!slow.Revisit() && slow.Memory.Phase == Phase::Stable);
    assert(slow.Use('P') == Result::NeedFuse);
    assert(slow.Use('G') == Result::NeedPanel);
    assert(slow.Use('D') == Result::NeedPower && slow.Use('T') == Result::NeedPower);
    assert(slow.Use('N') == Result::Note && slow.Has(Run::Read));
    assert(slow.Use('F') == Result::Taken && slow.Use('P') == Result::Taken);
    assert(slow.Use('P') == Result::NoChange && slow.Use('G') == Result::LampFirst);
    assert(slow.Use('L') == Result::Taken);
    for (int i = 0; i < 1200; ++i) slow.Drain(1.f);
    assert(!slow.Lit && slow.Charge == 0.f);
    assert(slow.Use('G') == Result::Powered && slow.Memory.Phase == Phase::Uneasy);
    assert(slow.Use('D') == Result::NeedCard);
    assert(slow.Revisit() && !slow.Revisit() && slow.Memory.Phase == Phase::Distorted);
    assert(slow.Use('G') == Result::NoChange && !slow.Revisit());
    assert(slow.Use('K') == Result::Taken && slow.Use('D') == Result::NeedLog);
    assert(slow.Use('T') == Result::Camera && slow.Use('T') == Result::Camera);
    assert(slow.Use('D') == Result::Unlocked && slow.Memory.Phase == Phase::Recovery);
    assert(slow.Use('D') == Result::NoChange && !slow.Revisit());
    assert(slow.Use('X') == Result::Win);
}

void CheckReachableStates()
{
    // Enumerate action orders, merging identical progression flags. Exhausting
    // the lamp before reloading makes replacement available for every spare.
    std::array<bool, 4096> reached{};
    std::queue<Run> pending;
    auto enqueue = [&](const Run& r)
    {
        assert(r.Flags >= 0 && r.Flags < static_cast<int>(reached.size()));
        if (!reached[r.Flags]) pending.push(r);
        reached[r.Flags] = true;
    };
    enqueue(Run{});
    int count = 0;
    while (!pending.empty())
    {
        Run r = pending.front();
        pending.pop();
        ++count;
        const bool open = r.Has(Run::Open);
        if (open) assert(r.Has(Run::Lamp | Run::Fuse | Run::Card | Run::Panel |
                               Run::Power | Run::Changed | Run::Feed));
        assert((r.Use('X') == Result::Win) == open);
        Run finish = r;
        for (int i = 0; i < 8; ++i)
        {
            const char id = finish.Objective();
            if (finish.Use(id) == Result::Win) break;
        }
        assert(finish.Use('X') == Result::Win);
        if (r.Has(Run::Power))
        {
            Run restored;
            assert(restored.Restore(1, r.Flags, r.Charge));
            assert(restored.Flags == r.Flags && restored.Charge == r.Charge && !restored.Lit);
            assert(restored.Memory.Phase == r.Memory.Phase && restored.Objective() == r.Objective());
            assert(restored.Revisit() == !r.Has(Run::Changed));
        }
        for (char id : std::string_view("LKFPGTDNBb"))
        {
            Run next = r;
            next.Use(id);
            enqueue(next);
        }
        Run revisit = r;
        revisit.Revisit();
        enqueue(revisit);
        r.Drain(180.f);
        r.Torch(true);
        enqueue(r);
    }

    // Valid checkpoint flags must correspond to an actual powered state.
    Run saved;
    for (int bits = 0; bits < static_cast<int>(reached.size()); ++bits)
        assert(saved.Restore(1, bits, 23.f) == (reached[bits] && (bits & Run::Power)));
    // Version 1 sample masks are literal so renumbering flags cannot silently
    // change the meaning of old checkpoint files.
    assert(saved.Restore(1, 1247, 0.f));
    assert(saved.Memory.Phase == Phase::Recovery && saved.Objective() == 'X');
    assert(saved.Use('X') == Result::Win && saved.Torch(false) == Result::Empty);
    constexpr int valid = 29; // lamp, fuse, panel, power
    assert(saved.Restore(1, valid, 123.f));
    assert(saved.Torch(false) == Result::Light);
    const auto reject = [&](int version, int bits, float charge)
    {
        assert(!saved.Restore(version, bits, charge));
        assert(saved.Flags == valid && saved.Charge == 123.f && saved.Lit);
        assert(saved.Memory.Phase == Phase::Uneasy);
    };
    reject(0, valid, 123.f);
    reject(2, valid, 123.f);
    reject(1, -1, 123.f);
    reject(1, valid | 4096, 123.f);
    reject(1, valid | Run::Open, 123.f);
    reject(1, valid, -1.f);
    reject(1, valid, 181.f);
    reject(1, valid, std::numeric_limits<float>::infinity());
    reject(1, valid, std::numeric_limits<float>::quiet_NaN());
    std::printf("PASS Run: %d reachable flag states, 4096 checkpoint masks\n", count);
}
}

int main()
{
    CheckLayout();
    CheckInventory();
    CheckPlaythroughs();
    CheckReachableStates();
    std::puts("PASS Run: sector, gate, inventory, fast/slow routes, distortion, save validation");
}
