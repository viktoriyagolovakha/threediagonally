#include "GameLogic.h"

Game::Game() : rng(static_cast<unsigned>(std::time(nullptr))) {
    startLevel(0);
}

int Game::randomColor() {
    return std::uniform_int_distribution<int>(0,4)(rng);
}

bool Game::inside(int x,int y) const {
    return x>=0 && x<COLS && y>=0 && y<ROWS;
}

bool Game::sameColor(int x1,int y1,int x2,int y2) const {
    return inside(x1,y1) && inside(x2,y2) &&
        board[y1][x1].color>=0 &&
        board[y1][x1].color==board[y2][x2].color &&
        board[y1][x1].bonus==NONE &&
        board[y2][x2].bonus==NONE;
}

void Game::addCell(std::vector<Pos>& cells,int x,int y) const {
    Pos p{x,y};
    if(std::find(cells.begin(),cells.end(),p)==cells.end())
        cells.push_back(p);
}

void Game::startLevel(int level) {
    if(level<0 || level>=static_cast<int>(levels.size())) return;
    currentLevel=level;
    moves=levels[level].moves;
    score=collected=0;
    collectedByColor.fill(0);
    won=lost=false;
    lastChestReward=-1;

    // Не оставляем совпадения на стартовом поле.
    // При пяти цветах поле 10x8 обычно генерируется за несколько попыток.
    do {
        for(int y=0;y<ROWS;y++)
            for(int x=0;x<COLS;x++)
                board[y][x]={randomColor(),NONE};
    } while(!findMatches().empty());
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

std::vector<Game::Match> Game::findMatches() const {
    std::vector<Match> result;

    // Диагональные тройки в обоих направлениях.
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        if(x+2<COLS && y+2<ROWS &&
           sameColor(x,y,x+1,y+1) && sameColor(x,y,x+2,y+2)) {
            Match m; m.cells={{x,y},{x+1,y+1},{x+2,y+2}};
            result.push_back(m);
        }
        if(x+2<COLS && y-2>=0 &&
           sameColor(x,y,x+1,y-1) && sameColor(x,y,x+2,y-2)) {
            Match m; m.cells={{x,y},{x+1,y-1},{x+2,y-2}};
            result.push_back(m);
        }
    }

    // Квадрат 2x2 -> бомба.
    for(int y=0;y<ROWS-1;y++) for(int x=0;x<COLS-1;x++) {
        if(sameColor(x,y,x+1,y) && sameColor(x,y,x,y+1) &&
           sameColor(x,y,x+1,y+1)) {
            Match m; m.reward=BOMB;
            m.cells={{x,y},{x+1,y},{x,y+1},{x+1,y+1}};
            result.push_back(m);
        }
    }

    // Четыре подряд -> молоток.
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        if(x+3<COLS && sameColor(x,y,x+1,y) &&
           sameColor(x,y,x+2,y) && sameColor(x,y,x+3,y)) {
            Match m; m.reward=HAMMER;
            for(int i=0;i<4;i++) m.cells.push_back({x+i,y});
            result.push_back(m);
        }
        if(y+3<ROWS && sameColor(x,y,x,y+1) &&
           sameColor(x,y,x,y+2) && sameColor(x,y,x,y+3)) {
            Match m; m.reward=HAMMER;
            for(int i=0;i<4;i++) m.cells.push_back({x,y+i});
            result.push_back(m);
        }
    }

    // Г-образная комбинация 3x3: две стороны по три клетки, общая угловая клетка одна.
    for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
        if(x+2<COLS && y+2<ROWS && sameColor(x,y,x+1,y) && sameColor(x,y,x+2,y) && sameColor(x,y,x,y+1) && sameColor(x,y,x,y+2)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x+1,y},{x+2,y},{x,y+1},{x,y+2}}; result.push_back(m); }
        if(x-2>=0 && y+2<ROWS && sameColor(x,y,x-1,y) && sameColor(x,y,x-2,y) && sameColor(x,y,x,y+1) && sameColor(x,y,x,y+2)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x-1,y},{x-2,y},{x,y+1},{x,y+2}}; result.push_back(m); }
        if(x+2<COLS && y-2>=0 && sameColor(x,y,x+1,y) && sameColor(x,y,x+2,y) && sameColor(x,y,x,y-1) && sameColor(x,y,x,y-2)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x+1,y},{x+2,y},{x,y-1},{x,y-2}}; result.push_back(m); }
        if(x-2>=0 && y-2>=0 && sameColor(x,y,x-1,y) && sameColor(x,y,x-2,y) && sameColor(x,y,x,y-1) && sameColor(x,y,x,y-2)) { Match m; m.reward=BRUSH; m.cells={{x,y},{x-1,y},{x-2,y},{x,y-1},{x,y-2}}; result.push_back(m); }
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
                if(!sameColor(x,y,x+i*dx,y+i*dy)) ok=false;
            if(ok) {
                Match m; m.reward=CHEST;
                for(int i=0;i<5;i++) m.cells.push_back({x+i*dx,y+i*dy});
                result.push_back(m);
            }
        }
    }
    return result;
}

