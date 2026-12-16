#include "../Source/PROJECT_ZERO/ZeroEcho.h"
#include "../Source/PROJECT_ZERO/ZeroLayout.h"
#include <cassert>
#include <cstdio>
#include <limits>

using Zero::Echo;
using Zero::EPhase;

namespace
{
constexpr const char* Lane[] = { ".....D..." };
constexpr float Frame = 0.05f;

void Tick(Echo& e, bool sees = false, bool hears = false, float target = 8.f, bool open = true)
{
    e.Step(Frame, true, sees, hears, target, 0, Lane, 9, 1, open, 3, 0);
}

void CheckPatrol()
{
    Echo e;
    e.Reset(1, 0);
    e.Step(Frame, false, true, true, 7, 0, Lane, 9, 1, true, 3, 0);
    assert(e.Phase == EPhase::Dormant && e.X == 1.f);
    for (int i = 0; i < 20; ++i) Tick(e);
    assert(e.Phase == EPhase::Patrol && std::abs(e.X - 1.8f) < 0.001f);
    for (int i = 0; i < 40; ++i) Tick(e);
    assert(e.X < 3.f && e.X > 2.f);
    e.Reset(0, 0);
    Tick(e, true, true);
    assert(e.Phase == EPhase::Chase && std::abs(e.X - 0.09f) < 0.001f);
    Tick(e, false, true);
    assert(e.Phase == EPhase::Investigate);
    e.Reset(1, 0);
    Tick(e);
    assert(e.Phase == EPhase::Patrol && e.X > 1.f);
}

void CheckPerception()
{
    Echo e;
    Tick(e, true, false, 2.f);
    Echo other = e;
    bool searched = false, returned = false;
    for (int i = 0; i < 190; ++i)
    {
        // Different real positions, identical sensor history: trajectories must match.
        Tick(e, false, false, 0.f);
        Tick(other, false, false, 8.f);
        assert(e.X == other.X && e.Y == other.Y && e.Phase == other.Phase);
        if (i == 0) assert(e.Phase == EPhase::Search);
        searched |= e.Phase == EPhase::Search && e.X > 2.f;
        returned |= e.Phase == EPhase::Return;
    }
    assert(searched && returned && e.Phase == EPhase::Patrol);
    e.Reset(0, 0);
    Tick(e, false, true, 1.5f);
    assert(e.Phase == EPhase::Investigate);
    for (int i = 0; i < 30; ++i) Tick(e);
    assert(e.Phase == EPhase::Search);
    Tick(e, true, true, 0);
    assert(e.Phase == EPhase::Chase);
}

void CheckDoor()
{
    Echo e;
    e.Reset(4, 0);
    Tick(e, false, true, 8.f, false);
    assert(e.X == 4.f && e.Phase == EPhase::Search);
    for (int i = 0; i < 130; ++i) Tick(e, false, false, 8.f, false);
    assert(e.Phase == EPhase::Patrol && e.X < 5.f);

    e.Reset(4, 0);
    for (int i = 0; i < 12; ++i) Tick(e, true);
    assert(e.X > 5.f && e.X < 5.5f);
    for (int i = 0; i < 12; ++i) Tick(e, true, false, 8.f, false);
    assert(e.X < 4.5f);
    for (int i = 0; i < 80; ++i) Tick(e, true, false, 8.f, true);
    assert(e.X == 8.f);

    constexpr const char* cover[] = {"..H.."};
    e.Reset(0, 0);
    for (int i=0; i<120; ++i)
        e.Step(Frame, true, true, false, 4, 0, cover, 5, 1, true, 4, 0);
    assert(e.X < 1.5f);
    constexpr const char* detour[] = {"#####", "#.D.#", "#.#.#", "#...#", "#####"};
    e.Reset(1, 1);
    for (int i = 0; i < 100; ++i)
    {
        const float oldX = e.X, oldY = e.Y;
        e.Step(Frame, true, true, false, 3, 1, detour, 5, 5, false, 1, 1);
        assert(detour[static_cast<int>(e.Y + .5f)][static_cast<int>(e.X + .5f)] == '.');
        assert(oldX == e.X || oldY == e.Y);
    }
    assert(e.X == 3.f && e.Y == 1.f);
}

void CheckSector()
{
    constexpr auto spawn = Zero::Find('M');
    constexpr auto waypoint = Zero::Find('W');
    constexpr auto start = Zero::Find('S');
    Echo e;
    e.Reset(spawn.X, spawn.Y);
    auto walk = [&](bool sees, bool open)
    {
        e.Step(Frame, true, sees, false, static_cast<float>(start.X), static_cast<float>(start.Y),
               Zero::Sector, Zero::Width, Zero::Height, open, waypoint.X, waypoint.Y);
        const int x = static_cast<int>(e.X + .5f), y = static_cast<int>(e.Y + .5f);
        assert(x >= 0 && x < Zero::Width && y >= 0 && y < Zero::Height);
        const char cell = Zero::Sector[y][x];
        assert(cell != '#' && cell != 'H' && (open || cell != 'D'));
    };
    bool visited = false;
    for (int i = 0; i < 1000 && !visited; ++i)
    {
        walk(false, false);
        visited = e.X == static_cast<float>(waypoint.X) && e.Y == static_cast<float>(waypoint.Y);
    }
    assert(visited);
    // Inject a stimulus across the barrier to test reachability, independent of UE sight.
    for (int i = 0; i < 500; ++i) walk(true, false);
    assert(e.X > static_cast<float>(Zero::Find('D').X));
    for (int i = 0; i < 500; ++i) walk(true, true);
    assert(e.X == static_cast<float>(start.X) && e.Y == static_cast<float>(start.Y));
}

void CheckInvalidInputs()
{
    Echo e;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    for (float dt : {0.f, -1.f, nan})
        e.Step(dt, true, true, true, 4, 0, Lane, 9, 1, true, 3, 0);
    e.Step(Frame, true, true, true, 4, 0, nullptr, 9, 1, true, 3, 0);
    e.Step(Frame, true, true, true, 4, 0, Lane, 0, 1, true, 3, 0);
    assert(e.X == 0.f && e.Phase == EPhase::Dormant);
    e.Step(20.f, true, true, true, 4, 0, Lane, 9, 1, true, 3, 0);
    assert(e.X > 0.f && e.X <= 0.181f);
    e.Reset(0, 0);
    Tick(e, true, false, nan);
    Tick(e, false, true, -1);
    Tick(e, true, true, 9);
    Tick(e, true, true, 5, false);
    assert(e.Phase == EPhase::Patrol);
}
}

int main()
{
    CheckPatrol();
    CheckPerception();
    CheckDoor();
    CheckInvalidInputs();
    CheckSector();
    std::puts("PASS Echo: patrol, perception, search, pursuit, door detour, input guards, sector routing");
}
