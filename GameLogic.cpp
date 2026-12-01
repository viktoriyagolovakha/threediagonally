#include "GameLogic.h"

namespace {
std::mt19937 makeBoardGenerator() {
    std::random_device entropy;
    std::array<std::random_device::result_type, 8> seeds{};
    std::generate(seeds.begin(), seeds.end(), [&entropy] { return entropy(); });
    std::seed_seq seed(seeds.begin(), seeds.end());
    return std::mt19937(seed);
}
}

Game::Game() : rng(makeBoardGenerator()) {
    startLevel(0);
}

int Game::randomColor() {
    return std::uniform_int_distribution<int>(0,4)(rng);
}

Tile Game::makeTile(int color, Bonus bonus) {
    return Tile{color, bonus, nextTileId++};
}

bool Game::inside(int x,int y) const {
    return x>=0 && x<COLS && y>=0 && y<ROWS;
}

const Tile& Game::getTile(int x, int y) const {
    static constexpr Tile empty{};
    return inside(x, y) ? board[y][x] : empty;
}

bool Game::canPlay() const {
    return !won && !lost && moves > 0 && !pendingSwap && !pendingBrush && !pendingCascadeCheck;
}

bool Game::sameColor(int x1,int y1,int x2,int y2, std::uint64_t matchableBonusId) const {
    if (!inside(x1,y1) || !inside(x2,y2)) return false;
    const Tile& a = board[y1][x1];
    const Tile& b = board[y2][x2];
    const bool aCanMatch = a.bonus == NONE || (matchableBonusId != 0 && a.id == matchableBonusId);
    const bool bCanMatch = b.bonus == NONE || (matchableBonusId != 0 && b.id == matchableBonusId);
    return a.color >= 0 && a.color == b.color && aCanMatch && bCanMatch;
}

void Game::addCell(std::vector<Pos>& cells,int x,int y) const {
    Pos p{x,y};
    if(std::find(cells.begin(),cells.end(),p)==cells.end())
        cells.push_back(p);
}

void Game::startLevel(int level) {
    if(level<0 || level>=static_cast<int>(levels.size())) return;
    currentLevel=level;
    pendingSwap=false;
    pendingSwapValid=false;
    pendingSwapRequireCell=false;
    pendingBrush=false;
    pendingCascadeCheck=false;
    bonusCreations.clear();
    moves=levels[level].moves;
    score=collected=0;
    collectedByColor.fill(0);
    won=lost=false;
    lastChestReward=-1;

    // Стартовое поле должно быть без готовых комбинаций и хотя бы
    // с одним доступным обменом, который создаёт комбинацию.
    do {
        for(int y=0;y<ROWS;y++)
            for(int x=0;x<COLS;x++)
                board[y][x]=makeTile(randomColor(),NONE);
    } while(!findMatches().empty() || !hasPossibleMove());
}

int Game::getTarget() const {
    int total=0;
    for(int amount: levels[currentLevel].targets) total+=amount;
    return total;
}

int Game::getLevelTarget(int level) const {
    if(level<0 || level>=static_cast<int>(levels.size())) return 0;
    int total=0;
    for(int amount: levels[level].targets) total+=amount;
    return total;
}

