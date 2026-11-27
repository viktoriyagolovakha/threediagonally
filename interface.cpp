#include <SFML/Graphics.hpp>
#include <string>
#include <sstream>
#include <optional>
#include "GameLogic.h"

static constexpr int CELL = 52;
static constexpr int LEFT = 24;
static constexpr int TOP = 140;
static constexpr int WIDTH = LEFT*2 + COLS*CELL;
static constexpr int HEIGHT = TOP + ROWS*CELL + 65;

sf::Color tileColors[5] = {
    sf::Color(235,75,90),
    sf::Color(65,155,235),
    sf::Color(75,195,125),
    sf::Color(245,185,55),
    sf::Color(170,100,220)
};

void drawText(sf::RenderWindow& window, sf::Font& font,
              const std::string& value, float x, float y,
              unsigned size, sf::Color color=sf::Color::White) {
    sf::Text text(font,value,size);
    text.setPosition({x,y});
    text.setFillColor(color);
    window.draw(text);
}

int main() {
    sf::RenderWindow window(
        sf::VideoMode({static_cast<unsigned>(WIDTH),static_cast<unsigned>(HEIGHT)}),
        "Три в диагональ",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    sf::Font font;
    if(!font.openFromFile("arial.ttf") &&
       !font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        return 1;
    }

    Game game;
    sf::Vector2i selected(-1,-1);
    bool hammerMode=false;
    bool chestChoice=false;
    sf::Vector2i pendingChest(-1,-1);
    std::string message="Выбери две соседние фишки, чтобы поменять их местами."; 

    while(window.isOpen()) {
        while(const std::optional<sf::Event> event = window.pollEvent()) {
            if(event->is<sf::Event::Closed>()) {
                window.close();
            } else if(const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if(key->code==sf::Keyboard::Key::R) {
                    game.startLevel(game.getLevel()-1);
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    message="Уровень начат заново."; 
                }
                if(key->code==sf::Keyboard::Key::N && game.nextLevel()) {
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    message="Следующий уровень!"; 
                }
                if(key->code==sf::Keyboard::Key::Escape) {
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    chestChoice=false;
                }
            } else if(const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if(mouse->button!=sf::Mouse::Button::Left) continue;
                int mx=mouse->position.x;
                int my=mouse->position.y;

                if(chestChoice) {
                    if(my>=97 && my<=130) {
                        if(mx>=LEFT && mx<LEFT+180) {
                            if(game.openChest(pendingChest.x,pendingChest.y))
                                message="Сундук открыт!"; 
                        } else if(mx>=LEFT+190 && mx<LEFT+370) {
                            game.skipChest(pendingChest.x,pendingChest.y);
                            message="Сундук оставлен закрытым."; 
                        }
                        chestChoice=false;
                    }
                    continue;
                }

                if(mx<LEFT || mx>=LEFT+COLS*CELL ||
                   my<TOP || my>=TOP+ROWS*CELL) continue;

                int x=(mx-LEFT)/CELL;
                int y=(my-TOP)/CELL;
                const Tile& tile=game.getTile(x,y);

                if(hammerMode) {
                    if(selected.x>=0) {
                        if(game.useHammer(selected.x,selected.y,x,y))
                            message="Молоток использован."; 
                        else
                            message="Сначала выбери фишку с молотком."; 
                    }
                    hammerMode=false;
                    selected={-1,-1};
                    continue;
                }

                if(tile.bonus==BOMB) {
                    if(game.useBomb(x,y)) message="Бомба активирована!"; 
                    selected={-1,-1};
                    continue;
                }
                if(tile.bonus==HAMMER) {
                    hammerMode=true;
                    selected={x,y};
                    message="Молоток выбран: нажми на фишку для удаления."; 
                    continue;
                }
                if(tile.bonus==CHEST) {
                    pendingChest={x,y};
                    chestChoice=true;
                    message="Открой сундук или оставь его закрытым."; 
                    continue;
                }

                if(selected.x<0) {
                    selected={x,y};
                } else {
                    if(game.swapTiles(selected.x,selected.y,x,y))
                        message="Ход выполнен."; 
                    else
                        message="Совпадения нет. Попробуй другой ход."; 
                    selected={-1,-1};
                }
            }
        }

        window.clear(sf::Color(24,28,42));
        drawText(window,font,"ТРИ В ДИАГОНАЛЬ",LEFT,10,27);

        std::ostringstream stats1;
        stats1<<"Уровень: "<<game.getLevel()
              <<"    Ходы: "<<game.getMoves()
              <<"    Очки: "<<game.getScore();
        drawText(window,font,stats1.str(),LEFT,48,15,sf::Color(220,225,240));

        std::ostringstream stats2;
        stats2<<"Цель: "<<game.getCollected()<<"/"<<game.getTarget()
              <<"    Сундук: "<<game.getChestProgress()<<"/2";
        drawText(window,font,stats2.str(),LEFT,71,15,sf::Color(220,225,240));

        if(chestChoice) {
            sf::RectangleShape open({170.f,29.f});
            open.setPosition({static_cast<float>(LEFT),99.f});
            open.setFillColor(sf::Color(65,145,90));
            window.draw(open);
            drawText(window,font,"ОТКРЫТЬ",LEFT+12,104,14);

            sf::RectangleShape keep({170.f,29.f});
            keep.setPosition({static_cast<float>(LEFT+190),99.f});
            keep.setFillColor(sf::Color(105,105,130));
            window.draw(keep);
            drawText(window,font,"ОСТАВИТЬ",LEFT+202,104,14);
        }

        for(int y=0;y<ROWS;y++) for(int x=0;x<COLS;x++) {
            float px=static_cast<float>(LEFT+x*CELL);
            float py=static_cast<float>(TOP+y*CELL);

            sf::RectangleShape cell({CELL-3.f,CELL-3.f});
            cell.setPosition({px+1.5f,py+1.5f});
            cell.setFillColor(sf::Color(48,55,75));
            window.draw(cell);

            const Tile& tile=game.getTile(x,y);
            if(tile.color>=0 && tile.color<5) {
                sf::CircleShape gem(18.f);
                gem.setPosition({px+8.f,py+7.f});
                gem.setFillColor(tileColors[tile.color]);
                gem.setOutlineThickness(2.f);
                gem.setOutlineColor(sf::Color(235,240,255,190));
                window.draw(gem);
            }

            if(tile.bonus!=NONE) {
                sf::CircleShape badge(10.f);
                badge.setPosition({px+31.f,py+30.f});
                if(tile.bonus==BOMB) badge.setFillColor(sf::Color(235,75,55));
                if(tile.bonus==HAMMER) badge.setFillColor(sf::Color(235,190,55));
                if(tile.bonus==CHEST) badge.setFillColor(sf::Color(165,100,220));
                window.draw(badge);

                std::string symbol = tile.bonus==BOMB ? "B" :
                                     tile.bonus==HAMMER ? "H" : "C";
                drawText(window,font,symbol,px+34,py+28,13);
            }

            if(selected.x==x && selected.y==y) {
                sf::RectangleShape outline({CELL-5.f,CELL-5.f});
                outline.setPosition({px+2.5f,py+2.5f});
                outline.setFillColor(sf::Color::Transparent);
                outline.setOutlineThickness(3.f);
                outline.setOutlineColor(sf::Color::White);
                window.draw(outline);
            }
        }

        drawText(window,font,message,LEFT,TOP+ROWS*CELL+7,13,
                 sf::Color(220,225,235));

        if(game.isWon() || game.isLost()) {
            sf::RectangleShape shade({static_cast<float>(WIDTH),static_cast<float>(HEIGHT)});
            shade.setFillColor(sf::Color(0,0,0,175));
            window.draw(shade);

            std::string result=game.isWon() ? "УРОВЕНЬ ПРОЙДЕН!" : "ИГРА ОКОНЧЕНА";
            drawText(window,font,result,WIDTH/2-145,HEIGHT/2-25,30);

            std::string hint=game.getLevel()<3 ?
                "N — следующий уровень, R — начать заново" :
                "R — начать уровень заново";
            drawText(window,font,hint,WIDTH/2-190,HEIGHT/2+20,17,
                     sf::Color(245,220,145));
        }

        window.display();
    }
    return 0;
}
