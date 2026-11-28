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
    const sf::Vector2u desktopSize = sf::VideoMode::getDesktopMode().size;

    if (fullscreen) {
        window.create(sf::VideoMode::getDesktopMode(), "Три в диагональ",
                      sf::State::Fullscreen);
    } else {
        // Leave room for the Windows title bar, borders and taskbar.
        // SFML's video mode describes the client area, not the outer window.
        constexpr unsigned horizontalMargin = 24;
        constexpr unsigned verticalMargin = 100;
        const unsigned maxClientWidth = desktopSize.x > horizontalMargin
            ? desktopSize.x - horizontalMargin : desktopSize.x;
        const unsigned maxClientHeight = desktopSize.y > verticalMargin
            ? desktopSize.y - verticalMargin : desktopSize.y;
        const unsigned clientWidth = std::min(resolution.width, maxClientWidth);
        const unsigned clientHeight = std::min(resolution.height, maxClientHeight);

        window.create(sf::VideoMode({clientWidth, clientHeight}),
                      "Три в диагональ",
                      sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);

        const sf::Vector2u actualSize = window.getSize();
        const int x = std::max(0, (static_cast<int>(desktopSize.x) -
                                   static_cast<int>(actualSize.x)) / 2);
        // A little extra space at the bottom keeps the taskbar unobstructed.
        const int y = std::max(0, (static_cast<int>(desktopSize.y) -
                                   static_cast<int>(actualSize.y) - 48) / 2);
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

void drawCenteredText(sf::RenderWindow& window, sf::Font& font,
                      const std::string& value, float centerX, float y,
                      unsigned size, sf::Color color=sf::Color::White) {
    sf::Text text(font, sf::String::fromUtf8(value.begin(), value.end()), size);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                    bounds.position.y + bounds.size.y / 2.f});
    text.setPosition({centerX, y});
    text.setFillColor(color);
    window.draw(text);
}

void drawButton(sf::RenderWindow& window, sf::Font& font,
                float x, float y, float width, float height,
                const std::string& label, sf::Color fill) {
    sf::RectangleShape button({width, height});
    button.setPosition({x, y});
    button.setFillColor(fill);
    button.setOutlineThickness(2.f);
    button.setOutlineColor(sf::Color(150, 165, 205));
    window.draw(button);

    sf::Text text(font, sf::String::fromUtf8(label.begin(), label.end()), 17);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                    bounds.position.y + bounds.size.y / 2.f});
    text.setPosition({x + width / 2.f, y + height / 2.f});
    text.setFillColor(sf::Color::White);
    window.draw(text);
}

