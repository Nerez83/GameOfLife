#pragma once
#include <vector>
#include <SFML/Graphics.hpp>
#include "bit_manip.hpp"
#include "rand_bool.hpp"

// most significant bit - is/is not alive
// last 4 bits - number of neighbors 
typedef uint8_t Cell;

typedef unsigned int uint;
typedef uint_fast32_t idx_t;

class Grid
{
private:
    sf::VertexArray graphGrid;
    std::vector<Cell> cellArray;

    uint width_cells;
    uint height_cells;

    sf::Color alive_color = sf::Color::White;
    sf::Color dead_color = sf::Color::Black;

    idx_t getIndex(uint x, uint y) { return y * width_cells + x; }

    // with the 7 I am accessing the bit with the index 7 and since it starts at 0, 
    // I am accessing the 8th bit of an 8-bit uint (or the most significant number)
    bool isAlive(idx_t idx) { return bit::read(cellArray[idx], 7); }
    bool isAlive(Cell &num) { return bit::read(num, 7); }
    void setCell(idx_t idx);
    void clearCell(idx_t idx);

    void calculateBorders();
    void calculateNeighbors();
    void updateCells();
    void updateCellsSkip(); // skips pushing the update to graphGrid 
    void loadOneTemplate(const std::vector<Cell> &template_array, uint template_width, uint template_height);

public:
    Grid() {}
    Grid(uint init_width_cells, uint init_height_cells);
    ~Grid() {}

        bool isAlive(uint x, uint y) { return bit::read(cellArray[getIndex(x, y)], 7); }

    void nextFrame();
    void nextFrameSkip(uint n); // calculates n frames ahead and calculates and displays the n+1 frame (nextFrameSkip(0) is the same as nextFrame())
    void clearGrid();
    void randGrid();
    sf::VertexArray &getGrid() { return graphGrid; };
    void toggleCell(sf::Vector2u coor);

    void loadTemplate(std::string template_name);

};

