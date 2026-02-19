#pragma once 
#include <SFML/Graphics.hpp>

// just a helper to create a line from one point to the other
class Line
{
private:
    sf::RectangleShape line;
    float length;
    float width;
public:
    Line();
    Line(sf::Vector2f begin, sf::Vector2f end, float width, sf::Color color);
    ~Line(){}
    void drawOn(sf::RenderWindow& window);
    void resize(sf::Vector2f begin, sf::Vector2f end);
    sf::RectangleShape* getLine();
};


