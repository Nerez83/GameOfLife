#include <cstdlib>
#include <iostream>
#include <fstream>
#include "../include/game.hpp"
#include "../include/rand_bool.hpp"

Game::Game()
{
    uint WINDOW_WIDTH = 800u;
    uint WINDOW_HEIGHT = 600u;

    width_cells = 20;
    height_cells = 20;

    uint fps_limit = 60;
    move_per_frame_multiplier = 30.f;
    float scale_speed = 4;

    inipp::Ini<char> ini;
    std::ifstream is("config.ini");

    // get config
    if (!is)
    {
        std::cerr << "Could not open config.ini. Using default values.\n";
    }
    else
    {
        ini.parse(is);
        inipp::get_value(ini.sections["window"], "WindowWidth", WINDOW_WIDTH);
        inipp::get_value(ini.sections["window"], "WindowHeight", WINDOW_HEIGHT);
        inipp::get_value(ini.sections["window"], "FPSLimit", fps_limit);
        inipp::get_value(ini.sections["grid"], "GridWidth", width_cells);
        inipp::get_value(ini.sections["grid"], "GridHeight", height_cells);
        inipp::get_value(ini.sections["misc"], "MoveSpeedMultiplier", move_per_frame_multiplier);
        inipp::get_value(ini.sections["misc"], "ScaleSpeed", scale_speed);
        inipp::get_value(ini.sections["misc"], "FrameSkip", frame_skip);
        inipp::get_value(ini.sections["template"], "LoadTemplate", load_template);
        inipp::get_value(ini.sections["template"], "PrintTemplateOnStart", print_template);
        inipp::get_value(ini.sections["template"], "TemplateName", template_name);
    }

    scale_per_frame = 1.f + (scale_speed / 100);

    window = sf::RenderWindow(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Game of Life");
    window.setFramerateLimit(fps_limit);

    grid = Grid(width_cells, height_cells);
    gridLines = sf::VertexArray(sf::PrimitiveType::Triangles, (width_cells + height_cells + 2) * 6);

    curr_scale = 1.f;
    seen_center = {width_cells / 2.f, height_cells / 2.f};
    move_per_frame = move_per_frame_multiplier / curr_scale;

    is_in_focus = true;

    // init vertical grid lines
    for (int x = 0; x <= width_cells; x++)
    {

        gridLines[6 * x].position = {(x - grid_lines_width), -grid_lines_width};
        gridLines[(6 * x) + 1].position = {(x + grid_lines_width), -grid_lines_width};
        gridLines[(6 * x) + 2].position = {(x + grid_lines_width), (height_cells + grid_lines_width)};

        gridLines[(6 * x) + 3].position = {(x + grid_lines_width), (height_cells + grid_lines_width)};
        gridLines[(6 * x) + 4].position = {(x - grid_lines_width), (height_cells + grid_lines_width)};
        gridLines[(6 * x) + 5].position = {(x - grid_lines_width), -grid_lines_width};

        for (int i = 0; i < 6; i++)
        {
            gridLines[(6 * x) + i].color = grid_line_color;
        }
    }

    // init horizontal grid lines
    for (int y = 0; y <= height_cells; y++)
    {

        gridLines[6 * (width_cells + 1 + y)].position = {-grid_lines_width, (y + grid_lines_width)};
        gridLines[(6 * (width_cells + 1 + y)) + 1].position = {-grid_lines_width, (y - grid_lines_width)};
        gridLines[(6 * (width_cells + 1 + y)) + 2].position = {(width_cells + grid_lines_width), (y - grid_lines_width)};

        gridLines[(6 * (width_cells + 1 + y)) + 3].position = {(width_cells + grid_lines_width), (y - grid_lines_width)};
        gridLines[(6 * (width_cells + 1 + y)) + 4].position = {(width_cells + grid_lines_width), (y + grid_lines_width)};
        gridLines[(6 * (width_cells + 1 + y)) + 5].position = {-grid_lines_width, (y + grid_lines_width)};

        for (int i = 0; i < 6; i++)
        {
            gridLines[(6 * (width_cells + 1 + y)) + i].color = grid_line_color;
        }
    }

    // init panel
    pnl_drawable.push_back(&panel.background);
    pnl_drawable.push_back(&panel.controls);
    pnl_drawable.push_back(panel.separator.getLine());
    pnl_drawable.push_back(panel.start_button.getRectangle());
    pnl_drawable.push_back(panel.start_button.getText());
    pnl_drawable.push_back(panel.stop_button.getRectangle());
    pnl_drawable.push_back(panel.stop_button.getText());
    pnl_drawable.push_back(panel.clear_button.getRectangle());
    pnl_drawable.push_back(panel.clear_button.getText());
    pnl_drawable.push_back(panel.rand_button.getRectangle());
    pnl_drawable.push_back(panel.rand_button.getText());
    pnl_drawable.push_back(panel.glines_button.getRectangle());
    pnl_drawable.push_back(panel.glines_button.getText());
    pnl_drawable.push_back(panel.center_button.getRectangle());
    pnl_drawable.push_back(panel.center_button.getText());
    pnl_drawable.push_back(panel.fit_button.getRectangle());
    pnl_drawable.push_back(panel.fit_button.getText());
    pnl_drawable.push_back(panel.reload_button.getRectangle());
    pnl_drawable.push_back(panel.reload_button.getText());
    pnl_drawable.push_back(panel.next_button.getRectangle());
    pnl_drawable.push_back(panel.next_button.getText());

    win_size = window.getSize();

    // init background
    panel.background.setFillColor(sf::Color(50, 50, 50));
    panel.background.setPosition({win_size.x - panel.pnl_width, 0.f});

    // init controls
    panel.controls.setFillColor(sf::Color::White);
    panel.controls.setPosition({win_size.x - panel.pnl_width + panel.margin, win_size.y - panel.controls.getGlobalBounds().size.y - panel.margin});

    if (!panel.font.openFromMemory(arial_ttf, arial_ttf_len))
    {
        throw std::runtime_error("Failed to load font");
    }
    panel.controls.setFont(panel.font);

    updatePanelSize();
    centerGrid(true);

    if (load_template && template_name != std::string(""))
    {
        grid.loadTemplate(template_name);
    }

    if (height_cells * width_cells > 500000)
        std::cout << "Warning: Playing with more than 500 000 cells is not recommended." << std::endl;
}

void Game::run()
{
    while (window.isOpen())
    {
        handleEvents();

        if (is_playing)
        {
            if (print_template)
            {
                std::cout << "{";
                for (uint y = 0; y < height_cells; y++)
                {
                    for (uint x = 0; x < width_cells; x++)
                    {
                        std::cout << (int)grid.isAlive(x, y) << ",";
                    }
                    std::cout << "\n";
                }
                std::cout << "};\n";
                is_playing = false;
            }
            if (frame_skip != 0)
            {
                grid.nextFrameSkip(frame_skip);
            }
            else
            {
                grid.nextFrame();
            }
        }

        // render all
        window.clear(background_color);

        window.draw(grid.getGrid(), grid_transform);
        if (is_grid_lines)
        {
            window.draw(gridLines, grid_transform);
        }
        for (sf::Drawable *i : pnl_drawable)
        {
            window.draw(*i);
        }
        window.display();
    }
}

void Game::centerGrid(bool fit_to_scale = false)
{
    win_size = window.getSize();
    grid_transform = sf::Transform::Identity;

    if (fit_to_scale)
    {
        // calculate the scale at which the grid fits in the playing area
        float scale_x = static_cast<float>(win_size.x - panel.pnl_width) / width_cells;
        float scale_y = static_cast<float>(win_size.y) / height_cells;
        curr_scale = std::min(scale_x, scale_y);
    }
    // center and fit the grid to the desired scale
    float scaled_grid_width = width_cells * curr_scale;
    float scaled_grid_height = height_cells * curr_scale;

    float offsetX = (static_cast<float>(win_size.x) - panel.pnl_width - scaled_grid_width) / 2.0f;
    float offsetY = (static_cast<float>(win_size.y) - scaled_grid_height) / 2.f;

    grid_transform.translate({offsetX, offsetY});
    grid_transform.scale({curr_scale, curr_scale});

    seen_center = {width_cells / 2.0f, height_cells / 2.0f};
    move_per_frame = move_per_frame_multiplier / curr_scale;
}
void Game::updatePanelSize()
{
    // update size and position of the panel and everything in it
    // these "magic numbers" are just some factors which work to make the panel layout
    // they were calculated by first having it fixed to some nice value
    // and then everything was made so that all values are relative to the window size
    // the fixed values: win_size = {1600, 1200}
    panel.pnl_width = win_size.x / 4;                         // 400 == 1600 / 4
    panel.btn_width = (panel.pnl_width / 40) * 15;            // 150 == 10 * 15 == (400 / 40) * 15
    panel.btn_height = win_size.y / 24;                       // 50 == ? -> 1200 / 50 == 24 -> 50 == 1200 /24
    panel.middle_space = (panel.pnl_width / 40) * 2;          // 20 == 10 * 2 == (400 / 40) * 2
    panel.margin = (panel.pnl_width / 40) * 4;                // 40 == 10 * 4 == (400 / 40) * 4
    panel.rcol_offset = panel.margin + (panel.btn_width / 2); // distance from the right panel border to the middle of the right button
    panel.lcol_offset = panel.pnl_width - panel.rcol_offset;  // distance from the left panel border to the middle of the left button
    panel.row_height = panel.btn_height + (win_size.y / 40);  // 80 == 50 + 30 (I wanted 30 between the buttons)

    panel.background.setSize({panel.pnl_width, static_cast<float>(win_size.y)});
    panel.background.setPosition({win_size.x - panel.pnl_width, 0.f});
    panel.separator.resize({win_size.x - panel.pnl_width, 0.f}, {win_size.x - panel.pnl_width, static_cast<float>(win_size.y)});

    panel.start_button.setSize({panel.btn_width, panel.btn_height});
    panel.stop_button.setSize({panel.btn_width, panel.btn_height});
    panel.clear_button.setSize({panel.btn_width, panel.btn_height});
    panel.rand_button.setSize({panel.btn_width, panel.btn_height});
    panel.glines_button.setSize({2 * panel.btn_width + panel.middle_space, panel.btn_height});
    panel.center_button.setSize({panel.btn_width, panel.btn_height});
    panel.fit_button.setSize({panel.btn_width, panel.btn_height});
    panel.reload_button.setSize({panel.btn_width, panel.btn_height});
    panel.next_button.setSize({panel.btn_width, panel.btn_height});
    panel.controls.setCharacterSize(panel.pnl_width / 16); // this number just works to not be too big nor too small

    panel.start_button.setPosition({win_size.x - panel.lcol_offset, panel.row_height});
    panel.stop_button.setPosition({win_size.x - panel.rcol_offset, panel.row_height});
    panel.clear_button.setPosition({win_size.x - panel.lcol_offset, 2 * panel.row_height});
    panel.rand_button.setPosition({win_size.x - panel.rcol_offset, 2 * panel.row_height});
    panel.glines_button.setPosition({win_size.x - (panel.pnl_width / 2), 3 * panel.row_height});
    panel.center_button.setPosition({win_size.x - panel.lcol_offset, 4 * panel.row_height});
    panel.fit_button.setPosition({win_size.x - panel.rcol_offset, 4 * panel.row_height});
    panel.reload_button.setPosition({win_size.x - panel.lcol_offset, 5 * panel.row_height});
    panel.next_button.setPosition({win_size.x - panel.rcol_offset, 5 * panel.row_height});
    // set it such that it is panel.margin from the left border and panel.margin from bottom
    panel.controls.setPosition({win_size.x - panel.pnl_width + panel.margin, win_size.y - panel.controls.getGlobalBounds().size.y - panel.margin});
}
void Game::handleEvents()
{
    while (const std::optional<sf::Event> event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }
        else if (event->is<sf::Event::Resized>())
        {
            win_size = window.getSize();
            sf::View view(sf::FloatRect({0.f, 0.f}, sf::Vector2f(win_size)));
            window.setView(view);

            updatePanelSize();
            centerGrid(true); // scales and centers the grid
            // centerGrid(); // only centers the grid

            // doesnt scale or move the grid (or it pushes it so that it is still visible)
            /*
            sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());
            seen_center.x = (((win_size.x - panel.pnl_width) / 2) - (gridBounds.position.x)) / curr_scale;
            seen_center.y = ((win_size.y / 2) - gridBounds.position.y) / curr_scale;

            if (seen_center.x > width_cells)
            {
                grid_transform.translate({seen_center.x - width_cells, 0});
                seen_center.x = width_cells;
            }
            if (seen_center.x < 0)
            {
                grid_transform.translate({-(seen_center.x - width_cells), 0});
                seen_center.x = 0;
            }
            if (seen_center.y > height_cells)
            {
                grid_transform.translate({0, seen_center.y - height_cells});
                seen_center.y = height_cells;
            }
            if (seen_center.y < 0)
            {
                grid_transform.translate({0, -(seen_center.y - height_cells)});
                seen_center.y = 0;
            }
            */
        }
        else if (event->is<sf::Event::FocusGained>())
        {
            is_in_focus = true;
        }
        else if (event->is<sf::Event::FocusLost>())
        {
            is_in_focus = false;
        }
        else if (event->is<sf::Event::MouseEntered>())
        {
            mouse_in_window = true;
        }
        else if (event->is<sf::Event::MouseLeft>())
        {
            mouse_in_window = false;
        }
        if (is_in_focus && mouse_in_window)
        {
            if (auto *mouse = event->getIf<sf::Event::MouseWheelScrolled>())
            {
                // zoom with with the mouse wheel
                sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());
                sf::Vector2i mouse_pos = mouse->position;

                // zooming in: multiplying by scale_per_frame ; zooming out: dividing by scale_per frame
                float scale_factor = mouse->delta > 0 ? scale_per_frame : (1.f / scale_per_frame);
                // where the mouse "is looking" on the grid
                sf::Vector2f mouse_pos_on_grid = {((mouse_pos.x - gridBounds.position.x) / curr_scale), ((mouse_pos.y - gridBounds.position.y) / curr_scale)};

                grid_transform.scale({scale_factor, scale_factor}, mouse_pos_on_grid); // scale the grid with the scale_factor with the center where the mouse "is looking"
                curr_scale *= scale_factor;                                            // update curr_scale
                move_per_frame = move_per_frame_multiplier / curr_scale;               // if it isnt changing with the scale, it can be too slow or too fast
            }
            else if (auto *mouse = event->getIf<sf::Event::MouseButtonPressed>())
            {
                handleMousePressed(mouse);
            }
            else if (auto *mouse = event->getIf<sf::Event::MouseButtonReleased>())
            {
                handleMouseReleased(mouse);
            }
            else
            {
                // if no button is pressed show default color
                panel.start_button.showDefColor();
                panel.stop_button.showDefColor();
                panel.clear_button.showDefColor();
                panel.rand_button.showDefColor();
                panel.glines_button.showDefColor();
                panel.center_button.showDefColor();
                panel.fit_button.showDefColor();
                panel.reload_button.showDefColor();
                panel.next_button.showDefColor();

            }

            // Start/Stop game via spacebar
            if (auto *keyboard = event->getIf<sf::Event::KeyPressed>())
            {
                handleKeyboardControls(keyboard);
            }
        }
    }
    // per frame actions (moving/scaling)
    if (is_in_focus)
    {
        handleKeyboardPerFrame();
    }
}
void Game::handleMousePressed(const sf::Event::MouseButtonPressed *mouse)
{
    if (mouse->button == sf::Mouse::Button::Left)
    {
        // clicking on panel buttons
        // just to change the color of the button, function calls are when th button is released
        sf::Vector2i mouse_pos = mouse->position;
        if (panel.start_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.start_button.clicked();
        }
        else if (panel.stop_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.stop_button.clicked();
        }
        else if (panel.clear_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.clear_button.clicked();
        }
        else if (panel.rand_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.rand_button.clicked();
        }
        else if (panel.glines_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.glines_button.clicked();
        }
        else if (panel.center_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.center_button.clicked();
        }
        else if (panel.fit_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.fit_button.clicked();
        }
        else if (panel.reload_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.reload_button.clicked();
        }
        else if (panel.next_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.next_button.clicked();
        }
        else if (mouse_in_window && !panel.background.getGlobalBounds().contains({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)}) 
            && grid_transform.transformRect(grid.getGrid().getBounds()).contains({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)}))
        {
            // clicking on the grid
            sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());
            uint x_idx = static_cast<uint>((mouse_pos.x - gridBounds.position.x) / curr_scale);
            uint y_idx = static_cast<uint>((mouse_pos.y - gridBounds.position.y) / curr_scale);

            if (x_idx < width_cells && y_idx < height_cells)
            {
                grid.toggleCell({x_idx, y_idx});
            }
        }
    }
}
void Game::handleMouseReleased(const sf::Event::MouseButtonReleased *mouse)
{

    if (mouse->button == sf::Mouse::Button::Left)
    {
        // releasing the panel buttons
        // calling the appropriate function
        sf::Vector2i mouse_pos = mouse->position;
        if (panel.start_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.start_button.released();
            is_playing = true;
        }
        else if (panel.stop_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.stop_button.released();
            is_playing = false;
        }
        else if (panel.clear_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.clear_button.released();
            is_playing = false;
            grid.clearGrid();
        }
        else if (panel.rand_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.rand_button.released();
            grid.randGrid();
        }
        else if (panel.glines_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.glines_button.released();
            is_grid_lines = !is_grid_lines;
        }
        else if (panel.center_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.center_button.released();
            centerGrid();
        }
        else if (panel.fit_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.fit_button.released();
            centerGrid(true);
        }
        else if (panel.reload_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.reload_button.released();
            grid.loadTemplate(template_name);
        }
        else if (panel.next_button.getGlobalBounds().contains(sf::Vector2f({static_cast<float>(mouse_pos.x), static_cast<float>(mouse_pos.y)})))
        {
            panel.next_button.released();
            grid.nextFrame();
        }
    }
}
void Game::handleKeyboardControls(const sf::Event::KeyPressed *keyboard)
{
    // keyboard equivalents of the panel buttons (see controls)
    if (keyboard->code == sf::Keyboard::Key::Space)
    {
        is_playing ? is_playing = false : is_playing = true;
    }
    else if (keyboard->code == sf::Keyboard::Key::C)
    {
        is_playing = false;
        grid.clearGrid();
    }
    else if (keyboard->code == sf::Keyboard::Key::R)
    {
        grid.randGrid();
    }
    else if (keyboard->code == sf::Keyboard::Key::G)
    {
        is_grid_lines = !is_grid_lines;
    }
    else if (keyboard->code == sf::Keyboard::Key::N)
    {
        centerGrid();
    }
    else if (keyboard->code == sf::Keyboard::Key::F)
    {
        centerGrid(true);
    }
    else if (keyboard->code == sf::Keyboard::Key::T)
    {
        grid.loadTemplate(template_name);
    }
    else if (keyboard->code == sf::Keyboard::Key::Enter)
    {
        grid.nextFrame();
    }
}
void Game::handleKeyboardPerFrame()
{
    // movement with arrows
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
        sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());

        grid_transform.translate({-move_per_frame, 0});
        seen_center.x = (((win_size.x - panel.pnl_width) / 2) - (gridBounds.position.x)) / curr_scale;
        if (seen_center.x > width_cells)
        {
            seen_center.x = width_cells;
            grid_transform.translate({move_per_frame, 0});
        }
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
        sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());

        grid_transform.translate({move_per_frame, 0});
        seen_center.x = (((win_size.x - panel.pnl_width) / 2) - (gridBounds.position.x)) / curr_scale;

        if (seen_center.x < 0)
        {
            seen_center.x = 0;
            grid_transform.translate({-move_per_frame, 0});
        }
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
    {
        sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());

        grid_transform.translate({0, move_per_frame});
        seen_center.y = ((win_size.y / 2) - gridBounds.position.y) / curr_scale;
        if (seen_center.y < 0)
        {
            seen_center.y = 0;
            grid_transform.translate({0, -move_per_frame});
        }
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
    {
        sf::FloatRect gridBounds = grid_transform.transformRect(grid.getGrid().getBounds());

        grid_transform.translate({0, -move_per_frame});
        seen_center.y = ((win_size.y / 2) - gridBounds.position.y) / curr_scale;
        if (seen_center.y > height_cells)
        {
            seen_center.y = height_cells;
            grid_transform.translate({0, move_per_frame});
        }
    }
    // zooming in/out
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Add))
    {
        grid_transform.scale({scale_per_frame, scale_per_frame}, seen_center);
        curr_scale *= scale_per_frame;
        move_per_frame = move_per_frame_multiplier / curr_scale;
    }
    else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Subtract))
    {
        grid_transform.scale({1 / scale_per_frame, 1 / scale_per_frame}, seen_center);
        curr_scale = curr_scale / scale_per_frame;
        move_per_frame = move_per_frame_multiplier / curr_scale;
    }
}