#include <SFML/Graphics.hpp>
#include <string>
#include <optional>
#include <array>
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <unordered_map>
#include <unordered_set>
#include "EmbeddedAssets.h"
#include "GameLogic.h"

static constexpr int CELL = 52;
static constexpr int LEFT = 24;
static constexpr int TOP = 140;
static constexpr int WIDTH = LEFT*2 + COLS*CELL;
static constexpr int HEIGHT = TOP + ROWS*CELL + 65;
static constexpr float PI = 3.14159265f;
static const sf::Color gold{246, 211, 139};
static const sf::Color panelInk{12, 21, 37, 232};
static const sf::Color panelRim{158, 127, 82, 210};
static const sf::Color mutedText{200, 215, 232};
static const sf::Color primaryButton{37, 91, 91};
static const sf::Color secondaryButton{31, 46, 69};
static const sf::Color bonusColors[] = {
    sf::Color::Transparent, {255, 145, 72}, {255, 209, 125},
    {251, 199, 112}, {112, 231, 232}
};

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

struct LevelTheme {
    sf::Color glass;
    sf::Color rim;
    sf::Color button;
    int gem;
};

static constexpr std::array<LevelTheme, 5> levelThemes{{
    {{48, 16, 34, 224}, {224, 116, 119, 220}, {121, 29, 57}, 0},
    {{10, 48, 39, 226}, {104, 205, 146, 220}, {14, 99, 71}, 2},
    {{35, 22, 63, 227}, {175, 133, 234, 225}, {85, 45, 139}, 4},
    {{66, 39, 20, 226}, {235, 185, 104, 225}, {137, 79, 22}, 3},
    {{12, 40, 69, 227}, {109, 205, 239, 225}, {23, 74, 141}, 1}
}};

static constexpr sf::FloatRect menuPlay{{144.f, 245.f}, {280.f, 52.f}};
static constexpr sf::FloatRect menuSettings{{144.f, 315.f}, {280.f, 52.f}};
static constexpr sf::FloatRect menuExit{{144.f, 385.f}, {280.f, 52.f}};
static constexpr sf::FloatRect levelPlay{{144.f, 480.f}, {280.f, 52.f}};
static constexpr sf::FloatRect levelBack{{144.f, 545.f}, {280.f, 48.f}};
static constexpr std::array<sf::FloatRect, 5> levelButtons{{
    {{44.f, 245.f}, {145.f, 54.f}}, {{211.f, 245.f}, {145.f, 54.f}},
    {{378.f, 245.f}, {145.f, 54.f}}, {{127.f, 310.f}, {145.f, 54.f}},
    {{294.f, 310.f}, {145.f, 54.f}}
}};

void updateGameView(sf::RenderWindow& window) {
    const sf::Vector2u size = window.getSize();
    if (size.x == 0 || size.y == 0) return;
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
    const std::string titleUtf8 = "Три в диагональ";
    const auto title = sf::String::fromUtf8(titleUtf8.begin(), titleUtf8.end());

    if (fullscreen) {
        window.create(sf::VideoMode::getDesktopMode(), title,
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
                      title,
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
                      std::string_view value, float centerX, float y,
                      unsigned size, sf::Color color=sf::Color::White,
                      std::uint32_t style=sf::Text::Regular, float outline=0.f) {
    sf::Text text(font, sf::String::fromUtf8(value.begin(), value.end()), size);
    text.setStyle(style);
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x / 2.f,
                    bounds.position.y + bounds.size.y / 2.f});
    text.setPosition({centerX, y});
    text.setFillColor(color);
    if (outline > 0.f) {
        text.setOutlineColor({6, 12, 25, 248});
        text.setOutlineThickness(outline);
    }
    window.draw(text);
}

sf::ConvexShape makeRoundedRect(sf::Vector2f size, float radius,
                                sf::Color fill, sf::Color outline,
                                float outlineThickness = 0.f) {
    constexpr int cornerSteps = 8;
    const float r = std::clamp(radius, 0.f, std::min(size.x, size.y) / 2.f);
    const std::array<sf::Vector2f, 4> centers{{
        {size.x - r, r}, {size.x - r, size.y - r},
        {r, size.y - r}, {r, r}
    }};
    const std::array<float, 4> starts{{-90.f, 0.f, 90.f, 180.f}};

    sf::ConvexShape shape;
    shape.setPointCount(cornerSteps * 4);
    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step < cornerSteps; ++step) {
            const float angle = (starts[corner] +
                90.f * static_cast<float>(step) / (cornerSteps - 1)) * PI / 180.f;
            const std::size_t index = static_cast<std::size_t>(corner * cornerSteps + step);
            shape.setPoint(index, {
                centers[corner].x + std::cos(angle) * r,
                centers[corner].y + std::sin(angle) * r
            });
        }
    }
    shape.setFillColor(fill);
    shape.setOutlineThickness(outlineThickness);
    shape.setOutlineColor(outline);
    return shape;
}

void drawPanel(sf::RenderWindow& window, sf::Vector2f position,
               sf::Vector2f size, sf::Color fill=panelInk,
               sf::Color rim=panelRim, float radius=16.f) {
    auto shadow = makeRoundedRect(size, radius, {0, 0, 0, 105}, sf::Color::Transparent);
    shadow.setPosition(position + sf::Vector2f{0.f, 5.f});
    window.draw(shadow);
    auto panel = makeRoundedRect(size, radius, fill, rim, 1.f);
    panel.setPosition(position);
    window.draw(panel);
}

void drawButton(sf::RenderWindow& window, sf::Font& font,
                float x, float y, float width, float height,
                const std::string& label, sf::Color fill) {
    const sf::FloatRect bounds({x, y}, {width, height});
    const bool hover = window.hasFocus() &&
        bounds.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)));
    if (hover) fill += sf::Color(22, 21, 16, 0);
    drawPanel(window, {x, y}, {width, height}, fill, hover ? gold : panelRim, 9.f);
    drawCenteredText(window, font, label, x + width / 2.f, y + height / 2.f,
                     height <= 34.f ? 12 : 15, {253, 242, 220}, sf::Text::Bold);
}

void loadTexture(sf::Texture& texture, std::string_view name) {
    const auto asset = findEmbeddedAsset(name);
    if (asset.data && texture.loadFromMemory(asset.data, asset.size))
        texture.setSmooth(true);
}

bool loadFont(sf::Font& font, std::initializer_list<const char*> paths) {
    for (const auto* path : paths) {
        std::error_code error;
        if (std::filesystem::is_regular_file(path, error) && font.openFromFile(path))
            return true;
    }
    return false;
}

void drawBackdrop(sf::RenderWindow& window, const sf::Texture& texture, std::uint8_t shade) {
    if (texture.getSize().x == 0) return;
    const auto screen = sf::Vector2f(window.getSize());
    if (screen.x <= 0.f || screen.y <= 0.f) return;
    const auto previousView = window.getView();
    window.setView(sf::View(sf::FloatRect({0.f, 0.f}, screen)));
    sf::Sprite sprite(texture);
    const auto size = sprite.getLocalBounds().size;
    const float scale = std::max(screen.x / size.x, screen.y / size.y);
    sprite.setScale({scale, scale});
    sprite.setPosition((screen - size * scale) / 2.f);
    window.draw(sprite);
    sf::RectangleShape veil(screen);
    veil.setFillColor({8, 12, 28, shade});
    window.draw(veil);
    window.setView(previousView);
}

void drawSprite(sf::RenderWindow& window, const sf::Texture& texture,
                sf::Vector2f center, float extent, std::uint8_t alpha=255, float rotation=0.f) {
    if (texture.getSize().x == 0) return;
    sf::Sprite sprite(texture);
    const auto size = sprite.getLocalBounds().size;
    const float scale = extent / std::max(size.x, size.y);
    sprite.setOrigin(size / 2.f);
    sprite.setPosition(center);
    sprite.setScale({scale, scale});
    sprite.setRotation(sf::degrees(rotation));
    sprite.setColor({255, 255, 255, alpha});
    window.draw(sprite);
}