std::vector<Game::Match> Game::findMatches(std::uint64_t matchableBonusId) const {
    std::vector<Match> result;

    // Диагональные тройки в обоих направлениях.
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        if(x+2<COLS && y+2<ROWS &&
           sameColor(x,y,x+1,y+1, matchableBonusId) && sameColor(x,y,x+2,y+2, matchableBonusId)) {
            Match m; m.cells={{x,y},{x+1,y+1},{x+2,y+2}};
            result.push_back(m);
        }
        if(x+2<COLS && y-2>=0 &&
           sameColor(x,y,x+1,y-1, matchableBonusId) && sameColor(x,y,x+2,y-2, matchableBonusId)) {
            Match m; m.cells={{x,y},{x+1,y-1},{x+2,y-2}};
            result.push_back(m);
        }
    }

    // Квадрат 2x2 -> бомба.
    for(int y=0;y<ROWS-1;y++) for(int x=0;x<COLS-1;x++) {
        if(sameColor(x,y,x+1,y, matchableBonusId) && sameColor(x,y,x,y+1, matchableBonusId) &&
           sameColor(x,y,x+1,y+1, matchableBonusId)) {
            Match m; m.reward=BOMB;
            m.cells={{x,y},{x+1,y},{x,y+1},{x+1,y+1}};
            result.push_back(m);
        }
    }

    // Четыре одинаковые фишки по диагонали -> молоток.
    // Горизонтальные и вертикальные четвёрки молоток больше не создают.
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        if(x+3<COLS && y+3<ROWS &&
           sameColor(x,y,x+1,y+1, matchableBonusId) &&
           sameColor(x,y,x+2,y+2, matchableBonusId) &&
           sameColor(x,y,x+3,y+3, matchableBonusId)) {
            Match m; m.reward=HAMMER;
            for(int i=0;i<4;i++) m.cells.push_back({x+i,y+i});
            result.push_back(m);
        }
        if(x+3<COLS && y-3>=0 &&
           sameColor(x,y,x+1,y-1, matchableBonusId) &&
           sameColor(x,y,x+2,y-2, matchableBonusId) &&
           sameColor(x,y,x+3,y-3, matchableBonusId)) {
            Match m; m.reward=HAMMER;
            for(int i=0;i<4;i++) m.cells.push_back({x+i,y-i});
            result.push_back(m);
        }
    }

    // Г-образная комбинация 3x3: две стороны по три клетки, общая угловая клетка одна.
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        if(x+2<COLS && y+2<ROWS && sameColor(x,y,x+1,y, matchableBonusId) && sameColor(x,y,x+2,y, matchableBonusId) && sameColor(x,y,x,y+1, matchableBonusId) && sameColor(x,y,x,y+2, matchableBonusId)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x+1,y},{x+2,y},{x,y+1},{x,y+2}}; result.push_back(m); }
        if(x-2>=0 && y+2<ROWS && sameColor(x,y,x-1,y, matchableBonusId) && sameColor(x,y,x-2,y, matchableBonusId) && sameColor(x,y,x,y+1, matchableBonusId) && sameColor(x,y,x,y+2, matchableBonusId)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x-1,y},{x-2,y},{x,y+1},{x,y+2}}; result.push_back(m); }
        if(x+2<COLS && y-2>=0 && sameColor(x,y,x+1,y, matchableBonusId) && sameColor(x,y,x+2,y, matchableBonusId) && sameColor(x,y,x,y-1, matchableBonusId) && sameColor(x,y,x,y-2, matchableBonusId)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x+1,y},{x+2,y},{x,y-1},{x,y-2}}; result.push_back(m); }
        if(x-2>=0 && y-2>=0 && sameColor(x,y,x-1,y, matchableBonusId) && sameColor(x,y,x-2,y, matchableBonusId) && sameColor(x,y,x,y-1, matchableBonusId) && sameColor(x,y,x,y-2, matchableBonusId)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x-1,y},{x-2,y},{x,y-1},{x,y-2}}; result.push_back(m); }
    }

    // Пять одинаковых фишек подряд в любом направлении -> сундук.
    const int directions[4][2]={{1,0},{0,1},{1,1},{1,-1}};
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        for(const auto& direction:directions) {
            const int dx=direction[0], dy=direction[1];
            const int endX=x+4*dx, endY=y+4*dy;
            if(!inside(endX,endY)) continue;
            bool ok=true;
            for(int i=1;i<5;i++)
                if(!sameColor(x,y,x+i*dx,y+i*dy, matchableBonusId)) ok=false;
            if(ok) {
                Match m; m.reward=CHEST;
                for(int i=0;i<5;i++) m.cells.push_back({x+i*dx,y+i*dy});
                result.push_back(m);
            }
        }
    }
    return result;
}


