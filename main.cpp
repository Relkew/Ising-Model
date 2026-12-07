#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <format>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "IsingModel.h"

namespace
{
    constexpr unsigned WIN_W = 1200;
    constexpr unsigned WIN_H = 700;

    constexpr int    L = 30;              // lattice size (L x L x L)
    constexpr double T_START = 1.0;       // initial temperature
    constexpr double T_MIN   = 0.5;       // auto-ramp start
    constexpr double T_MAX   = 4.0;       // auto-ramp end
    constexpr double T_PLOT_MAX = 4.5;    // right edge of the plot
    constexpr double T_STEP_AUTO = 0.01;  // temperature increment during auto-ramp
    constexpr int    SWEEPS_PER_T = 3;    // sweeps at each temperature during auto-ramp

    // Reference line on the plot.
    // 2.269 is the 2D Onsager value, which matches the code as written (only 4 neighbours are used).
    // If you add the two z-neighbours (true 3D), the value becomes about 4.51.
    constexpr double TC_REF = 2.269;

    constexpr std::size_t MAX_POINTS = 20000;

    // Spin grid (left side)
    constexpr float GRID_X = 40.f, GRID_Y = 90.f, GRID_PX = 600.f;

    // Plot rectangle (right side)
    constexpr float PLOT_LEFT = 740.f, PLOT_RIGHT = 1150.f;
    constexpr float PLOT_TOP  = 190.f, PLOT_BOT   = 590.f;

    void add_rect(std::vector<sf::Vertex>& v, float x, float y, float w, float h, sf::Color col)
    {
        const sf::Vector2f a{x, y}, b{x + w, y}, c{x + w, y + h}, d{x, y + h};
        v.push_back(sf::Vertex{a, col});
        v.push_back(sf::Vertex{b, col});
        v.push_back(sf::Vertex{c, col});
        v.push_back(sf::Vertex{a, col});
        v.push_back(sf::Vertex{c, col});
        v.push_back(sf::Vertex{d, col});
    }

    sf::Vector2f plot_point(double T, double M)
    {
        const float x = PLOT_LEFT + static_cast<float>(T / T_PLOT_MAX) * (PLOT_RIGHT - PLOT_LEFT);
        const float y = PLOT_BOT - static_cast<float>(M) * (PLOT_BOT - PLOT_TOP);
        return {x, y};
    }
}

