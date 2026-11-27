#include <SFML/Graphics.hpp>
#include <string>
#include <sstream>
#include <optional>
#include <array>
#include <algorithm>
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

struct Resolution {
    unsigned width;
    unsigned height;
};

static constexpr std::array<Resolution,5> resolutions{{
    {800,700}, {1024,768}, {1280,720}, {1600,900}, {1920,1080}
}};

void updateGameView(sf::RenderWindow& window) {
    const sf::Vector2u size = window.getSize();
    const float gameRatio = static_cast<float>(WIDTH) / HEIGHT;
    const float windowRatio = static_cast<float>(size.x) / size.y;

    sf::View view(sf::FloatRect({0.f, 0.f},
                                {static_cast<float>(WIDTH), static_cast<float>(HEIGHT)}));
    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});

    if (windowRatio > gameRatio) {
        viewport.size.x = gameRatio / windowRatio;
        viewport.position.x = (1.f - viewport.size.x) / 2.f;
    } else {
        viewport.size.y = windowRatio / gameRatio;
        viewport.position.y = (1.f - viewport.size.y) / 2.f;
    }

    view.setViewport(viewport);
    window.setView(view);
}

void createGameWindow(sf::RenderWindow& window, bool fullscreen,
                      std::size_t resolutionIndex) {
    const Resolution resolution = resolutions[resolutionIndex];
    const sf::VideoMode mode = fullscreen
        ? sf::VideoMode::getDesktopMode()
        : sf::VideoMode({resolution.width, resolution.height});

    if (fullscreen) {
        window.create(mode, "Три в диагональ", sf::State::Fullscreen);
    } else {
        window.create(mode, "Три в диагональ",
                      sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);
        const sf::Vector2u desktopSize = sf::VideoMode::getDesktopMode().size;
        const sf::Vector2u windowSize = window.getSize();
        const int x = (static_cast<int>(desktopSize.x) -
                       static_cast<int>(windowSize.x)) / 2;
        const int y = (static_cast<int>(desktopSize.y) -
                       static_cast<int>(windowSize.y)) / 2;
        window.setPosition({x, y});
    }
    window.setFramerateLimit(60);
    updateGameView(window);
}

void drawText(sf::RenderWindow& window, sf::Font& font,
              const std::string& value, float x, float y,
              unsigned size, sf::Color color=sf::Color::White) {
    sf::Text text(font, sf::String::fromUtf8(value.begin(), value.end()), size);
    text.setPosition({x,y});
    text.setFillColor(color);
    window.draw(text);
}