// Проверяет все обмены соседних клеток по тем же правилам, что и игровой ход.
// Для обмена обычной фишки с молотком/сундуком учитывается именно клетка,
// в которую переместилась обычная фишка.
bool Game::hasPossibleMove() {
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            const Pos neighbors[2] = {{x + 1, y}, {x, y + 1}};
            for (const auto& [nx, ny] : neighbors) {
                if (!inside(nx, ny)) continue;

                const Tile first = board[y][x];
                const Tile second = board[ny][nx];
                std::swap(board[y][x], board[ny][nx]);

                auto matches = findMatches();
                bool requireOrdinaryCell = false;
                Pos ordinaryCell{};
                if ((first.bonus == HAMMER || first.bonus == CHEST) && second.bonus == NONE) {
                    requireOrdinaryCell = true;
                    ordinaryCell = {x, y};
                } else if ((second.bonus == HAMMER || second.bonus == CHEST) && first.bonus == NONE) {
                    requireOrdinaryCell = true;
                    ordinaryCell = {nx, ny};
                }

                if (requireOrdinaryCell) {
                    matches.erase(
                        std::remove_if(matches.begin(), matches.end(), [&](const Match& match) {
                            return std::find(match.cells.begin(), match.cells.end(), ordinaryCell) == match.cells.end();
                        }), matches.end());
                }

                std::swap(board[y][x], board[ny][nx]);
                if (!matches.empty()) return true;
            }
        }
    }
    return false;
}

void Game::reshuffleIfNoMoves() {
    if (!findMatches().empty() || hasPossibleMove()) return;

    // Перемешиваем существующие плитки целиком: бонусы и их уникальные ID
    // сохраняются, но их позиции на поле могут измениться.
    std::vector<Tile> tiles;
    tiles.reserve(ROWS * COLS);
    for (const auto& row : board)
        for (const auto& tile : row)
            tiles.push_back(tile);

    do {
        std::shuffle(tiles.begin(), tiles.end(), rng);
        std::size_t index = 0;
        for (int y = 0; y < ROWS; ++y)
            for (int x = 0; x < COLS; ++x)
                board[y][x] = tiles[index++];
    } while (!findMatches().empty() || !hasPossibleMove());
}

void Game::processMatches(const std::vector<Match>& matches,int rewardX,int rewardY) {
    std::vector<Pos> cells;
    const Match* bonusMatch = nullptr;

    // Обрабатываем одну бонусную комбинацию за волну: соседние фишки,
    // не входящие в её точную форму, остаются на поле.
    auto priority = [](Bonus bonus) {
        switch (bonus) {
            case CHEST: return 5;
            case BRUSH: return 4;
            case BOMB: return 3;
            case HAMMER: return 2;
            default: return 0;
        }
    };
    for (const auto& match : matches) {
        if (match.reward == NONE || match.cells.empty()) continue;
        if (!bonusMatch || priority(match.reward) > priority(bonusMatch->reward))
            bonusMatch = &match;
    }

    Bonus reward = bonusMatch ? bonusMatch->reward : NONE;
    if (bonusMatch) {
        for (auto [x,y] : bonusMatch->cells)
            addCell(cells, x, y);
        rewardX = bonusMatch->cells.back().first;
        rewardY = bonusMatch->cells.back().second;
    } else {
        for (const auto& match : matches)
            for (auto [x,y] : match.cells)
                addCell(cells, x, y);
    }

    std::vector<std::uint64_t> sourceIds;
    if (bonusMatch) {
        for (auto [x,y] : bonusMatch->cells) {
            const auto id = board[y][x].id;
            if (std::find(sourceIds.begin(), sourceIds.end(), id) == sourceIds.end())
                sourceIds.push_back(id);
        }
    }

    for (auto [x,y] : cells) {
        int c = board[y][x].color;
        if (c >= 0) {
            collected++;
            collectedByColor[c]++;
            score += 10;
        }
        board[y][x] = Tile{};
    }

    if (reward != NONE && inside(rewardX,rewardY)) {
        board[rewardY][rewardX] = makeTile(randomColor(), reward);
        bonusCreations.push_back({board[rewardY][rewardX].id, std::move(sourceIds)});
    }
}

void Game::gravity() {
    for(int x=0;x<COLS;x++) {
        int write=ROWS-1;
        for(int y=ROWS-1;y>=0;y--) {
            if(board[y][x].color>=0 || board[y][x].bonus!=NONE) {
                if(write!=y) board[write][x]=board[y][x];
                --write;
            }
        }
        while(write>=0) board[write--][x]=makeTile(randomColor(),NONE);
    }
}

