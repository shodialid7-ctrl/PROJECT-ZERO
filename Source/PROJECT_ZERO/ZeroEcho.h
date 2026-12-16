#pragma once
#include "ZeroFloat.h"

#include <cmath>
#include <cstddef>
#include <vector>

namespace Zero
{
enum class EPhase { Dormant, Patrol, Investigate, Search, Chase, Return };

// Tile centres are integers. The world owns visibility, sound emission and contact.
struct Echo
{
    EPhase Phase = EPhase::Dormant;
    float X = 0.f, Y = 0.f;

    void Reset(int x, int y)
    {
        Phase = EPhase::Dormant;
        X = HomeX = LastClearX = static_cast<float>(x);
        Y = HomeY = LastClearY = static_cast<float>(y);
        HeadingHome = false;
    }

    void Step(float dt, bool active, bool sees, bool hears, float playerX, float playerY,
              const char* const* grid, int width, int height, bool doorOpen, int patrolX, int patrolY)
    {
        if (!active)
        {
            Phase = EPhase::Dormant;
            return;
        }
        if (!Finite(dt) || !Finite(playerX) || !Finite(playerY) || dt <= 0.f || !grid || width < 1 || height < 1 ||
            width > 512 || height > 512) return;
        if (dt > 0.1f) dt = 0.1f;

        const Map map{grid, width, height, doorOpen};
        if (!map.InBounds(X, Y)) return;
        const int x = RoundTile(X), y = RoundTile(Y);
        if (map.Cell(x, y) < 0)
        {
            // If a door closes mid-crossing, back out on the side we entered from.
            if (grid[y] && grid[y][x] == 'D' && map.At(LastClearX, LastClearY) >= 0)
                Move(LastClearX, LastClearY, 1.8f * dt);
            return;
        }
        if (grid[y][x] != 'D')
        {
            LastClearX = static_cast<float>(x);
            LastClearY = static_cast<float>(y);
        }

        if (Phase == EPhase::Dormant) Phase = EPhase::Patrol;
        if ((sees || hears) && map.At(playerX, playerY) >= 0)
        {
            // The only place that samples the player's position.
            AimX = playerX;
            AimY = playerY;
            Phase = sees ? EPhase::Chase : EPhase::Investigate;
        }
        else if (Phase == EPhase::Chase)
        {
            BeginSearch();
        }
        if (Phase == EPhase::Search)
        {
            SearchSeconds -= dt;
            if (SearchSeconds <= 0.f) Phase = EPhase::Return;
        }
        if (Phase == EPhase::Patrol || Phase == EPhase::Return)
        {
            const bool toBase = HeadingHome || Phase == EPhase::Return;
            AimX = toBase ? HomeX : static_cast<float>(patrolX);
            AimY = toBase ? HomeY : static_cast<float>(patrolY);
        }

        const float speed = Phase == EPhase::Chase ? 1.8f :
                            Phase == EPhase::Investigate ? 1.2f : 0.8f;
        const int here = map.Cell(x, y);
        const int next = NextTile(map, here, map.At(AimX, AimY));
        if (next >= 0 && next != here)
        {
            // Centre on the corridor before turning, never cut a corner diagonally.
            const int nx = next % width, ny = next / width;
            const float cx = static_cast<float>(x), cy = static_cast<float>(y);
            if ((nx != x && Y != cy) || (ny != y && X != cx))
                Move(cx, cy, speed * dt);
            else
                Move(static_cast<float>(nx), static_cast<float>(ny), speed * dt);
            return;
        }
        if (next == here && !Move(AimX, AimY, speed * dt)) return;

        // Arrived or blocked. A closed path is retried while a stimulus is fresh.
        if (Phase == EPhase::Investigate) BeginSearch();
        else if (Phase == EPhase::Search && next == here && !CheckedNearby)
        {
            CheckedNearby = true;
            for (const auto& offset : Neighbours)
            {
                if (map.Cell(x + offset[0], y + offset[1]) < 0) continue;
                AimX = static_cast<float>(x + offset[0]);
                AimY = static_cast<float>(y + offset[1]);
                break;
            }
        }
        else if (Phase == EPhase::Return)
        {
            Phase = EPhase::Patrol;
            HeadingHome = false;
        }
        else if (Phase == EPhase::Patrol) HeadingHome = !HeadingHome;
    }

private:
    static constexpr int Neighbours[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    static int RoundTile(float n) { return static_cast<int>(n + 0.5f); }

    struct Map
    {
        const char* const* Rows;
        int Width, Height;
        bool Open;

        bool InBounds(float x, float y) const
        {
            return x >= -0.5f && y >= -0.5f && x < static_cast<float>(Width) - 0.5f &&
                   y < static_cast<float>(Height) - 0.5f;
        }

        int Cell(int x, int y) const
        {
            if (x < 0 || y < 0 || x >= Width || y >= Height || !Rows[y]) return -1;
            const char c = Rows[y][x];
            return c == '#' || c == 'H' || (!Open && c == 'D') ? -1 : y * Width + x;
        }

        int At(float x, float y) const
        {
            return InBounds(x, y) ? Cell(RoundTile(x), RoundTile(y)) : -1;
        }
    };

    float HomeX = 0.f, HomeY = 0.f, LastClearX = 0.f, LastClearY = 0.f;
    float AimX = 0.f, AimY = 0.f, SearchSeconds = 0.f;
    bool HeadingHome = false, CheckedNearby = false;
    std::vector<int> Previous, Queue;

    void BeginSearch()
    {
        Phase = EPhase::Search;
        SearchSeconds = 4.5f;
        CheckedNearby = false;
    }

    bool Move(float x, float y, float amount)
    {
        const float dx = x - X, dy = y - Y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= amount)
        {
            X = x;
            Y = y;
            return true;
        }
        X += dx * (amount / distance);
        Y += dy * (amount / distance);
        return false;
    }

    // Reverse BFS on the small demo grid. Recompute against this frame's door state.
    int NextTile(const Map& map, int from, int goal)
    {
        if (goal < 0 || goal == from) return goal;
        Previous.assign(map.Width * map.Height, -1);
        Queue.clear();
        Queue.push_back(goal);
        Previous[goal] = goal;
        for (std::size_t i = 0; i < Queue.size(); ++i)
        {
            const int node = Queue[i];
            for (const auto& offset : Neighbours)
            {
                const int cell = map.Cell(node % map.Width + offset[0], node / map.Width + offset[1]);
                if (cell == from) return node;
                if (cell < 0 || Previous[cell] >= 0) continue;
                Previous[cell] = node;
                Queue.push_back(cell);
            }
        }
        return -1;
    }
};
}