sf::Vector2f cellCenter(int x, int y) {
    return {LEFT + (x + 0.5f) * CELL, TOP + (y + 0.5f) * CELL};
}

sf::Color withAlpha(sf::Color color, float alpha) {
    color.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 255.f));
    return color;
}

void drawGlow(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color color) {
    if (radius <= 0.f) return;
    const auto edge = withAlpha(color, 0.f);
    sf::VertexArray glow(sf::PrimitiveType::TriangleFan, 34);
    glow[0] = {center, color};
    for (std::size_t i=1; i<glow.getVertexCount(); ++i) {
        const float angle = (i-1) * 2.f * PI / 32.f;
        glow[i] = {center + sf::Vector2f{std::cos(angle), std::sin(angle)} * radius, edge};
    }
    window.draw(glow);
}

sf::Color mixColor(sf::Color from, sf::Color to, float amount) {
    const auto mix = [amount](std::uint8_t a, std::uint8_t b) {
        return static_cast<std::uint8_t>(a + (b - a) * amount);
    };
    return {mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b), mix(from.a, to.a)};
}

void drawLevelButton(sf::RenderWindow& window, sf::Font& font, const sf::FloatRect& bounds,
                     const std::string& label, const LevelTheme& theme,
                     const sf::Texture& gem, bool selected) {
    constexpr std::size_t sides = 8;
    const bool hover = window.hasFocus() &&
        bounds.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)));
    const sf::Color highlight = withAlpha(theme.rim, 255.f);
    const sf::Color ink{14, 16, 34};
    const sf::Color base = mixColor(theme.button, highlight, hover ? 0.18f : (selected ? 0.09f : 0.f));
    const sf::Color edge = selected ? sf::Color(255, 232, 170)
        : mixColor(highlight, sf::Color::White, hover ? 0.48f : 0.15f);
    const auto cutCorners = [](sf::Vector2f size, float cut) {
        return std::array<sf::Vector2f, sides>{{
            {cut, 0.f}, {size.x - cut, 0.f}, {size.x, cut}, {size.x, size.y - cut},
            {size.x - cut, size.y}, {cut, size.y}, {0.f, size.y - cut}, {0.f, cut}
        }};
    };

    constexpr sf::Vector2f inset{5.f, 5.f};
    auto outer = cutCorners(bounds.size, 13.f);
    auto inner = cutCorners(bounds.size - 2.f * inset, 9.f);
    sf::ConvexShape silhouette(sides);
    for (std::size_t i = 0; i < sides; ++i) {
        silhouette.setPoint(i, outer[i]);
        outer[i] += bounds.position;
        inner[i] += bounds.position + inset;
    }
    silhouette.setPosition(bounds.position + sf::Vector2f{0.f, 5.f});
    silhouette.setFillColor({0, 0, 0, 140});
    window.draw(silhouette);
    silhouette.setPosition(bounds.position);
    silhouette.setFillColor(ink);
    silhouette.setOutlineColor(edge);
    silhouette.setOutlineThickness(selected || hover ? 1.8f : 1.f);
    window.draw(silhouette);

    const std::array<float, sides> bevelLight{{0.56f, 0.36f, 0.16f, -0.34f, -0.51f, -0.27f, 0.22f, 0.62f}};
    sf::VertexArray bevel(sf::PrimitiveType::Triangles, sides * 6);
    for (std::size_t i = 0; i < sides; ++i) {
        const std::size_t next = (i + 1) % sides;
        const std::size_t vertex = i * 6;
        const float light = bevelLight[i];
        const auto outerColor = mixColor(base, light >= 0.f ? highlight : ink, std::abs(light));
        const auto innerColor = mixColor(outerColor, ink, 0.24f);
        bevel[vertex]     = {outer[i], outerColor};
        bevel[vertex + 1] = {outer[next], outerColor};
        bevel[vertex + 2] = {inner[next], innerColor};
        bevel[vertex + 3] = {outer[i], outerColor};
        bevel[vertex + 4] = {inner[next], innerColor};
        bevel[vertex + 5] = {inner[i], innerColor};
    }
    window.draw(bevel);

    const auto center = bounds.getCenter();
    sf::VertexArray face(sf::PrimitiveType::TriangleFan, sides + 2);
    face[0] = {center, base};
    for (std::size_t i = 0; i <= sides; ++i) {
        const auto point = inner[i % sides];
        const bool top = point.y < center.y;
        face[i + 1] = {point, mixColor(base, top ? highlight : ink, top ? 0.28f : 0.45f)};
    }
    window.draw(face);

    const sf::Vector2f icon{bounds.position.x + 22.f, center.y};
    drawGlow(window, icon, 20.f, withAlpha(highlight, hover ? 155.f : 98.f));
    drawSprite(window, gem, icon, 29.f);
    drawCenteredText(window, font, label, center.x + 10.f, center.y,
                     14, {255, 248, 228}, sf::Text::Bold);

    if (selected) {
        sf::CircleShape marker(4.f, 4);
        marker.setOrigin({4.f, 4.f});
        marker.setPosition(bounds.position + sf::Vector2f{bounds.size.x - 13.f, 13.f});
        marker.setFillColor(edge);
        window.draw(marker);
    }
}