bool insideButton(int x, int y, int bx, int by, int width, int height) {
    return x >= bx && x <= bx + width && y >= by && y <= by + height;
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
    bool gameStarted = false;
    bool levelSelectOpen = false;
    int selectedLevel = -1;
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
                    else if(gameStarted) gameStarted=false;
                    else if(levelSelectOpen) levelSelectOpen=false;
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

                // Главное меню и выбор уровня.
                if(!gameStarted && !settingsOpen) {
                    if(levelSelectOpen) {
                        if(insideButton(mx,my,44,245,145,54)) {
                            selectedLevel=0;
                        } else if(insideButton(mx,my,211,245,145,54)) {
                            selectedLevel=1;
                        } else if(insideButton(mx,my,378,245,145,54)) {
                            selectedLevel=2;
                        } else if(insideButton(mx,my,127,310,145,54)) {
                            selectedLevel=3;
                        } else if(insideButton(mx,my,294,310,145,54)) {
                            selectedLevel=4;
                        } else if(insideButton(mx,my,144,480,280,52) && selectedLevel>=0) {
                            game.startLevel(selectedLevel);
                            gameStarted=true;
                            levelSelectOpen=false;
                            selectedLevel=-1;
                            selected={-1,-1};
                            hammerMode=chestChoice=false;
                            brushMode=brushColorChoice=false;
                            brushColor=-1;
                            message="Удачной игры!";
                        } else if(insideButton(mx,my,144,545,280,48)) {
                            levelSelectOpen=false;
                            selectedLevel=-1;
                        }
                    } else {
                        if(insideButton(mx,my,144,245,280,52)) {
                            levelSelectOpen=true;
                        } else if(insideButton(mx,my,144,315,280,52)) {
                            settingsOpen=true;
                            settingsFullscreen=fullscreen;
                        } else if(insideButton(mx,my,144,385,280,52)) {
                            window.close();
                        }
                    }
                    continue;
                }

                // Кнопки после завершения уровня или поражения.
                if(gameStarted && (game.isWon() || game.isLost()) && !settingsOpen) {
                    if(game.isWon() && game.getLevel()<5 &&
                       insideButton(mx,my,84,350,400,48)) {
                        game.nextLevel();
                        selected={-1,-1};
                        hammerMode=chestChoice=false;
                        brushMode=brushColorChoice=false;
                        brushColor=-1;
                        message="Следующий уровень!";
                    } else if(game.isLost() &&
                              insideButton(mx,my,84,350,400,48)) {
                        game.startLevel(game.getLevel()-1);
                        selected={-1,-1};
                        hammerMode=chestChoice=false;
                        brushMode=brushColorChoice=false;
                        brushColor=-1;
                        message="Уровень начат заново.";
                    } else if(insideButton(mx,my,84,410,400,48)) {
                        gameStarted=false;
                        settingsOpen=false;
                        selected={-1,-1};
                    }
                    continue;
                }

                // Кнопки настроек и возврата в главное меню доступны на каждом уровне.
                if(!settingsOpen && mx>=335 && mx<=445 && my>=8 && my<=42) {
                    settingsOpen=true;
                    settingsFullscreen=fullscreen;
                    continue;
                }
                if(!settingsOpen && mx>=455 && mx<=545 && my>=8 && my<=42) {
                    gameStarted=false;
                    levelSelectOpen=false;
                    selected={-1,-1};
                    hammerMode=chestChoice=false;
                    brushMode=brushColorChoice=false;
                    brushColor=-1;
                    chestChoice=false;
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
                            if(game.openChest(pendingChest.x,pendingChest.y)) {
                                switch(game.getLastChestReward()) {
                                    case 0: message="Из сундука выпало: -3 хода!"; break;
                                    case 1: message="Из сундука выпало: -100 очков!"; break;
                                    case 2: message="Из сундука выпало: +250 очков!"; break;
                                    case 3: message="Из сундука выпало: +3 хода!"; break;
                                    default: message="Сундук открыт!"; break;
                                }
                            } 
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

                // Бомба: первый щелчок выделяет её. Второй щелчок
                // по ней активирует на месте, по соседней клетке —
                // перемещает бомбу и сразу взрывает её там.
                if(selected.x>=0 && game.getTile(selected.x,selected.y).bonus==BOMB) {
                    if(selected.x==x && selected.y==y) {
                        if(game.useBomb(x,y)) message="Бомба активирована!";
                        else message="Не удалось активировать бомбу.";
                    } else if(game.moveBomb(selected.x,selected.y,x,y)) {
                        message="Бомба перемещена и взорвалась!";
                    } else {
                        message="Бомбу можно переместить только на соседнюю клетку.";
                    }
                    selected={-1,-1};
                    continue;
                }
                if(tile.bonus==BOMB) {
                    selected={x,y};
                    message="Бомба выбрана: нажми на неё ещё раз для взрыва или на соседнюю клетку для перемещения и взрыва.";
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

        if(!gameStarted) {
            drawCenteredText(window,font,"ТРИ В ДИАГОНАЛЬ",WIDTH/2.f,125,31);
            if(levelSelectOpen) {
                drawCenteredText(window,font,"ВЫБЕРИ УРОВЕНЬ",WIDTH/2.f,195,23);
                drawButton(window,font,44,245,145,54,"УРОВЕНЬ 1",
                           selectedLevel==0 ? sf::Color(55,155,100) : sf::Color(55,105,80));
                drawButton(window,font,211,245,145,54,"УРОВЕНЬ 2",
                           selectedLevel==1 ? sf::Color(75,135,190) : sf::Color(55,85,120));
                drawButton(window,font,378,245,145,54,"УРОВЕНЬ 3",
                           selectedLevel==2 ? sf::Color(145,105,180) : sf::Color(95,75,120));
                drawButton(window,font,127,310,145,54,"УРОВЕНЬ 4",
                           selectedLevel==3 ? sf::Color(190,125,65) : sf::Color(115,80,55));
                drawButton(window,font,294,310,145,54,"УРОВЕНЬ 5",
                           selectedLevel==4 ? sf::Color(175,85,135) : sf::Color(105,65,90));

                if(selectedLevel>=0) {
                    const char* colorNames[5]={"красных","синих","зелёных","жёлтых","фиолетовых"};
                    drawCenteredText(window,font,"ЦЕЛИ УРОВНЯ",WIDTH/2.f,385,17,
                                     sf::Color(245,220,145));
                    int goalLine=0;
                    for(int color=0;color<5;color++) {
                        int amount=game.getLevelColorTarget(selectedLevel,color);
                        if(amount>0) {
                            drawCenteredText(window,font,"Собрать "+std::to_string(amount)+" "+colorNames[color]+" фишек",
                                             WIDTH/2.f,412.f+goalLine*23.f,15,tileColors[color]);
                            goalLine++;
                        }
                    }
                    drawCenteredText(window,font,"Количество ходов: "+
                                     std::to_string(game.getLevelMoves(selectedLevel)),
                                     WIDTH/2.f,462,14,sf::Color(205,215,235));
                    drawButton(window,font,144,480,280,52,"НАЧАТЬ ИГРУ",
                               sf::Color(55,135,90));
                } else {
                    drawCenteredText(window,font,"Выбери уровень, чтобы увидеть его цель",
                                     WIDTH/2.f,420,14,sf::Color(205,215,235));
                }
                drawButton(window,font,144,545,280,48,"НАЗАД",
                           sf::Color(85,90,115));
            } else {
                drawCenteredText(window,font,"Собирай комбинации и проходи уровни!",
                                 WIDTH/2.f,185,15,sf::Color(205,215,235));
                drawButton(window,font,144,245,280,52,"НАЧАТЬ ИГРУ",
                           sf::Color(55,135,90));
                drawButton(window,font,144,315,280,52,"НАСТРОЙКИ",
                           sf::Color(65,85,130));
                drawButton(window,font,144,385,280,52,"ВЫХОД",
                           sf::Color(130,70,75));
            }
        } else {
        drawText(window,font,"ТРИ В ДИАГОНАЛЬ",LEFT,10,27);

        drawButton(window,font,335,8,110,31,"НАСТРОЙКИ",
                   sf::Color(65,75,105));
        drawButton(window,font,455,8,90,31,"В МЕНЮ",
                   sf::Color(85,90,115));

        std::ostringstream stats1;
        stats1<<"Уровень: "<<game.getLevel()
              <<"    Ходы: "<<game.getMoves()
              <<"    Очки: "<<game.getScore();
        drawText(window,font,stats1.str(),LEFT,48,15,sf::Color(220,225,240));

        const char* shortColors[5]={"К","С","З","Ж","Ф"};
        std::ostringstream stats2;
        stats2<<"Цель: ";
        for(int color=0;color<5;color++) {
            int target=game.getColorTarget(color);
            if(target>0) stats2<<shortColors[color]<<" "<<std::min(game.getCollectedColor(color),target)<<"/"<<target<<"   ";
        }
        stats2<<"Сундук: 5 фишек подряд";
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

            if(game.isWon()) {
                if(game.getLevel()<5)
                    drawButton(window,font,84,350,400,48,"СЛЕДУЮЩИЙ УРОВЕНЬ",
                               sf::Color(55,135,90));
                else
                    drawText(window,font,"ПОЗДРАВЛЯЕМ! ВСЕ УРОВНИ ПРОЙДЕНЫ",48,350,16,
                             sf::Color(245,220,145));
            } else {
                drawButton(window,font,84,350,400,48,"НАЧАТЬ ЗАНОВО",
                           sf::Color(65,105,145));
            }
            drawButton(window,font,84,410,400,48,"В ГЛАВНОЕ МЕНЮ",
                       sf::Color(85,90,115));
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
        } // конец игрового экрана

        // Настройки доступны как из главного меню, так и во время игры.
        if(settingsOpen && !gameStarted) {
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
            drawButton(window,font,95,260,60,42,"<",sf::Color(75,90,125));
            const Resolution selectedResolution=resolutions[resolutionIndex];
            std::string resolutionText=std::to_string(selectedResolution.width)+" x "+
                                       std::to_string(selectedResolution.height);
            drawText(window,font,resolutionText,205,269,19);
            drawButton(window,font,415,260,60,42,">",sf::Color(75,90,125));
            drawButton(window,font,85,310,400,40,
                       settingsFullscreen ? "[X] Полноэкранный режим" : "[ ] Полноэкранный режим",
                       sf::Color(55,65,92));
            drawButton(window,font,85,370,180,42,"ПРИМЕНИТЬ",sf::Color(55,135,90));
            drawButton(window,font,300,370,185,42,"НАЗАД",sf::Color(85,90,115));
            drawText(window,font,"Esc — закрыть настройки",155,425,13,
                     sf::Color(190,200,220));
        }

        window.display();
    }
    return 0;
}
