#pragma once

#include <array>
#include <vector>
#include <random>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <utility>

constexpr int ROWS = 8;
constexpr int COLS = 10;

enum Bonus { NONE, BOMB, HAMMER, CHEST };

struct Tile {
    int color = -1;
    Bonus bonus = NONE;
};

struct Level {
    int moves;
    int target;
    int targetColor; // -1 = любой цвет
};

class Game {
public:
    Game();
    void startLevel(int level);
    bool swapTiles(int x1, int y1, int x2, int y2);
    bool useBomb(int x, int y);
    bool useHammer(int hammerX, int hammerY, int targetX, int targetY);
    bool openChest(int x, int y);
    bool skipChest(int x, int y);
    bool nextLevel();

    bool isWon() const { return won; }
    bool isLost() const { return lost; }
    int getScore() const { return score; }
    int getMoves() const { return moves; }
    int getCollected() const { return collected; }
    int getLevel() const { return currentLevel + 1; }
    int getTarget() const { return levels[currentLevel].target; }
    int getChestProgress() const { return chestProgress; }
    const Tile& getTile(int x, int y) const { return board[y][x]; }

private:
    using Pos = std::pair<int,int>;
    struct Match {
        std::vector<Pos> cells;
        Bonus reward = NONE;
        bool rectangle = false;
    };

    std::array<std::array<Tile,COLS>,ROWS> board{};
    // Цели снижены с учётом меньшего поля 10x8 и пяти цветов.
    std::array<Level,3> levels{{{30,18,-1},{25,22,1},{22,25,-1}}};
    std::mt19937 rng;
    int currentLevel=0, moves=0, score=0, collected=0, chestProgress=0;
    bool won=false, lost=false;

    int randomColor();
    bool inside(int x,int y) const;
    bool sameColor(int x1,int y1,int x2,int y2) const;
    void addCell(std::vector<Pos>& cells,int x,int y) const;
    std::vector<Match> findMatches() const;
    void processMatches(const std::vector<Match>& matches,int rewardX,int rewardY);
    void gravity();
    void settle();
    void checkGameState();
};