int main() {
    sf::RenderWindow window;
    bool fullscreen = false;
    bool settingsFullscreen = false;
    bool settingsOpen = false;
    std::size_t resolutionIndex = 1; // 1024x768 по умолчанию
    createGameWindow(window, fullscreen, resolutionIndex);

    sf::Font font;
    if(!font.openFromFile("arial.ttf") &&
       !font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        return 1;
    }

    Game game;
    sf::Vector2i selected(-1,-1);
    bool hammerMode=false;
    bool brushMode=false;
    bool brushColorChoice=false;
    int brushColor=-1;
    bool chestChoice=false;
    sf::Vector2i pendingChest(-1,-1);
    std::string message="Выбери две соседние фишки, чтобы поменять их местами."; 

    while(window.isOpen()) {
        while(const std::optional<sf::Event> event = window.pollEvent()) {
            if(event->is<sf::Event::Closed>()) {
                window.close();
            } else if(event->is<sf::Event::Resized>()) {
                updateGameView(window);
            } else if(const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if(key->code==sf::Keyboard::Key::R) {
                    game.startLevel(game.getLevel()-1);
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    brushMode=brushColorChoice=false;
                    brushColor=-1;
                    message="Уровень начат заново."; 
                }
                if(key->code==sf::Keyboard::Key::N && game.nextLevel()) {
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    brushMode=brushColorChoice=false;
                    brushColor=-1;
                    message="Следующий уровень!"; 
                }
                if(key->code==sf::Keyboard::Key::Escape) {
                    if(settingsOpen) settingsOpen=false;
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    brushMode=brushColorChoice=false;
                    brushColor=-1;
                    chestChoice=false;
                }
                if(key->code==sf::Keyboard::Key::F11) {
                    fullscreen=!fullscreen;
                    createGameWindow(window,fullscreen,resolutionIndex);
                }
            } else if(const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if(mouse->button!=sf::Mouse::Button::Left) continue;
                const sf::Vector2f logicalMouse =
                    window.mapPixelToCoords(mouse->position);
                int mx=static_cast<int>(logicalMouse.x);
                int my=static_cast<int>(logicalMouse.y);

                // Кнопка настроек находится в правой части верхней панели.
                if(!settingsOpen && mx>=390 && mx<=550 && my>=8 && my<=42) {
                    settingsOpen=true;
                    settingsFullscreen=fullscreen;
                    continue;
                }

                if(settingsOpen) {
                    if(my>=235 && my<=285) {
                        if(mx>=85 && mx<=155)
                            resolutionIndex=(resolutionIndex+resolutions.size()-1)%resolutions.size();
                        else if(mx>=415 && mx<=485)
                            resolutionIndex=(resolutionIndex+1)%resolutions.size();
                    } else if(my>=300 && my<=345 && mx>=85 && mx<=485) {
                        settingsFullscreen=!settingsFullscreen;
                    } else if(my>=370 && my<=415) {
                        if(mx>=85 && mx<=265) {
                            fullscreen=settingsFullscreen;
                            settingsOpen=false;
                            createGameWindow(window,fullscreen,resolutionIndex);
                        } else if(mx>=300 && mx<=485) {
                            settingsOpen=false;
                        }
                    }
                    continue;
                }

                if(brushMode && !brushColorChoice) {
                    if(my>=98 && my<=132 && mx>=LEFT && mx<LEFT+5*42) { brushColor=(mx-LEFT)/42; brushColorChoice=true; message="Выбери фишку, которую нужно перекрасить."; }
                    continue;
                }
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

                if(brushMode && brushColorChoice) {
                    if(game.useBrush(selected.x,selected.y,x,y,brushColor)) message="Кисть использована: фишка перекрашена.";
                    else message="Нельзя перекрасить эту фишку. Выбери другую.";
                    brushMode=false; brushColorChoice=false; brushColor=-1; selected={-1,-1}; continue;
                }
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
                if(tile.bonus==BRUSH) { brushMode=true; brushColorChoice=false; brushColor=-1; selected={x,y}; message="Кисть: сначала выбери цвет в палитре."; continue; }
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

        sf::RectangleShape settingsButton({155.f,31.f});
        settingsButton.setPosition({390.f,8.f});
        settingsButton.setFillColor(sf::Color(65,75,105));
        settingsButton.setOutlineThickness(1.f);
        settingsButton.setOutlineColor(sf::Color(130,145,180));
        window.draw(settingsButton);
        std::string settingsLabel = "НАСТРОЙКИ";
        sf::Text settingsText(font, sf::String::fromUtf8(
            settingsLabel.begin(), settingsLabel.end()), 13);
        settingsText.setFillColor(sf::Color::White);
        const sf::FloatRect bounds = settingsText.getLocalBounds();
        settingsText.setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });
        settingsText.setPosition({467.5f, 23.5f});
        window.draw(settingsText);

        std::ostringstream stats1;
        stats1<<"Уровень: "<<game.getLevel()
              <<"    Ходы: "<<game.getMoves()
              <<"    Очки: "<<game.getScore();
        drawText(window,font,stats1.str(),LEFT,48,15,sf::Color(220,225,240));

        std::ostringstream stats2;
        stats2<<"Цель: "<<game.getCollected()<<"/"<<game.getTarget()
              <<"    Сундук: 5 фишек подряд";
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

        if(brushMode && !brushColorChoice) {
            drawText(window,font,"ВЫБЕРИ ЦВЕТ:",LEFT,98,13);
            for(int i=0;i<5;i++) { sf::RectangleShape swatch({34.f,28.f}); swatch.setPosition({static_cast<float>(LEFT+i*42),103.f}); swatch.setFillColor(tileColors[i]); swatch.setOutlineThickness(2.f); swatch.setOutlineColor(sf::Color::White); window.draw(swatch); }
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
                if(tile.bonus==BRUSH) badge.setFillColor(sf::Color(90,190,220));
                window.draw(badge);

                std::string symbol = tile.bonus==BOMB ? "B" :
                                     tile.bonus==HAMMER ? "H" :
                                     tile.bonus==CHEST ? "C" : "K";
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

        if(settingsOpen) {
            sf::RectangleShape shade({static_cast<float>(WIDTH),static_cast<float>(HEIGHT)});
            shade.setFillColor(sf::Color(0,0,0,190));
            window.draw(shade);

            sf::RectangleShape panel({480.f,270.f});
            panel.setPosition({44.f,175.f});
            panel.setFillColor(sf::Color(38,45,68));
            panel.setOutlineThickness(2.f);
            panel.setOutlineColor(sf::Color(125,145,190));
            window.draw(panel);

            drawText(window,font,"НАСТРОЙКИ",190,190,25);
            drawText(window,font,"Разрешение окна:",85,235,17);

            sf::RectangleShape previous({60.f,42.f});
            previous.setPosition({95.f,260.f});
            previous.setFillColor(sf::Color(75,90,125));
            window.draw(previous);
            drawText(window,font,"<",117,265,24);

            sf::RectangleShape next({60.f,42.f});
            next.setPosition({415.f,260.f});
            next.setFillColor(sf::Color(75,90,125));
            window.draw(next);
            drawText(window,font,">",437,265,24);

            const Resolution selectedResolution=resolutions[resolutionIndex];
            std::string resolutionText=std::to_string(selectedResolution.width)+" x "+
                                       std::to_string(selectedResolution.height);
            drawText(window,font,resolutionText,205,269,19);

            sf::RectangleShape fullscreenBox({400.f,40.f});
            fullscreenBox.setPosition({85.f,310.f});
            fullscreenBox.setFillColor(sf::Color(55,65,92));
            window.draw(fullscreenBox);
            drawText(window,font,settingsFullscreen ? "[X] Полноэкранный режим"
                                                    : "[ ] Полноэкранный режим",
                     100,318,16);

            sf::RectangleShape applyButton({180.f,42.f});
            applyButton.setPosition({85.f,370.f});
            applyButton.setFillColor(sf::Color(55,135,90));
            window.draw(applyButton);
            drawText(window,font,"ПРИМЕНИТЬ",111,380,15);

            sf::RectangleShape backButton({185.f,42.f});
            backButton.setPosition({300.f,370.f});
            backButton.setFillColor(sf::Color(85,90,115));
            window.draw(backButton);
            drawText(window,font,"НАЗАД",358,380,15);

            drawText(window,font,"Esc — закрыть настройки",155,425,13,
                     sf::Color(190,200,220));
        }

        window.display();
    }
    return 0;
}