void drawCrystalButton(sf::RenderWindow& window, sf::Font& font, const sf::FloatRect& bounds,
                       const LevelTheme& theme, std::optional<float> hoverTime, std::string_view label) {
    const bool hover = hoverTime.has_value();
    const sf::Color gem = tileColors[theme.gem];
    const sf::Color light = mixColor(gem, sf::Color::White, hover ? 0.57f : 0.36f);
    const sf::Color shadow{7, 11, 28};
    const sf::Color base = mixColor(theme.button, gem, hover ? 0.57f : 0.39f);

    sf::RectangleShape shadowShape(bounds.size + sf::Vector2f{4.f, 4.f});
    shadowShape.setPosition(bounds.position + sf::Vector2f{-2.f, 5.f});
    shadowShape.setFillColor({1, 3, 12, 175});
    window.draw(shadowShape);
    sf::RectangleShape frame(bounds.size);
    frame.setPosition(bounds.position);
    frame.setFillColor(shadow);
    frame.setOutlineColor(withAlpha(light, hover ? 243.f : 175.f));
    frame.setOutlineThickness(hover ? 1.9f : 1.f);
    window.draw(frame);

    constexpr std::size_t sides = 8;
    constexpr std::array<sf::Vector2f, sides> edge{{
        {0.f, 0.f}, {0.47f, 0.f}, {1.f, 0.f}, {1.f, 0.38f},
        {1.f, 1.f}, {0.55f, 1.f}, {0.f, 1.f}, {0.f, 0.62f}
    }};
    constexpr std::array<sf::Vector2f, sides> table{{
        {0.15f, 0.27f}, {0.43f, 0.19f}, {0.83f, 0.24f}, {0.93f, 0.50f},
        {0.83f, 0.73f}, {0.59f, 0.81f}, {0.16f, 0.74f}, {0.073f, 0.49f}
    }};
    constexpr std::array<float, sides> bevelLight{{0.91f, 0.25f, 0.76f, -0.35f, -0.70f, 0.36f, -0.34f, 0.94f}};
    constexpr std::array<float, sides> tableLight{{0.60f, 0.16f, 0.36f, -0.08f, 0.39f, -0.43f, -0.08f, 0.17f}};
    const auto point = [&](sf::Vector2f uv) {
        return bounds.position + sf::Vector2f{uv.x * bounds.size.x, uv.y * bounds.size.y};
    };
    const auto insetPoint = [&](sf::Vector2f uv) {
        return point(uv) + sf::Vector2f{(1.f - 2.f * uv.x) * 2.f, (1.f - 2.f * uv.y) * 2.f};
    };
    const auto shade = [&](float amount) {
        return mixColor(base, amount >= 0.f ? light : shadow, std::abs(amount));
    };

    std::array<sf::Vertex, sides * 6> bevel;
    std::array<sf::Vertex, sides + 2> face;
    face[0] = {point({0.51f, 0.48f}), mixColor(base, shadow, 0.54f)};
    for (std::size_t i = 0; i < sides; ++i) {
        const std::size_t next = (i + 1) % sides;
        const std::size_t vertex = i * 6;
        const auto outer = shade(bevelLight[i]);
        const auto inner = mixColor(outer, shade(tableLight[i]), 0.63f);
        bevel[vertex]     = {insetPoint(edge[i]), outer};
        bevel[vertex + 1] = {insetPoint(edge[next]), outer};
        bevel[vertex + 2] = {point(table[next]), inner};
        bevel[vertex + 3] = {insetPoint(edge[i]), outer};
        bevel[vertex + 4] = {point(table[next]), inner};
        bevel[vertex + 5] = {point(table[i]), inner};
        face[i + 1] = {point(table[i]), shade(tableLight[i])};
    }
    face.back() = face[1];
    window.draw(bevel.data(), bevel.size(), sf::PrimitiveType::Triangles);
    window.draw(face.data(), face.size(), sf::PrimitiveType::TriangleFan);

    const auto drawGlint = [&](sf::Vector2f center, float size, sf::Color color) {
        const auto clear = withAlpha(color, 0.f);
        const auto near = withAlpha(color, color.a * 0.72f);
        const std::array<sf::Vertex, 10> reflection{{
            {center, color},
            {center + sf::Vector2f{-size, 0.f}, clear},
            {center + sf::Vector2f{-1.4f, -1.4f}, near},
            {center + sf::Vector2f{0.f, -size * 0.77f}, clear},
            {center + sf::Vector2f{1.4f, -1.4f}, near},
            {center + sf::Vector2f{size, 0.f}, clear},
            {center + sf::Vector2f{1.4f, 1.4f}, near},
            {center + sf::Vector2f{0.f, size * 0.77f}, clear},
            {center + sf::Vector2f{-1.4f, 1.4f}, near},
            {center + sf::Vector2f{-size, 0.f}, clear}
        }};
        drawGlow(window, center, size * 0.78f, withAlpha(color, color.a * 0.37f));
        window.draw(reflection.data(), reflection.size(), sf::PrimitiveType::TriangleFan);
    };
    const auto whiteLight = mixColor(light, sf::Color::White, 0.74f);
    drawGlint(point(table[0]), 13.f, withAlpha(whiteLight, hover ? 255.f : 233.f));
    drawGlint(point(table[4]), 8.f, withAlpha(mixColor(whiteLight, gold, 0.27f), hover ? 229.f : 175.f));

    if (hoverTime && *hoverTime < 0.68f) {
        const float progress = *hoverTime / 0.68f;
        const float x = 0.11f + progress * 0.78f;
        const auto sheen = withAlpha(whiteLight, 88.f * std::sin(progress * PI));
        const auto clear = withAlpha(sheen, 0.f);
        constexpr float halfWidth = 0.052f;
        constexpr float slant = 0.045f;
        const std::array<sf::Vertex, 6> sweep{{
            {point({x + slant - halfWidth, 0.07f}), clear}, {point({x - slant - halfWidth, 0.93f}), clear},
            {point({x + slant, 0.07f}), sheen}, {point({x - slant, 0.93f}), sheen},
            {point({x + slant + halfWidth, 0.07f}), clear}, {point({x - slant + halfWidth, 0.93f}), clear}
        }};
        window.draw(sweep.data(), sweep.size(), sf::PrimitiveType::TriangleStrip);
    }

    const auto glint = withAlpha(whiteLight, hover ? 210.f : 150.f);
    const auto clear = withAlpha(glint, 0.f);
    const std::array<sf::Vertex, 6> polish{{
        {point({0.022f, 0.064f}), clear}, {point({0.022f, 0.094f}), clear},
        {point({0.18f, 0.064f}), glint}, {point({0.18f, 0.094f}), clear},
        {point({0.59f, 0.064f}), clear}, {point({0.59f, 0.094f}), clear}
    }};
    window.draw(polish.data(), polish.size(), sf::PrimitiveType::TriangleStrip);

    const auto center = bounds.getCenter();
    drawCenteredText(window, font, label, center.x, center.y, 17,
                     {255, 250, 232}, sf::Text::Bold, 1.4f);
}

void drawBurst(sf::RenderWindow& window, sf::Vector2f center, sf::Color accent,
               float progress, float radius, int count) {
    if (progress < 0.f || progress >= 1.f) return;
    const float fade = 1.f - progress;
    drawGlow(window, center, radius * (0.48f + progress), withAlpha(accent, 175.f * fade));
    sf::CircleShape ring(radius * (0.18f + 0.82f * progress), 36);
    ring.setOrigin({ring.getRadius(), ring.getRadius()});
    ring.setPosition(center);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(1.5f);
    ring.setOutlineColor(withAlpha(accent, 230.f * fade));
    window.draw(ring);

    for (int i=0; i<count; ++i) {
        const float angle = i * 2.f * PI / count;
        const float distance = radius * (0.20f + progress * (0.8f + 0.14f * (i % 3)));
        const float size = (3.f + i % 3) * fade;
        sf::CircleShape spark(size, 4);
        spark.setOrigin({size, size});
        spark.setPosition(center + sf::Vector2f{std::cos(angle), std::sin(angle)} * distance);
        spark.setFillColor(withAlpha(i % 2 == 0 ? accent : sf::Color(255, 245, 208), 255.f * fade));
        window.draw(spark);
    }
}

struct BonusEffect {
    Bonus bonus;
    sf::Vector2f source;
    sf::Vector2f target;
    sf::Color tint;
    float impactTime;
    sf::Clock clock;
    std::optional<Tile> companion;
};

