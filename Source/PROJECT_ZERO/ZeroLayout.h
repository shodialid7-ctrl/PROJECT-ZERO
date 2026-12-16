#pragma once

namespace Zero
{
struct Cell { int X; int Y; };

// One tile = 200 cm. The game, line of travel tests and ECHO share this grid.
// S start, L lamp, N note, K card, F fuse, P panel, G generator, B spare,
// T terminal, R return sign, D gate, A wake line, H cover, M ECHO, W patrol, X airlock.
inline constexpr const char* Sector[] = {
    "#######################",
    "#....#...F..#.....#...#",
    "#..K.#......#..H..#..X#",
    "#....#..P.G.#..##.#...#",
    "##..##..##..#..##...#.#",
    "#..N.#..##..#..####.#.#",
    "#S.L...R....D.A...M...#",
    "#...T#..##..#..####.#.#",
    "####.#..##..#..#....#.#",
    "#....#...b..#..#.##.#.#",
    "#..B...H....#....W..#.#",
    "#....#......#.........#",
    "#######################"
};
inline constexpr int Width = 23;
inline constexpr int Height = sizeof(Sector) / sizeof(*Sector);
inline constexpr float Tile = 200.f;

constexpr Cell Find(char id)
{
    for (int y = 0; y < Height; ++y)
        for (int x = 0; x < Width; ++x)
            if (Sector[y][x] == id) return {x, y};
    return {-1, -1};
}
}