void Game::settle() {
    // Update the logical board by one gravity step only. Match detection is
    // deliberately deferred until the interface finishes animating this fall.
    gravity();
    pendingCascadeCheck = true;
}

bool Game::resolvePendingMatches() {
    if (!pendingCascadeCheck) return false;

    pendingCascadeCheck = false;
    const auto matches = findMatches();
    if (matches.empty()) {
        checkGameState();
        // Если уровень ещё продолжается, но ни один соседний обмен
        // не может собрать комбинацию, перемешиваем фишки.
        if (!won && !lost)
            reshuffleIfNoMoves();
        return false;
    }

    processMatches(matches, COLS / 2, 0);
    // Remove this wave, apply gravity once, then wait for its fall animation
    // before checking for another cascade.
    gravity();
    pendingCascadeCheck = true;
    return true;
}

void Game::checkGameState() {
    won=true;
    for(int color=0;color<5;color++)
        if(collectedByColor[color] < levels[currentLevel].targets[color])
            won=false;
    lost=(moves<=0 && !won);
}

bool Game::swapTiles(int x1,int y1,int x2,int y2) {
    if(!canPlay() || !inside(x1,y1) || !inside(x2,y2))
        return false;
    if(std::abs(x1-x2)+std::abs(y1-y2)!=1) return false;

    bonusCreations.clear();
    // При обмене обычной фишки с молотком/сундуком проверяем именно
    // обычную фишку в её новой клетке. Сам бонус не становится участником
    // комбинации только потому, что его передвинули.
    const Tile& first = board[y1][x1];
    const Tile& second = board[y2][x2];
    pendingSwapRequireCell = false;
    if ((first.bonus == HAMMER || first.bonus == CHEST) && second.bonus == NONE) {
        pendingSwapRequireCell = true;
        pendingSwapMatchX = x1; // обычная фишка переедет сюда
        pendingSwapMatchY = y1;
    } else if ((second.bonus == HAMMER || second.bonus == CHEST) && first.bonus == NONE) {
        pendingSwapRequireCell = true;
        pendingSwapMatchX = x2; // обычная фишка переедет сюда
        pendingSwapMatchY = y2;
    }

    std::swap(board[y1][x1],board[y2][x2]);
    auto candidateMatches = findMatches();
    if (pendingSwapRequireCell) {
        candidateMatches.erase(
            std::remove_if(candidateMatches.begin(), candidateMatches.end(), [this](const Match& match) {
                return std::find(match.cells.begin(), match.cells.end(), Pos{pendingSwapMatchX, pendingSwapMatchY}) == match.cells.end();
            }), candidateMatches.end());
    }
    pendingSwapValid = !candidateMatches.empty();
    if (pendingSwapValid) --moves;
    pendingSwap = true;
    pendingSwapX = x1;
    pendingSwapY = y1;
    pendingRewardX = x2;
    pendingRewardY = y2;
    return true;
}

bool Game::resolvePendingSwap() {
    if (!pendingSwap) return false;
    pendingSwap = false;
    if (!pendingSwapValid) {
        std::swap(board[pendingRewardY][pendingRewardX], board[pendingSwapY][pendingSwapX]);
        pendingSwapValid = false;
        pendingSwapRequireCell = false;
        checkGameState();
        return false;
    }
    pendingSwapValid = false;
    auto matches = findMatches();
    if (pendingSwapRequireCell) {
        matches.erase(
            std::remove_if(matches.begin(), matches.end(), [this](const Match& match) {
                return std::find(match.cells.begin(), match.cells.end(), Pos{pendingSwapMatchX, pendingSwapMatchY}) == match.cells.end();
            }), matches.end());
    }
    pendingSwapRequireCell = false;
    if (!matches.empty()) {
        processMatches(matches, pendingRewardX, pendingRewardY);
        settle();
    } else {
        checkGameState();
    }
    return true;
}

bool Game::useBomb(int x,int y) {
    if(!canPlay() || !inside(x,y) ||
       board[y][x].bonus!=BOMB) return false;

    --moves;
    detonateBomb(x,y);
    return true;
}