void Game::processMatches(const std::vector<Match>& matches,int rewardX,int rewardY) {
    std::vector<Pos> cells;
    bool bomb=false, hammer=false, brush=false, chest=false;

    for(const auto& m:matches) {
        bomb |= m.reward==BOMB;
        hammer |= m.reward==HAMMER;
        brush |= m.reward==BRUSH;
        chest |= m.reward==CHEST;
        for(auto [x,y]:m.cells) addCell(cells,x,y);
    }

    Bonus reward = chest ? CHEST : (bomb ? BOMB : (hammer ? HAMMER : (brush ? BRUSH : NONE)));

    for(auto [x,y]:cells) {
        int c=board[y][x].color;
        if(c>=0) {
            collected++;
            collectedByColor[c]++;
            score+=10;
        }
        board[y][x]={-1,NONE};
    }

    if(reward!=NONE && inside(rewardX,rewardY))
        board[rewardY][rewardX]={randomColor(),reward};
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
        while(write>=0) board[write--][x]={randomColor(),NONE};
    }
}

void Game::settle() {
    gravity();
    for(int i=0;i<30;i++) {
        auto matches=findMatches();
        if(matches.empty()) break;
        processMatches(matches,COLS/2,0);
        gravity();
    }
    checkGameState();
}

void Game::checkGameState() {
    won=true;
    for(int color=0;color<5;color++)
        if(collectedByColor[color] < levels[currentLevel].targets[color])
            won=false;
    lost=(moves<=0 && !won);
}

bool Game::swapTiles(int x1,int y1,int x2,int y2) {
    if(won || lost || moves<=0 || !inside(x1,y1) || !inside(x2,y2))
        return false;
    if(std::abs(x1-x2)+std::abs(y1-y2)!=1) return false;

    std::swap(board[y1][x1],board[y2][x2]);
    auto matches=findMatches();
    if(matches.empty()) {
        std::swap(board[y1][x1],board[y2][x2]);
        return false;
    }
    --moves;
    processMatches(matches,x2,y2);
    settle();
    return true;
}

bool Game::useBomb(int x,int y) {
    if(won || lost || moves<=0 || !inside(x,y) ||
       board[y][x].bonus!=BOMB) return false;

    --moves;
    detonateBomb(x,y);
    return true;
}

bool Game::moveBomb(int bombX,int bombY,int targetX,int targetY) {
    if(won || lost || moves<=0 || !inside(bombX,bombY) ||
       !inside(targetX,targetY) || board[bombY][bombX].bonus!=BOMB ||
       std::abs(bombX-targetX)+std::abs(bombY-targetY)!=1) return false;

    std::swap(board[bombY][bombX],board[targetY][targetX]);
    --moves;
    detonateBomb(targetX,targetY);
    return true;
}

void Game::detonateBomb(int x,int y) {
    std::vector<Pos> cells;
    for(int i=-1;i<=1;i++) {
        if(inside(x+i,y)) addCell(cells,x+i,y);
        if(inside(x,y+i)) addCell(cells,x,y+i);
    }
    for(auto [cx,cy]:cells) {
        int c=board[cy][cx].color;
        if(c>=0) {
            collected++;
            collectedByColor[c]++;
            score+=10;
        }
        board[cy][cx]={-1,NONE};
    }
    score+=50;
    settle();
}

bool Game::useHammer(int hx,int hy,int tx,int ty) {
    if(won || lost || moves<=0 || !inside(hx,hy) ||
       !inside(tx,ty) || board[hy][hx].bonus!=HAMMER) return false;

    --moves;
    int c=board[ty][tx].color;
    if(c>=0) {
        collected++;
        collectedByColor[c]++;
        score+=10;
    }
    board[ty][tx]={-1,NONE};
    board[hy][hx]={-1,NONE};
    settle();
    return true;
}

bool Game::useBrush(int bx,int by,int tx,int ty,int color) {
    if(won || lost || moves<=0 || !inside(bx,by) || !inside(tx,ty) || (bx==tx && by==ty) || color<0 || color>4 || board[by][bx].bonus!=BRUSH || board[ty][tx].color<0) return false;
    --moves; board[by][bx]={-1,NONE}; board[ty][tx].color=color;
    auto matches=findMatches(); if(!matches.empty()) processMatches(matches,tx,ty);
    settle(); return true;
}

bool Game::openChest(int x,int y) {
    if(won || lost || moves<=0 || !inside(x,y) ||
       board[y][x].bonus!=CHEST) return false;

    --moves;
    board[y][x]={-1,NONE};
    int r=std::uniform_int_distribution<int>(0,3)(rng);
    lastChestReward=r;
    switch(r) {
        case 0: moves=std::max(0,moves-3); break;
        case 1: score=std::max(0,score-100); break;
        case 2: score+=250; break;
        case 3: moves+=3; break;
    }
    settle();
    return true;
}

bool Game::skipChest(int x,int y) {
    return inside(x,y) && board[y][x].bonus==CHEST;
}

bool Game::nextLevel() {
    if(!won || currentLevel>=static_cast<int>(levels.size())-1) return false;
    startLevel(currentLevel+1);
    return true;
}