void drawBonusEffect(sf::RenderWindow& window, const BonusEffect& effect,
                     const sf::Texture& texture) {
    const float elapsed = effect.clock.getElapsedTime().asSeconds();
    const float windup = effect.impactTime > 0.f
        ? std::clamp(elapsed / effect.impactTime, 0.f, 1.f) : 1.f;
    const float afterImpact = elapsed - effect.impactTime;
    if (effect.bonus == BRUSH || (effect.impactTime > 0.f && windup < 1.f)) {
        float travel = windup;
        if (effect.bonus == BRUSH) travel = std::min(1.f, elapsed / 0.22f);
        auto position = effect.source + (effect.target - effect.source) * travel;
        position.y -= 19.f * std::sin(travel * PI);
        if (effect.bonus == BRUSH && elapsed > 0.22f) {
            const float stroke = (elapsed - 0.22f) * 20.f;
            position += sf::Vector2f{14.f * std::sin(stroke), -10.f * std::cos(stroke)};
        }
        const float rotation = effect.bonus == HAMMER ? -65.f * std::sin(windup * PI) : 0.f;
        drawGlow(window, position, 36.f, withAlpha(effect.tint, 120.f));
        drawSprite(window, texture, position, effect.bonus == HAMMER ? 54.f : 44.f, 255, rotation);
    }
    if (effect.bonus == BOMB && afterImpact >= 0.f && afterImpact < 0.36f) {
        const float blast = afterImpact / 0.36f;
        for (const sf::Vector2f step : {sf::Vector2f{-1.f, 0.f}, {1.f, 0.f}, {0.f, -1.f}, {0.f, 1.f}}) {
            const auto neighbor = effect.target + step * static_cast<float>(CELL);
            if (neighbor.x < LEFT || neighbor.x >= LEFT + COLS * CELL ||
                neighbor.y < TOP || neighbor.y >= TOP + ROWS * CELL) continue;
            drawGlow(window, effect.target + step * (CELL * (0.35f + blast * 0.65f)),
                     40.f, withAlpha(effect.tint, 210.f * (1.f - blast)));
        }
        drawBurst(window, effect.target, effect.tint, blast, 77.f, 17);
    } else if (effect.bonus == HAMMER) {
        drawBurst(window, effect.target, effect.tint, afterImpact / 0.30f, 45.f, 10);
    } else if (effect.bonus == BRUSH) {
        drawBurst(window, effect.target, effect.tint, (elapsed - 0.17f) / 0.31f, 38.f, 10);
    }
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
    if (!loadFont(font, {"/System/Library/Fonts/Supplemental/Arial.ttf",
                         "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                         "C:/Windows/Fonts/arial.ttf"})) {
        return 1;
    }
    sf::Font titleFont;
    const bool titleFontLoaded = loadFont(titleFont, {
        "/System/Library/Fonts/Supplemental/Georgia Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf",
        "C:/Windows/Fonts/georgiab.ttf"
    });
    sf::Font& heading = titleFontLoaded ? titleFont : font;

    std::array<sf::Texture, 5> gemTextures;
    const std::array<std::string, 5> gemFiles{{
        "ruby_heart.png", "sapphire_square.png", "emerald_triangle.png",
        "topaz_diamond.png", "amethyst_circle.png"
    }};
    for (std::size_t i = 0; i < gemFiles.size(); ++i)
        loadTexture(gemTextures[i], "assets/gems/" + gemFiles[i]);

    std::array<sf::Texture, BRUSH + 1> bonusTextures;
    loadTexture(bonusTextures[BOMB], "assets/bonuses/bomb.png");
    loadTexture(bonusTextures[HAMMER], "assets/bonuses/hammer.png");
    loadTexture(bonusTextures[CHEST], "assets/bonuses/chest_closed.png");
    loadTexture(bonusTextures[BRUSH], "assets/bonuses/brush.png");
    sf::Texture openedChest;
    loadTexture(openedChest, "assets/bonuses/chest_open.png");

    sf::Texture menuBackground;
    loadTexture(menuBackground, "assets/backgrounds/menu.jpg");
    std::array<sf::Texture, 5> levelBackgrounds;
    for (std::size_t i = 0; i < levelBackgrounds.size(); ++i)
        loadTexture(levelBackgrounds[i], "assets/backgrounds/level_" + std::to_string(i + 1) + ".jpg");

    auto drawGem = [&](int color, sf::Vector2f center, float size,
                       std::uint8_t alpha=255, float rotation=0.f) {
        if (color < 0 || color >= static_cast<int>(gemTextures.size())) return;
        const auto& texture = gemTextures[color];
        if (texture.getSize().x != 0) {
            drawSprite(window, texture, center, size, alpha, rotation);
        } else {
            const float radius = size * 0.38f;
            sf::CircleShape fallback(radius, 6);
            fallback.setOrigin({radius, radius});
            fallback.setPosition(center);
            fallback.setFillColor(withAlpha(tileColors[color], alpha));
            window.draw(fallback);
        }
    };
    auto drawTile = [&](const Tile& tile, sf::Vector2f center, float extent, std::uint8_t alpha=255) {
        if (tile.bonus != NONE && bonusTextures[tile.bonus].getSize().x != 0)
            drawSprite(window, bonusTextures[tile.bonus], center, extent, alpha);
        else
            drawGem(tile.color, center, extent, alpha);
    };

    Game game;

    using BoardSnapshot = std::array<std::array<Tile, COLS>, ROWS>;
    struct MovingTile { Tile tile; sf::Vector2f start; sf::Vector2f end; };
    struct RemovedTile { Tile tile; sf::Vector2f position; };
    struct NewBonus { Tile tile; sf::Vector2f position; };
    std::vector<MovingTile> fallingGems;
    std::vector<MovingTile> mergingGems;
    std::vector<RemovedTile> fadingGems;
    std::vector<NewBonus> newBonuses;
    std::array<std::array<bool, COLS>, ROWS> animatedCells{};
    sf::Clock animationClock;
    sf::Clock sceneClock;
    const sf::FloatRect* hoveredCrystal = nullptr;
    float crystalHoverStarted = 0.f;
    std::optional<BonusEffect> bonusEffect;
    bool animationActive = false;
    bool resolveSwapAfterAnimation = false;
    bool fastInvalidReturnAnimation = false;
    bool brushRecolorActive = false;
    float boardLeadIn = 0.f;
    constexpr float MERGE_DURATION = 0.46f;
    constexpr float BONUS_POP_DURATION = 0.30f;
    constexpr float FADE_DURATION = 0.17f;
    constexpr float FALL_DURATION = 0.38f;
    constexpr float BRUSH_DURATION = 0.48f;
    int brushTargetX = -1, brushTargetY = -1, brushOldColor = -1, brushNewColor = -1;

    auto captureBoard = [&]() {
        BoardSnapshot snapshot{};
        for (int row = 0; row < ROWS; ++row)
            for (int col = 0; col < COLS; ++col)
                snapshot[row][col] = game.getTile(col, row);
        return snapshot;
    };
    auto beginBoardAnimation = [&](const BoardSnapshot& before, float leadIn=0.f) {
        fallingGems.clear();
        fadingGems.clear();
        mergingGems.clear();
        newBonuses.clear();
        for (auto& row : animatedCells) row.fill(false);

        std::unordered_map<std::uint64_t, RemovedTile> previous;
        std::unordered_set<std::uint64_t> survivingIds;
        std::unordered_map<std::uint64_t, sf::Vector2f> newBonusPositions;
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                const Tile& oldTile = before[y][x];
                const Tile& tile = game.getTile(x, y);
                const auto center = cellCenter(x, y);
                if (oldTile.id != 0) previous.emplace(oldTile.id, RemovedTile{oldTile, center});
                if (tile.id != 0) survivingIds.insert(tile.id);
            }
        }

        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                const Tile& tile = game.getTile(x, y);
                if (tile.id == 0) continue;
                const auto center = cellCenter(x, y);
                const auto old = previous.find(tile.id);
                if (old != previous.end()) {
                    if (old->second.position == center) continue;
                    fallingGems.push_back({tile, old->second.position, center});
                } else if (tile.bonus != NONE) {
                    newBonuses.push_back({tile, center});
                    newBonusPositions.emplace(tile.id, center);
                } else {
                    fallingGems.push_back({tile, {center.x, TOP - CELL * 0.8f}, center});
                }
                animatedCells[y][x] = true;
            }
        }

        std::unordered_map<std::uint64_t, sf::Vector2f> mergeTargets;
        for (const auto& creation : game.getBonusCreations()) {
            const auto destination = newBonusPositions.find(creation.tileId);
            if (destination == newBonusPositions.end()) continue;
            for (auto id : creation.sourceIds) mergeTargets.emplace(id, destination->second);
        }

        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                const Tile& tile = before[y][x];
                if (tile.id == 0 || survivingIds.count(tile.id) != 0) continue;
                const auto center = cellCenter(x, y);
                const auto target = mergeTargets.find(tile.id);
                if (target != mergeTargets.end())
                    mergingGems.push_back({tile, center, target->second});
                else
                    fadingGems.push_back({tile, center});
            }
        }

        boardLeadIn = leadIn;
        animationClock.restart();
        animationActive = !fallingGems.empty() || !fadingGems.empty() || !newBonuses.empty();
    };
    auto activateEffect = [&](Bonus bonus, sf::Vector2i source, sf::Vector2i target,
                              sf::Color tint, float impactTime) {
        bonusEffect = BonusEffect{bonus, cellCenter(source.x, source.y),
                                 cellCenter(target.x, target.y), tint, impactTime, sf::Clock{}, std::nullopt};
    };

    bool gameStarted = false;
    bool levelSelectOpen = false;
    int selectedLevel = -1;
    sf::Vector2i selected(-1,-1);
    bool brushColorChoice = false;
    bool chestChoice = false;
    bool chestRevealing = false;
    sf::Vector2i pendingChest(-1,-1);
    sf::Clock chestFlyClock;
    const std::array<std::string, 4> chestRewards{{"−3 хода", "−100 очков", "+250 очков", "+3 хода"}};
    std::string message = "Выбери две соседние фишки, чтобы поменять их местами.";

    auto resetInteraction = [&]() {
        selected = {-1, -1};
        brushColorChoice = false;
        chestChoice = chestRevealing = false;
        animationActive = resolveSwapAfterAnimation = fastInvalidReturnAnimation = false;
        brushRecolorActive = false;
        boardLeadIn = 0.f;
        bonusEffect.reset();
    };

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (event->is<sf::Event::Resized>()) {
                updateGameView(window);
                continue;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::R:
                        if (gameStarted && !settingsOpen) {
                            game.startLevel(game.getLevel() - 1);
                            resetInteraction();
                            message = "Уровень начат заново.";
                        }
                        break;
                    case sf::Keyboard::Key::N:
                        if (gameStarted && !settingsOpen && !chestRevealing &&
                            !animationActive && !brushRecolorActive && game.nextLevel()) {
                            resetInteraction();
                            message = "Следующий уровень!";
                        }
                        break;
                    case sf::Keyboard::Key::Escape:
                        if (settingsOpen) {
                            settingsOpen = false;
                        } else if (gameStarted) {
                            gameStarted = false;
                            resetInteraction();
                        } else {
                            levelSelectOpen = false;
                        }
                        break;
                    case sf::Keyboard::Key::F11:
                        fullscreen = !fullscreen;
                        settingsFullscreen = fullscreen;
                        createGameWindow(window, fullscreen, resolutionIndex);
                        break;
                    default:
                        break;
                }
                continue;
            }

            const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>();
            if (!mouse) continue;
            const auto logical = window.mapPixelToCoords(mouse->position);
            const int mx = static_cast<int>(std::floor(logical.x));
            const int my = static_cast<int>(std::floor(logical.y));
            const bool leftClick = mouse->button == sf::Mouse::Button::Left;
            const auto hit = [&](int x, int y, int w, int h) {
                return leftClick && insideButton(mx, my, x, y, w, h);
            };

            if (settingsOpen) {
                if (hit(95,260,60,42))
                    resolutionIndex = (resolutionIndex + resolutions.size() - 1) % resolutions.size();
                else if (hit(415,260,60,42))
                    resolutionIndex = (resolutionIndex + 1) % resolutions.size();
                else if (hit(85,310,400,40))
                    settingsFullscreen = !settingsFullscreen;
                else if (hit(85,370,180,42)) {
                    fullscreen = settingsFullscreen;
                    settingsOpen = false;
                    createGameWindow(window, fullscreen, resolutionIndex);
                } else if (hit(300,370,185,42)) {
                    settingsOpen = false;
                }
                continue;
            }
            if (!gameStarted) {
                if (!leftClick) continue;
                if (levelSelectOpen) {
                    if (selectedLevel >= 0 && levelPlay.contains(logical)) {
                        game.startLevel(selectedLevel);
                        gameStarted = true;
                        levelSelectOpen = false;
                        selectedLevel = -1;
                        resetInteraction();
                        message = "Выбери две соседние фишки, чтобы поменять их местами.";
                    } else if (levelBack.contains(logical)) {
                        levelSelectOpen = false;
                        selectedLevel = -1;
                    } else {
                        for (std::size_t i = 0; i < levelButtons.size(); ++i) {
                            if (levelButtons[i].contains(logical)) {
                                selectedLevel = static_cast<int>(i);
                                break;
                            }
                        }
                    }
                } else {
                    if (menuPlay.contains(logical)) {
                        levelSelectOpen = true;
                        selectedLevel = -1;
                    } else if (menuSettings.contains(logical)) {
                        settingsOpen = true;
                        settingsFullscreen = fullscreen;
                    } else if (menuExit.contains(logical)) {
                        window.close();
                        break;
                    }
                }
                continue;
            }

            if (chestRevealing) {
                if (hit(174,408,220,44) && chestFlyClock.getElapsedTime().asSeconds() >= 0.42f)
                    chestRevealing = false;
                continue;
            }
            if (animationActive || brushRecolorActive) continue;

            if (chestChoice) {
                if (!leftClick || chestFlyClock.getElapsedTime().asSeconds() < 0.30f) continue;
                const BoardSnapshot before = captureBoard();
                if (hit(109,390,165,48) && game.openChest(pendingChest.x,pendingChest.y)) {
                    chestRevealing = true;
                    chestChoice = false;
                    chestFlyClock.restart();
                    const int reward = game.getLastChestReward();
                    message = "Из сундука выпало: " + chestRewards[reward] + ".";
                    beginBoardAnimation(before);
                } else if (hit(294,390,165,48) && game.skipChest(pendingChest.x,pendingChest.y)) {
                    chestChoice = false;
                    message = "Сундук оставлен закрытым.";
                    beginBoardAnimation(before);
                }
                continue;
            }
            if (game.isWon() || game.isLost()) {
                if (hit(84,350,400,48)) {
                    if (game.nextLevel()) {
                        resetInteraction();
                        message = "Следующий уровень!";
                    } else if (game.isLost()) {
                        game.startLevel(game.getLevel() - 1);
                        resetInteraction();
                        message = "Уровень начат заново.";
                    }
                } else if (hit(84,410,400,48)) {
                    gameStarted = false;
                    resetInteraction();
                }
                continue;
            }
            if (hit(335,8,110,31)) {
                settingsOpen = true;
                settingsFullscreen = fullscreen;
                continue;
            }
            if (hit(455,8,90,31)) {
                gameStarted = false;
                resetInteraction();
                continue;
            }

            if (brushColorChoice) {
                for (int color = 0; color < 5; ++color) {
                    if (!hit(LEFT + color * 42, 96, 37, 28)) continue;
                    const int oldColor = game.getTile(brushTargetX,brushTargetY).color;
                    if (game.useBrush(selected.x,selected.y,brushTargetX,brushTargetY,color)) {
                        brushOldColor = oldColor;
                        brushNewColor = color;
                        brushRecolorActive = true;
                        animationClock.restart();
                        activateEffect(BRUSH, selected, {brushTargetX,brushTargetY}, tileColors[color], 0.f);
                        message = "Кисть перекрашивает выбранную фишку.";
                    } else {
                        message = "Не удалось перекрасить фишку.";
                    }
                    brushColorChoice = false;
                    selected = {-1,-1};
                    break;
                }
                continue;
            }
            if (mx < LEFT || mx >= LEFT + COLS * CELL || my < TOP || my >= TOP + ROWS * CELL)
                continue;
            const int x = (mx - LEFT) / CELL;
            const int y = (my - TOP) / CELL;
            const Tile& tile = game.getTile(x, y);
            if (mouse->button == sf::Mouse::Button::Right && tile.bonus == BOMB) {
                const BoardSnapshot before = captureBoard();
                if (game.useBomb(x, y)) {
                    activateEffect(BOMB, {x, y}, {x, y}, bonusColors[BOMB], 0.f);
                    beginBoardAnimation(before);
                    selected = {-1,-1};
                    message = "Бомба взорвалась!";
                }
                continue;
            }
            if (!leftClick) continue;

            if (selected.x < 0) {
                if (tile.bonus == CHEST) {
                    pendingChest = {x,y};
                    chestChoice = true;
                    chestFlyClock.restart();
                } else {
                    selected = {x,y};
                    switch (tile.bonus) {
                        case BOMB: message = "Выбери соседнюю клетку или взорви бомбу правой кнопкой."; break;
                        case HAMMER: message = "Выбери фишку, которую нужно разбить."; break;
                        case BRUSH: message = "Выбери фишку, которую нужно перекрасить."; break;
                        default: message = "Выбери соседнюю фишку для обмена."; break;
                    }
                }
                continue;
            }
            if (selected == sf::Vector2i{x,y}) {
                selected = {-1,-1};
                message = "Выделение снято.";
                continue;
            }
            const Bonus selectedBonus = game.getTile(selected.x,selected.y).bonus;
            if (selectedBonus == BRUSH) {
                brushTargetX = x;
                brushTargetY = y;
                brushColorChoice = true;
                message = "Выбери цвет в палитре над полем.";
                continue;
            }

            const BoardSnapshot before = captureBoard();
            if (selectedBonus == BOMB) {
                if (game.moveBomb(selected.x,selected.y,x,y)) {
                    constexpr float flight = 0.19f;
                    auto afterMove = before;
                    std::swap(afterMove[selected.y][selected.x], afterMove[y][x]);
                    activateEffect(BOMB, selected, {x,y}, bonusColors[BOMB], flight);
                    bonusEffect->companion = before[y][x];
                    beginBoardAnimation(afterMove, flight);
                    message = "Бомба перемещена и активирована!";
                } else {
                    message = "Бомбу можно переместить только на соседнюю клетку.";
                }
            } else if (selectedBonus == HAMMER) {
                if (game.useHammer(selected.x,selected.y,x,y)) {
                    constexpr float swing = 0.34f;
                    activateEffect(HAMMER, selected, {x,y}, bonusColors[HAMMER], swing);
                    beginBoardAnimation(before, swing);
                    message = "Молоток разбил фишку.";
                }
            } else if (game.swapTiles(selected.x,selected.y,x,y)) {
                beginBoardAnimation(before);
                resolveSwapAfterAnimation = true;
                message = "Фишки перемещаются.";
            } else {
                message = "Для обмена выбери соседнюю клетку.";
            }
            selected = {-1,-1};
        }
        if (!window.isOpen()) break;

        float animationTime = animationClock.getElapsedTime().asSeconds() - boardLeadIn;
        if (brushRecolorActive && animationClock.getElapsedTime().asSeconds() >= BRUSH_DURATION) {
            brushRecolorActive = false;
            const BoardSnapshot afterRecolor = captureBoard();
            if (game.resolveBrush()) beginBoardAnimation(afterRecolor);
            brushTargetX = brushTargetY = brushOldColor = brushNewColor = -1;
            animationTime = 0.f;
        }
        const auto mergeDelay = [&]() {
            return newBonuses.empty() ? 0.f : (mergingGems.empty() ? FADE_DURATION : MERGE_DURATION);
        };
        const auto fallDelay = [&]() {
            if (resolveSwapAfterAnimation || fastInvalidReturnAnimation) return 0.f;
            return newBonuses.empty() ? FADE_DURATION : mergeDelay() + BONUS_POP_DURATION * 0.64f;
        };
        const auto fallDuration = [&]() {
            if (resolveSwapAfterAnimation) return 0.27f;
            return fastInvalidReturnAnimation ? 0.18f : FALL_DURATION;
        };
        if (animationActive && animationTime >= fallDelay() + fallDuration() + 0.02f) {
            animationActive = false;
            fastInvalidReturnAnimation = false;
            if (resolveSwapAfterAnimation) {
                resolveSwapAfterAnimation = false;
                const auto afterSwap = captureBoard();
                const bool acceptedSwap = game.resolvePendingSwap();
                fastInvalidReturnAnimation = !acceptedSwap;
                beginBoardAnimation(afterSwap);
                message = acceptedSwap ? "Комбинация найдена!" : "Совпадений нет. Фишки возвращаются.";
                animationTime = 0.f;
            }
        }
        if (bonusEffect && bonusEffect->clock.getElapsedTime().asSeconds() >=
            bonusEffect->impactTime + (bonusEffect->bonus == BRUSH ? BRUSH_DURATION : 0.38f)) {
            bonusEffect.reset();
        }

        window.clear({15, 23, 39});
        const int levelIndex = std::clamp(game.getLevel() - 1, 0, 4);
        if (gameStarted)
            drawBackdrop(window, levelBackgrounds[levelIndex], 56);
        else
            drawBackdrop(window, menuBackground, 20);

        const float sceneTime = sceneClock.getElapsedTime().asSeconds();
        const auto drawShade = [&](std::uint8_t opacity) {
            const auto size = sf::Vector2f(window.getSize());
            if (size.x <= 0.f || size.y <= 0.f) return;
            const auto gameView = window.getView();
            window.setView(sf::View(sf::FloatRect({0.f, 0.f}, size)));
            sf::RectangleShape shade(size);
            shade.setFillColor({4, 9, 19, opacity});
            window.draw(shade);
            window.setView(gameView);
        };

        const sf::FloatRect* crystalUnderPointer = nullptr;
        if (!gameStarted) {
            const bool menuFocused = window.hasFocus() && !settingsOpen;
            const auto pointer = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            const auto crystalButton = [&](const sf::FloatRect& bounds, std::string_view label,
                                           const LevelTheme& theme) {
                std::optional<float> hoverTime;
                if (menuFocused && bounds.contains(pointer)) {
                    crystalUnderPointer = &bounds;
                    if (hoveredCrystal != crystalUnderPointer) crystalHoverStarted = sceneTime;
                    hoverTime = sceneTime - crystalHoverStarted;
                }
                drawCrystalButton(window, font, bounds, theme, hoverTime, label);
            };
            if (levelSelectOpen) {
                drawPanel(window, {64.f, 48.f}, {440.f, 80.f}, {9, 17, 33, 247}, gold, 17.f);
                drawCenteredText(window, heading, "Три в диагональ", WIDTH/2.f, 88.f, 37, gold);
                drawPanel(window, {27.f, 139.f}, {514.f, 470.f}, {12, 22, 39, 229}, panelRim, 22.f);
                drawCenteredText(window, heading, "Выбери уровень", WIDTH/2.f, 193.f, 25);
                for (int i = 0; i < static_cast<int>(levelButtons.size()); ++i) {
                    const auto& theme = levelThemes[i];
                    drawLevelButton(window, font, levelButtons[i], "УРОВЕНЬ " + std::to_string(i + 1),
                                    theme, gemTextures[theme.gem], selectedLevel == i);
                }
                if (selectedLevel >= 0) {
                    const auto& theme = levelThemes[selectedLevel];
                    drawPanel(window, {96.f, 372.f}, {376.f, 94.f}, {11, 19, 33, 235}, theme.rim, 10.f);
                    drawCenteredText(window, font, "Цели уровня", WIDTH/2.f, 386.f, 14, gold, sf::Text::Bold);
                    const char* colorNames[] = {"красных","синих","зелёных","жёлтых","фиолетовых"};
                    int goalLine = 0;
                    for (int color = 0; color < 5; ++color) {
                        const int amount = game.getLevelColorTarget(selectedLevel,color);
                        if (amount <= 0) continue;
                        const float y = 410.f + goalLine++ * 22.f;
                        drawGem(color, {133.f,y}, 20.f);
                        drawText(window, font, "Собрать " + std::to_string(amount) + " " +
                                 colorNames[color] + " фишек", 149.f, y - 9.f, 14, mutedText);
                    }
                    drawCenteredText(window, font, std::to_string(game.getLevelMoves(selectedLevel)) +
                                     " ходов", 410.f, 422.f, 15, gold);
                    crystalButton(levelPlay, "НАЧАТЬ ИГРУ", theme);
                }
                crystalButton(levelBack, "НАЗАД", levelThemes[4]);
            } else {
                drawPanel(window, {46.f, 68.f}, {476.f, 405.f}, {10, 20, 38, 217}, panelRim, 24.f);
                const sf::Vector2f emblem{WIDTH / 2.f, 121.f + std::sin(sceneTime * 2.f) * 3.f};
                drawGlow(window, emblem, 54.f, {57, 217, 198, 100});
                drawGem(1, emblem + sf::Vector2f{-28.f, 8.f}, 32.f);
                drawGem(4, emblem + sf::Vector2f{28.f, 8.f}, 32.f);
                drawGem(3, emblem, 57.f);
                drawCenteredText(window, heading, "Три в диагональ", WIDTH/2.f, 182.f, 40, gold);
                sf::RectangleShape rule({150.f, 1.f});
                rule.setPosition({WIDTH / 2.f - 75.f, 218.f});
                rule.setFillColor(panelRim);
                window.draw(rule);
                crystalButton(menuPlay, "НАЧАТЬ ИГРУ", levelThemes[1]);
                crystalButton(menuSettings, "НАСТРОЙКИ", levelThemes[4]);
                crystalButton(menuExit, "ВЫХОД", levelThemes[0]);
            }
        } else {
            const Tile* movingBombCompanion =
                bonusEffect && bonusEffect->companion && animationTime < 0.f ? &*bonusEffect->companion : nullptr;
            const auto isBombCompanion = [&](const Tile& tile) {
                return movingBombCompanion && movingBombCompanion->id == tile.id;
            };
            const auto& theme = levelThemes[levelIndex];
            drawPanel(window, {10.f, 126.f}, {548.f, 444.f}, theme.glass, theme.rim, 19.f);
            for (int y = 0; y < ROWS; ++y) {
                for (int x = 0; x < COLS; ++x) {
                    const bool isSelected = selected == sf::Vector2i{x,y};
                    const bool isBrushTarget = brushColorChoice && x == brushTargetX && y == brushTargetY;
                    const auto center = cellCenter(x,y);
                    auto cell = makeRoundedRect({CELL - 4.f,CELL - 4.f}, 7.f,
                        (x + y) % 2 == 0 ? sf::Color(15, 23, 42, 185) : sf::Color(25, 32, 51, 190),
                        isSelected ? gold : (isBrushTarget ? bonusColors[BRUSH] : sf::Color(228, 218, 207, 28)),
                        isSelected || isBrushTarget ? 2.f : 1.f);
                    cell.setPosition(center - sf::Vector2f{CELL / 2.f - 2.f,CELL / 2.f - 2.f});
                    window.draw(cell);

                    const Tile& tile = game.getTile(x,y);
                    const bool isPopupChest = chestChoice && pendingChest == sf::Vector2i{x,y};
                    if (isPopupChest || isBombCompanion(tile) || (animationActive && animatedCells[y][x]) ||
                        (brushRecolorActive && x == brushTargetX && y == brushTargetY)) continue;
                    if (tile.bonus != NONE) {
                        const auto tint = bonusColors[tile.bonus];
                        const float pulse = std::sin(sceneTime * 4.f + x * 0.8f + y);
                        drawGlow(window, center, 26.f + 2.f * pulse, withAlpha(tint, 115.f + 25.f * pulse));
                        drawTile(tile, center + sf::Vector2f{0.f, pulse * 1.3f}, 42.f);
                    } else {
                        drawTile(tile, center, 46.f);
                    }
                }
            }

            if (brushRecolorActive) {
                const float elapsed = animationClock.getElapsedTime().asSeconds();
                const float blend = std::clamp((elapsed - 0.14f) / 0.28f, 0.f, 1.f);
                const float scale = 1.f + std::sin(blend * PI) * 0.14f;
                const auto center = cellCenter(brushTargetX, brushTargetY);
                const auto alpha = static_cast<std::uint8_t>(255.f * blend);
                drawGem(brushOldColor, center, 46.f * scale, 255 - alpha);
                drawGem(brushNewColor, center, 46.f * scale, alpha);
            }

            if (animationActive) {
                const float move = std::clamp((animationTime - fallDelay()) / fallDuration(), 0.f, 1.f);
                const float eased = 1.f - std::pow(1.f - move, 3.f);
                const bool swapping = resolveSwapAfterAnimation || fastInvalidReturnAnimation;
                const float bounce = !swapping && move > 0.84f
                    ? std::sin((move - 0.84f) * PI / 0.16f) * 3.f : 0.f;
                for (const auto& falling : fallingGems) {
                    if (isBombCompanion(falling.tile)) continue;
                    if (falling.start.y < TOP && animationTime < fallDelay()) continue;
                    const auto center = falling.start + (falling.end - falling.start) * eased;
                    drawTile(falling.tile, center - sf::Vector2f{0.f, bounce},
                             falling.tile.bonus == NONE ? 46.f : 42.f);
                }

                const float fade = std::clamp(animationTime / FADE_DURATION, 0.f, 1.f);
                for (const auto& fading : fadingGems) {
                    if (fade >= 1.f) break;
                    if (isBombCompanion(fading.tile)) continue;
                    if (bonusEffect && animationTime < 0.f &&
                        fading.tile.bonus == bonusEffect->bonus &&
                        fading.position == (bonusEffect->bonus == BOMB ? bonusEffect->target : bonusEffect->source)) continue;
                    drawTile(fading.tile, fading.position, 46.f * (1.f - 0.68f * fade),
                             static_cast<std::uint8_t>(255.f * (1.f - fade)));
                }

                if (animationTime < MERGE_DURATION) {
                    for (std::size_t i = 0; i < mergingGems.size(); ++i) {
                        const auto& merging = mergingGems[i];
                        if (isBombCompanion(merging.tile)) continue;
                        const float delay = std::min(0.12f, i * 0.026f);
                        const float t = std::clamp((animationTime - delay) / (MERGE_DURATION - delay), 0.f, 1.f);
                        const float progress = t * t * (3.f - 2.f * t);
                        auto center = merging.start + (merging.end - merging.start) * progress;
                        center.y -= std::sin(t * PI) * 13.f;
                        drawGem(merging.tile.color, center, 46.f * (1.f - 0.67f * progress),
                                static_cast<std::uint8_t>(255.f * (1.f - 0.22f * progress)), progress * 110.f);
                    }
                }

                const float popTime = animationTime - mergeDelay();
                if (popTime >= 0.f) {
                    const float pop = std::min(popTime / BONUS_POP_DURATION, 1.f);
                    const float lift = std::sin(pop * PI);
                    for (const auto& bonus : newBonuses) {
                        const auto tint = bonusColors[bonus.tile.bonus];
                        drawGlow(window, bonus.position, 27.f, withAlpha(tint, 115.f));
                        drawBurst(window, bonus.position, tint, popTime / 0.40f, 42.f, 11);
                        drawTile(bonus.tile, bonus.position - sf::Vector2f{0.f, lift * 10.f},
                                 42.f * std::min(1.f, 0.40f + pop * 2.f) + lift * 13.f);
                    }
                }
            }
            if (movingBombCompanion) {
                const float travel = std::clamp(1.f + animationTime / boardLeadIn, 0.f, 1.f);
                const auto center = bonusEffect->target + (bonusEffect->source - bonusEffect->target) * travel;
                drawTile(*movingBombCompanion, center, movingBombCompanion->bonus == NONE ? 46.f : 42.f);
            }
            if (bonusEffect) drawBonusEffect(window, *bonusEffect, bonusTextures[bonusEffect->bonus]);

            drawPanel(window, {10.f, 5.f}, {548.f, 116.f}, {12, 22, 37, 244}, panelRim, 14.f);
            drawText(window, heading, "Три в диагональ", 24.f, 9.f, 24, gold);
            drawButton(window, font, 335, 8, 110, 31, "НАСТРОЙКИ", secondaryButton);
            drawButton(window, font, 455, 8, 90, 31, "В МЕНЮ", secondaryButton);
            drawText(window, font, "Уровень  " + std::to_string(game.getLevel()), 24.f, 48.f, 15, mutedText);
            drawText(window, font, "Ходы  " + std::to_string(game.getMoves()), 167.f, 48.f, 15, gold);
            drawText(window, font, "Очки  " + std::to_string(game.getScore()), 288.f, 48.f, 15, mutedText);

            if (brushColorChoice) {
                for (int color = 0; color < 5; ++color) {
                    const float x = LEFT + color * 42.f;
                    drawPanel(window, {x, 96.f}, {37.f, 28.f}, secondaryButton, tileColors[color], 6.f);
                    drawGem(color, {x + 18.f, 110.f}, 23.f);
                }
                drawText(window, font, "Цвет кисти", 242.f, 101.f, 14, mutedText);
            } else {
                drawText(window, font, "Цели", 24.f, 78.f, 14, mutedText);
                int goal = 0;
                for (int color = 0; color < 5; ++color) {
                    const int target = game.getColorTarget(color);
                    if (target == 0) continue;
                    const int progress = std::min(game.getCollectedColor(color), target);
                    const float x = 78.f + goal++ * 145.f;
                    drawGem(color, {x + 11.f, 87.f}, 23.f);
                    drawText(window, font, std::to_string(progress) + " / " + std::to_string(target),
                             x + 27.f, 77.f, 14, mutedText);
                    sf::RectangleShape track({93.f, 3.f});
                    track.setPosition({x+24.f, 102.f});
                    track.setFillColor({108, 129, 154, 100});
                    window.draw(track);
                    track.setSize({93.f * progress / target, 3.f});
                    track.setFillColor(tileColors[color]);
                    window.draw(track);
                }
                drawSprite(window, bonusTextures[CHEST], {399.f, 87.f}, 26.f);
                drawText(window, font, "5 фишек подряд", 416.f, 78.f, 13, mutedText);
            }
            drawPanel(window, {10.f, 579.f}, {548.f, 30.f}, {12, 22, 37, 235}, panelRim, 9.f);
            drawCenteredText(window, font, message, WIDTH/2.f, 594.f, 13, mutedText);

            if ((game.isWon() || game.isLost()) && !animationActive && !brushRecolorActive &&
                !chestChoice && !chestRevealing) {
                drawShade(178);
                drawPanel(window, {62.f, 213.f}, {444.f, 263.f}, panelInk, panelRim, 21.f);
                const std::string result = game.isWon() ? "Уровень пройден!" : "Ходы закончились";
                drawCenteredText(window, heading, result, WIDTH/2.f, 264.f, 30, gold);
                if (game.isWon() && game.getLevel() < 5)
                    drawButton(window, font, 84, 350, 400, 48, "СЛЕДУЮЩИЙ УРОВЕНЬ", primaryButton);
                else if (game.isWon())
                    drawCenteredText(window, font, "Все пять уровней пройдены!", WIDTH/2.f, 374.f, 17, gold);
                else
                    drawButton(window, font, 84, 350, 400, 48, "НАЧАТЬ ЗАНОВО", primaryButton);
                drawButton(window, font, 84, 410, 400, 48, "В ГЛАВНОЕ МЕНЮ", secondaryButton);
            }

            if (chestChoice || chestRevealing) {
                const float elapsed = chestFlyClock.getElapsedTime().asSeconds();
                const float t = std::min(elapsed / 0.42f, 1.f);
                const float ease = 1.f - std::pow(1.f - t, 3.f);
                drawShade(174);
                drawPanel(window, {74.f, 172.f}, {420.f, 305.f}, panelInk, gold, 23.f);
                if (chestChoice) {
                    const sf::Vector2f destination{WIDTH / 2.f, 307.f};
                    const auto start = cellCenter(pendingChest.x, pendingChest.y);
                    auto center = start + (destination - start) * ease;
                    center.y -= 32.f * std::sin(t * PI);
                    drawGlow(window, center, 32.f + 67.f * ease, {249, 182, 83, 140});
                    drawSprite(window, bonusTextures[CHEST], center, 42.f + 104.f * ease,
                               255, -9.f * std::sin(t * PI));
                    drawCenteredText(window, heading, "Найден сундук", WIDTH/2.f, 209.f, 28, gold);
                    if (elapsed >= 0.30f) {
                        drawButton(window, font, 109, 390, 165, 48, "ОТКРЫТЬ", primaryButton);
                        drawButton(window, font, 294, 390, 165, 48, "НЕ ОТКРЫВАТЬ", secondaryButton);
                    }
                } else {
                    const int reward = game.getLastChestReward();
                    const sf::Color rewardColor = reward < 2 ? sf::Color(255, 155, 170) : sf::Color(139, 250, 193);
                    const sf::Vector2f center{WIDTH / 2.f, 294.f};
                    drawCenteredText(window, heading, "Сундук открыт", WIDTH/2.f, 207.f, 28, gold);
                    drawGlow(window, center, 96.f, {252, 186, 97, 150});
                    drawBurst(window, center, gold, elapsed / 0.75f, 109.f, 19);
                    const auto& chest = openedChest.getSize().x != 0 ? openedChest : bonusTextures[CHEST];
                    drawSprite(window, chest, center, 136.f + 18.f * std::sin(t * PI));
                    const float reveal = std::clamp((elapsed - 0.12f) * 4.5f, 0.f, 1.f);
                    drawCenteredText(window, font, chestRewards[reward], WIDTH/2.f, 377.f - (1.f - reveal) * 8.f,
                                     24, withAlpha(rewardColor, reveal * 255.f), sf::Text::Bold);
                    if (elapsed >= 0.42f)
                        drawButton(window, font, 174, 408, 220, 44, "ПРОДОЛЖИТЬ", primaryButton);
                }
            }
        }

        if (settingsOpen) {
            drawShade(184);
            drawPanel(window, {44.f, 172.f}, {480.f, 275.f}, panelInk, gold, 21.f);
            drawCenteredText(window, heading, "Настройки", WIDTH/2.f, 206.f, 28, gold);
            drawCenteredText(window, font, "Разрешение окна", WIDTH/2.f, 242.f, 15, mutedText);
            drawButton(window, font, 95, 260, 60, 42, "‹", secondaryButton);
            drawButton(window, font, 415, 260, 60, 42, "›", secondaryButton);
            const Resolution resolution = resolutions[resolutionIndex];
            drawCenteredText(window, font, std::to_string(resolution.width) + " × " +
                             std::to_string(resolution.height), WIDTH/2.f, 281.f, 20);
            drawButton(window, font, 85, 310, 400, 40,
                       settingsFullscreen ? "✓  ПОЛНОЭКРАННЫЙ РЕЖИМ" : "□  ПОЛНОЭКРАННЫЙ РЕЖИМ",
                       secondaryButton);
            drawButton(window, font, 85, 370, 180, 42, "ПРИМЕНИТЬ", primaryButton);
            drawButton(window, font, 300, 370, 185, 42, "НАЗАД", secondaryButton);
            drawCenteredText(window, font, "Esc — закрыть настройки", WIDTH/2.f, 428.f, 13, mutedText);
        }

        hoveredCrystal = crystalUnderPointer;
        window.display();
    }
    return 0;
}