int main()
{
    double T = T_START;
    IsingModel model(L, T);

    std::deque<std::pair<float, float>> history;   // (T, |M|) after every sweep
    long sweep_count = 0;

    sf::RenderWindow window(sf::VideoMode({WIN_W, WIN_H}), "3D Ising model");
    window.setFramerateLimit(60);

    // Font for labels (macOS system fonts)
    sf::Font font;
    const char* font_paths[] = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc"
    };
    bool have_font = false;
    for (const char* path : font_paths)
    {
        if (font.openFromFile(path)) { have_font = true; break; }
    }
    if (!have_font)
        std::cerr << "Could not load a font; labels will be hidden.\n";

    auto draw_text = [&](const std::string& str, unsigned size, sf::Vector2f pos, sf::Color col)
    {
        if (!have_font) return;
        sf::Text t(font, str, size);
        t.setFillColor(col);
        t.setPosition(pos);
        window.draw(t);
    };

    int  sweeps_per_frame = 2;
    bool paused = false;
    bool auto_ramp = false;
    int  layer = L / 2;      // which z-slice is displayed

    // GIF recording: press G to toggle, frames are saved to ./frames
    bool recording = false;
    int  frame_count = 0;
    std::filesystem::create_directories("frames");

    std::cout << "Controls:\n"
                 "  Left/Right = lower/raise T    Up/Down = sweeps per frame\n"
                 "  A = auto-ramp T from 0.5 to 4.0 (starts from all spins up)\n"
                 "  X = random (hot) start        R = reset to all spins up\n"
                 "  , / . = change displayed layer\n"
                 "  Space = pause    G = record frames    Esc = quit\n";

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                switch (key->code)
                {
                    case sf::Keyboard::Key::Escape: window.close(); break;
                    case sf::Keyboard::Key::Space:  paused = !paused; break;
                    case sf::Keyboard::Key::Up:     sweeps_per_frame = std::min(sweeps_per_frame * 2, 32); break;
                    case sf::Keyboard::Key::Down:   sweeps_per_frame = std::max(sweeps_per_frame / 2, 1); break;
                    case sf::Keyboard::Key::Left:
                        T = std::max(0.05, T - 0.05);
                        model.setTemperature(T);
                        auto_ramp = false;
                        break;
                    case sf::Keyboard::Key::Right:
                        T = std::min(T_PLOT_MAX, T + 0.05);
                        model.setTemperature(T);
                        auto_ramp = false;
                        break;
                    case sf::Keyboard::Key::Comma:  layer = (layer - 1 + L) % L; break;
                    case sf::Keyboard::Key::Period: layer = (layer + 1) % L; break;
                    case sf::Keyboard::Key::A:
                        T = T_MIN;
                        model.setTemperature(T);
                        model.initializeLattice();
                        history.clear();
                        sweep_count = 0;
                        auto_ramp = true;
                        break;
                    case sf::Keyboard::Key::X:
                        model.randomizeLattice();
                        history.clear();
                        sweep_count = 0;
                        auto_ramp = false;
                        break;
                    case sf::Keyboard::Key::R:
                        model.initializeLattice();
                        history.clear();
                        sweep_count = 0;
                        auto_ramp = false;
                        break;
                    case sf::Keyboard::Key::G:
                        recording = !recording;
                        std::cout << (recording ? "Recording...\n" : "Stopped.\n");
                        break;
                    default: break;
                }
            }
        }

        if (!paused)
        {
            for (int s = 0; s < sweeps_per_frame; s++)
            {
                model.sweep();
                sweep_count++;

                history.emplace_back(static_cast<float>(T), static_cast<float>(model.getMagnetization()));
                if (history.size() > MAX_POINTS)
                    history.pop_front();

                if (auto_ramp && sweep_count % SWEEPS_PER_T == 0)
                {
                    T += T_STEP_AUTO;
                    model.setTemperature(T);
                    if (T >= T_MAX)
                        auto_ramp = false;
                }
            }
        }

        const double M = model.getMagnetization();

        window.clear(sf::Color(8, 8, 18));

        // ---- spin grid: one z-layer of the lattice ----
        {
            std::vector<sf::Vertex> cells;
            cells.reserve(static_cast<std::size_t>(L) * L * 6);
            const float cell = GRID_PX / L;
            const sf::Color up_col(255, 150, 60), down_col(60, 120, 220);
            for (int x = 0; x < L; x++)
                for (int y = 0; y < L; y++)
                    add_rect(cells, GRID_X + x * cell, GRID_Y + y * cell, cell - 1.f, cell - 1.f,
                             model.getSpin(x, y, layer) > 0 ? up_col : down_col);
            window.draw(cells.data(), cells.size(), sf::PrimitiveType::Triangles);
        }

        // ---- magnetization vs temperature plot ----
        {
            const sf::Color axis_col(150, 150, 165);
            std::vector<sf::Vertex> axes = {
                sf::Vertex{{PLOT_LEFT, PLOT_TOP}, axis_col}, sf::Vertex{{PLOT_LEFT, PLOT_BOT}, axis_col},
                sf::Vertex{{PLOT_LEFT, PLOT_BOT}, axis_col}, sf::Vertex{{PLOT_RIGHT, PLOT_BOT}, axis_col}
            };
            window.draw(axes.data(), axes.size(), sf::PrimitiveType::Lines);

            // x ticks (temperature)
            for (int k = 0; k <= 4; k++)
            {
                const sf::Vector2f p = plot_point(k, 0.0);
                std::vector<sf::Vertex> tick = {sf::Vertex{p, axis_col}, sf::Vertex{{p.x, p.y + 5.f}, axis_col}};
                window.draw(tick.data(), tick.size(), sf::PrimitiveType::Lines);
                draw_text(std::to_string(k), 14, {p.x - 4.f, p.y + 8.f}, sf::Color(170, 170, 185));
            }
            // y ticks (magnetization)
            for (int k = 0; k <= 2; k++)
            {
                const double v = 0.5 * k;
                const sf::Vector2f p = plot_point(0.0, v);
                std::vector<sf::Vertex> tick = {sf::Vertex{{p.x - 5.f, p.y}, axis_col}, sf::Vertex{p, axis_col}};
                window.draw(tick.data(), tick.size(), sf::PrimitiveType::Lines);
                draw_text(std::format("{:.1f}", v), 14, {p.x - 34.f, p.y - 9.f}, sf::Color(170, 170, 185));
            }

            // reference critical temperature
            const sf::Vector2f tc_top = plot_point(TC_REF, 1.0), tc_bot = plot_point(TC_REF, 0.0);
            std::vector<sf::Vertex> tc = {sf::Vertex{tc_top, sf::Color(90, 160, 90)}, sf::Vertex{tc_bot, sf::Color(90, 160, 90)}};
            window.draw(tc.data(), tc.size(), sf::PrimitiveType::Lines);
            draw_text(std::format("Tc ref = {:.2f}", TC_REF), 14, {tc_top.x + 6.f, tc_top.y}, sf::Color(110, 190, 110));

            // data points
            std::vector<sf::Vertex> pts;
            pts.reserve(history.size() * 6);
            for (const auto& [t, m] : history)
            {
                if (t > T_PLOT_MAX) continue;
                const sf::Vector2f p = plot_point(t, m);
                add_rect(pts, p.x - 1.5f, p.y - 1.5f, 3.f, 3.f, sf::Color(255, 200, 80));
            }
            if (!pts.empty())
                window.draw(pts.data(), pts.size(), sf::PrimitiveType::Triangles);

            // marker for the current state
            std::vector<sf::Vertex> cur;
            const sf::Vector2f cp = plot_point(T, M);
            add_rect(cur, cp.x - 4.f, cp.y - 4.f, 8.f, 8.f, sf::Color(255, 255, 255));
            window.draw(cur.data(), cur.size(), sf::PrimitiveType::Triangles);
        }

        // ---- text ----
        draw_text("3D Ising model (Metropolis)", 26, {40.f, 20.f}, sf::Color(230, 230, 240));
        draw_text(std::format("{} x {} x {} lattice, showing layer z = {}", L, L, L, layer), 16, {40.f, 56.f}, sf::Color(160, 160, 175));

        draw_text(std::format("T = {:.2f}", T), 26, {740.f, 24.f}, sf::Color(230, 230, 240));
        draw_text(std::format("|M| = {:.3f}", M), 26, {740.f, 58.f}, sf::Color(255, 200, 80));
        draw_text(std::format("sweep {}", sweep_count), 18, {740.f, 100.f}, sf::Color(160, 160, 175));
        draw_text(auto_ramp ? "auto-ramping temperature" : (paused ? "paused" : ""), 16, {740.f, 126.f}, sf::Color(110, 190, 110));

        draw_text("Magnetization vs temperature", 20, {PLOT_LEFT, PLOT_TOP - 32.f}, sf::Color(230, 230, 240));
        draw_text("|M|", 14, {PLOT_LEFT - 34.f, PLOT_TOP - 24.f}, sf::Color(170, 170, 185));
        draw_text("T", 14, {PLOT_RIGHT - 6.f, PLOT_BOT + 28.f}, sf::Color(170, 170, 185));

        draw_text("orange = spin up, blue = spin down", 14, {740.f, 640.f}, sf::Color(170, 170, 185));
        draw_text("A: ramp T   X: random start   R: reset", 14, {740.f, 662.f}, sf::Color(170, 170, 185));

        window.display();

        if (recording)
        {
            sf::Texture capture(window.getSize());
            capture.update(window);
            capture.copyToImage().saveToFile(std::format("frames/frame_{:04d}.png", frame_count++));
        }
    }

    return 0;
}