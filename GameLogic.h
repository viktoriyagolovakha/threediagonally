#pragma once

#include <array>
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>
#include <utility>
#include <cstdint>

constexpr int ROWS = 8;
constexpr int COLS = 10;

enum Bonus { NONE, BOMB, HAMMER, CHEST, BRUSH };

struct Tile {
    int color = -1;
    Bonus bonus = NONE;
    std::uint64_t id = 0; // уникальный идентификатор конкретной фишки
};

struct BonusCreation {
    std::uint64_t tileId;
    std::vector<std::uint64_t> sourceIds;
};

struct Level {
    int moves;
    std::array<int,5> targets; // требуемое количество фишек каждого цвета
};

class Game {
public:
    Game();
    void startLevel(int level);
    bool swapTiles(int x1, int y1, int x2, int y2);
    bool resolvePendingSwap();
    bool useBomb(int x, int y);
    bool moveBomb(int bombX, int bombY, int targetX, int targetY);
    bool useHammer(int hammerX, int hammerY, int targetX, int targetY);
    bool useBrush(int brushX, int brushY, int targetX, int targetY, int color);
    bool resolveBrush();
    bool resolvePendingMatches();
    bool openChest(int x, int y);
    bool skipChest(int x, int y);
    bool nextLevel();

    bool isWon() const { return won; }
    bool isLost() const { return lost; }
    int getScore() const { return score; }
    int getMoves() const { return moves; }
    int getCollected() const { return collected; }
    int getCollectedColor(int color) const { return color>=0 && color<5 ? collectedByColor[color] : 0; }
    int getLevel() const { return currentLevel + 1; }
    int getTarget() const;
    int getLevelTarget(int level) const;
    int getLevelMoves(int level) const { return level>=0 && level<static_cast<int>(levels.size()) ? levels[level].moves : 0; }
    int getLevelTargetColor(int) const { return -2; } // цели задаются отдельно для цветов
    int getLevelColorTarget(int level, int color) const { return level>=0 && level<static_cast<int>(levels.size()) && color>=0 && color<5 ? levels[level].targets[color] : 0; }
    int getColorTarget(int color) const { return getLevelColorTarget(currentLevel, color); }
    int getLastChestReward() const { return lastChestReward; }
    const std::vector<BonusCreation>& getBonusCreations() const { return bonusCreations; }
    const Tile& getTile(int x, int y) const;

private:
    using Pos = std::pair<int,int>;
    struct Match {
        std::vector<Pos> cells;
        Bonus reward = NONE;
    };

    std::array<std::array<Tile,COLS>,ROWS> board{};
    // Цели по двум цветам на каждом уровне.
    // Цвета: 0 красный, 1 синий, 2 зелёный, 3 жёлтый, 4 фиолетовый.
    std::array<Level,5> levels{{
        // Постепенно повышаем сложность: больше фишек нужно собрать,
        // а количество доступных ходов уменьшается от уровня к уровню.
        {30, {{30,35,0,0,0}}},
        {31, {{0,0,35,40,0}}},
        {29, {{40,0,0,0,45}}},
        {27, {{45,0,0,50,0}}},
        {25, {{0,50,0,0,55}}}
    }};
    std::mt19937 rng;
    int currentLevel=0, moves=0, score=0, collected=0;
    std::array<int,5> collectedByColor{};
    bool won=false, lost=false;
    int lastChestReward=-1; // 0: -1 ход, 1: -3 хода, 2: -100 очков, 3: +250 очков, 4: +3 хода, 5: +1 ход
    std::uint64_t nextTileId = 1;
    std::vector<BonusCreation> bonusCreations;
    bool pendingSwap = false;
    bool pendingSwapValid = false;
    bool pendingBrush = false;
    bool pendingCascadeCheck = false;
    int pendingBrushX = 0, pendingBrushY = 0;
    int pendingRewardX = 0, pendingRewardY = 0;
    int pendingSwapX = 0, pendingSwapY = 0;
    bool pendingSwapRequireCell = false;
    int pendingSwapMatchX = 0, pendingSwapMatchY = 0;

    int randomColor();
    Tile makeTile(int color, Bonus bonus = NONE);
    bool canPlay() const;
    bool inside(int x,int y) const;
    bool sameColor(int x1,int y1,int x2,int y2, std::uint64_t matchableBonusId = 0) const;
    void addCell(std::vector<Pos>& cells,int x,int y) const;
    std::vector<Match> findMatches(std::uint64_t matchableBonusId = 0) const;
    void processMatches(const std::vector<Match>& matches,int rewardX,int rewardY);
    void gravity();
    void settle();
    void checkGameState();
    void detonateBomb(int x, int y);
};