bool Game::moveBomb(int bombX,int bombY,int targetX,int targetY) {
    if(!canPlay() || !inside(bombX,bombY) ||
       !inside(targetX,targetY) || board[bombY][bombX].bonus!=BOMB ||
       std::abs(bombX-targetX)+std::abs(bombY-targetY)!=1) return false;

    std::swap(board[bombY][bombX],board[targetY][targetX]);
    --moves;
    detonateBomb(targetX,targetY);
    return true;
}

void Game::detonateBomb(int x,int y) {
    bonusCreations.clear();

    std::vector<Pos> cells;

    // Взрыв поражает квадрат 3x3 вокруг бомбы.
    for(int dy=-1;dy<=1;dy++) {
        for(int dx=-1;dx<=1;dx++) {
            if(inside(x+dx,y+dy)) addCell(cells,x+dx,y+dy);
        }
    }

    for(auto [cx,cy]:cells) {

        // Соседние бонусы не уничтожаем.
        // Но активированную бомбу обязательно удаляем.
        if(cx != x || cy != y) {
            if(board[cy][cx].bonus != NONE) {
                continue;
            }
        }

        int c = board[cy][cx].color;

        if(c >= 0) {
            collected++;
            collectedByColor[c]++;
            score += 10;
        }

        // Удаляем клетку.
        board[cy][cx] = Tile{};
    }

    score += 50;

    settle();
}

bool Game::useHammer(int hx,int hy,int tx,int ty) {
    if(!canPlay() || !inside(hx,hy) || !inside(tx,ty) ||
   (hx==tx && hy==ty) ||
   board[hy][hx].bonus!=HAMMER ||
   board[ty][tx].bonus!=NONE) return false;

    bonusCreations.clear();
    --moves;
    int c=board[ty][tx].color;
    if(c>=0) {
        collected++;
        collectedByColor[c]++;
        score+=10;
    }
    board[ty][tx]=Tile{};
    board[hy][hx]=Tile{};
    settle();
    return true;
}

bool Game::useBrush(int bx,int by,int tx,int ty,int color) {
    if(!canPlay() || !inside(bx,by) || !inside(tx,ty) ||
       (bx==tx && by==ty) || color<0 || color>4 ||
       board[by][bx].bonus!=BRUSH || board[ty][tx].color<0 || board[ty][tx].bonus!=NONE ||
       board[ty][tx].color==color) return false;
    bonusCreations.clear();
    --moves;
    board[by][bx]=Tile{};
    board[ty][tx].color=color;
    pendingBrush=true;
    pendingBrushX=tx;
    pendingBrushY=ty;
    return true;
}

bool Game::resolveBrush() {
    if (!pendingBrush) return false;
    pendingBrush=false;
    auto matches=findMatches();
    if(!matches.empty()) processMatches(matches,pendingBrushX,pendingBrushY);
    settle();
    return true;
}

bool Game::openChest(int x,int y) {
    if(!canPlay() || !inside(x,y) ||
       board[y][x].bonus!=CHEST) return false;

    // Use the game's already-seeded generator. Creating a fresh random_device
    // for every chest can throw on some systems and is unnecessary here.
    const int reward = std::uniform_int_distribution<int>(0,5)(rng);
    bonusCreations.clear();
    --moves;
    board[y][x]=Tile{};
    lastChestReward=reward;
    switch(reward) {
        case 0: moves=std::max(0,moves-1); break;
        case 1: moves=std::max(0,moves-3); break;
        case 2: score=std::max(0,score-100); break;
        case 3: score+=250; break;
        case 4: moves+=3; break;
        case 5: moves+=1; break;
    }
    settle();
    return true;
}

bool Game::skipChest(int x,int y) {
    if (!canPlay() || !inside(x,y) || board[y][x].bonus!=CHEST) return false;

    // The player declined the chest: remove it from the board without
    // spending a move or granting/penalizing a reward.
    bonusCreations.clear();
    board[y][x]=Tile{};
    settle();
    return true;
}

bool Game::nextLevel() {
    if(!won || currentLevel>=static_cast<int>(levels.size())-1) return false;
    startLevel(currentLevel+1);
    return true;
}
