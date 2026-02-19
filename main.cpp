#include <SFML/Graphics.hpp>
#include "include/game.hpp"

int main()
{
    try
    {
        Game GoL = Game();
        GoL.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Exception thrown: " << e.what() << '\n';
        return -1;
    }
    catch (...)
    {
        std::cerr << "Exception thrown!\n";
        return -2;
    }
    return 0;
}