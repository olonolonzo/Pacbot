// PacBot - a simple Pac-Man game (C++ and SFML 3)
// WHOLE CODE: everything in one file, functions written inside their classes.
// Controls: arrow keys. Score and lives are shown in the window title.

#include <SFML/Graphics.hpp>
#include <cstdlib>     // rand, srand
#include <ctime>       // time
#include <string>      // std::string, std::to_string
#include <vector>      // std::vector

// Size of one square of the map, in pixels
const int TILE = 32;
// Size of the map, in squares
const int ROWS = 16;
const int COLS = 19;

// ================================================================
// CLASS MAZE
// The Maze holds the map, answers questions about it, and draws it.
// ================================================================
class Maze {
private:
    // The map. Every character is one square on the screen:
    //   # = wall    . = dot    o = big dot (power pellet)    space = empty
    // Every row must have exactly 19 characters.
    std::string map[ROWS] = {
        "###################",
        "#........#........#",
        "#o##.###.#.###.##o#",
        "#.................#",
        "#.##.#.#####.#.##.#",
        "#....#...#...#....#",
        "####.###.#.###.####",
        "#.................#",
        "#.##.###.#.###.##.#",
        "#..#.#.#####.#.#..#",
        "#o...............o#",
        "#.##.###.#.###.##.#",
        "#....#... ...#....#",
        "#.##.#.#####.#.##.#",
        "#o...#.......#...o#",
        "###################"
    };

public:
    // Returns true if the square (row, col) is a wall.
    bool isWall(int row, int col) const {
        // Anything outside the map counts as a wall
        if (row < 0 || row >= ROWS || col < 0 || col >= COLS)
            return true;

        return map[row][col] == '#';
    }

    // Removes the dot on this square and returns what it was ('.', 'o' or ' ').
    char eat(int row, int col) {
        char thing = map[row][col];      // what is on this square?

        if (thing == '.' || thing == 'o') {
            map[row][col] = ' ';         // remove it from the map
            return thing;                // tell the caller what was eaten
        }

        return ' ';                      // there was nothing to eat
    }

    // Returns true if there is still at least one dot or power pellet left.
    bool hasDots() const {
        for (int row = 0; row < ROWS; row++) {
            for (int col = 0; col < COLS; col++) {
                if (map[row][col] == '.' || map[row][col] == 'o')
                    return true;
            }
        }
        return false;
    }

    // Draws every square of the map on the window.
    void draw(sf::RenderWindow& window) const {
        // Go through every row and every column of the map
        for (int row = 0; row < ROWS; row++) {
            for (int col = 0; col < COLS; col++) {

                // Pixel position of the top-left corner of this square
                float x = col * TILE;
                float y = row * TILE;

                if (map[row][col] == '#') {
                    // Wall: a blue square
                    sf::RectangleShape wall(sf::Vector2f(TILE, TILE));
                    wall.setFillColor(sf::Color::Blue);
                    wall.setPosition({ x, y });
                    window.draw(wall);
                }
                else if (map[row][col] == '.') {
                    // Dot: a small white circle (radius 3) in the middle of the square
                    sf::CircleShape dot(3);
                    dot.setFillColor(sf::Color::White);
                    dot.setPosition({ x + 13, y + 13 });
                    window.draw(dot);
                }
                else if (map[row][col] == 'o') {
                    // Power pellet: a bigger white circle (radius 8)
                    sf::CircleShape pellet(8);
                    pellet.setFillColor(sf::Color::White);
                    pellet.setPosition({ x + 8, y + 8 });
                    window.draw(pellet);
                }
            }
        }
    }
};

// ================================================================
// CLASS PACMAN
// Pacman moves one square at a time. The player chooses a direction
// with the arrow keys, and Pacman keeps going until he hits a wall.
// ================================================================
class Pacman {
private:
    int row, col;              // the square Pacman is on
    int dRow, dCol;            // the direction he is moving now (-1, 0 or 1)
    int nextDRow, nextDCol;    // the direction the player asked for

public:
    // Constructor: runs when a Pacman is created.
    Pacman() {
        reset();
    }

    // Puts Pacman back at his starting square and stops him.
    void reset() {
        row = 12;
        col = 9;
        dRow = 0;
        dCol = 0;
        nextDRow = 0;
        nextDCol = 0;
    }

    // Remembers the direction the player wants (called when a key is pressed).
    void setDirection(int r, int c) {
        nextDRow = r;
        nextDCol = c;
    }

    // Moves Pacman one square (the Game calls this every few frames).
    void move(const Maze& maze) {
        // 1. Turn to the wanted direction, if there is no wall that way
        if (!maze.isWall(row + nextDRow, col + nextDCol)) {
            dRow = nextDRow;
            dCol = nextDCol;
        }

        // 2. Move one square forward, if there is no wall in front
        if (!maze.isWall(row + dRow, col + dCol)) {
            row = row + dRow;
            col = col + dCol;
        }
    }

    // Returns Pacman's row.
    int getRow() const {
        return row;
    }

    // Returns Pacman's column.
    int getCol() const {
        return col;
    }

    // Draws Pacman as a yellow circle.
    void draw(sf::RenderWindow& window) const {
        sf::CircleShape body(13);                          // radius 13
        body.setFillColor(sf::Color::Yellow);
        body.setPosition({ col * TILE + 3.f, row * TILE + 3.f });   // +3 centers it in the square
        window.draw(body);
    }
};

// ================================================================
// CLASS GHOST
// A Ghost walks around the maze. Half of the time it chases Pacman,
// the other half it moves randomly. When Pacman eats a power pellet
// the ghost becomes scared (blue) and Pacman can eat it.
// ================================================================
class Ghost {
private:
    int row, col;              // the square the ghost is on
    int startRow, startCol;    // the square it starts on (and returns to when eaten)
    int scaredMoves;           // how many moves it stays scared (0 = not scared)
    sf::Color color;           // its normal color

public:
    // Constructor: sets the start square and the color.
    Ghost(int r, int c, sf::Color ghostColor) {
        startRow = r;
        startCol = c;
        color = ghostColor;
        reset();
    }

    // Puts the ghost back on its start square and makes it normal again.
    void reset() {
        row = startRow;
        col = startCol;
        scaredMoves = 0;
    }

    // Makes the ghost scared for 30 moves (about 6 seconds).
    void makeScared() {
        scaredMoves = 30;
    }

    // Returns true if the ghost is scared (blue).
    bool isScared() const {
        return scaredMoves > 0;
    }

    // Returns the ghost's row.
    int getRow() const {
        return row;
    }

    // Returns the ghost's column.
    int getCol() const {
        return col;
    }

    // Moves the ghost one square (the Game calls this every few frames).
    void move(const Maze& maze, int pacRow, int pacCol) {
        // Count down the scared time
        if (scaredMoves > 0)
            scaredMoves--;

        // The 4 directions: up, down, left, right
        int dRow[4] = { -1, 1, 0, 0 };
        int dCol[4] = { 0, 0, -1, 1 };

        // Make a list of the directions that do not have a wall
        int openDirs[4];
        int count = 0;
        for (int i = 0; i < 4; i++) {
            if (!maze.isWall(row + dRow[i], col + dCol[i])) {
                openDirs[count] = i;
                count++;
            }
        }
        if (count == 0)
            return;                                  // trapped, cannot move

        // Pick a random open direction
        int choice = openDirs[rand() % count];

        // If the ghost is not scared, half of the time pick the direction
        // that brings it closest to Pacman instead
        if (scaredMoves == 0 && rand() % 2 == 0) {
            int bestDistance = 1000000;
            for (int k = 0; k < count; k++) {
                int i = openDirs[k];
                int rowDiff = (row + dRow[i]) - pacRow;
                int colDiff = (col + dCol[i]) - pacCol;
                int distance = rowDiff * rowDiff + colDiff * colDiff;
                if (distance < bestDistance) {
                    bestDistance = distance;
                    choice = i;
                }
            }
        }

        // Move one square in the chosen direction
        row = row + dRow[choice];
        col = col + dCol[choice];
    }

    // Draws the ghost as a colored circle (blue when scared).
    void draw(sf::RenderWindow& window) const {
        sf::CircleShape body(13);
        if (scaredMoves > 0)
            body.setFillColor(sf::Color(40, 40, 255));   // scared = blue
        else
            body.setFillColor(color);                    // normal color
        body.setPosition({ col * TILE + 3.f, row * TILE + 3.f });
        window.draw(body);
    }
};

// ================================================================
// CLASS GAME
// The Game owns the window, the maze, Pacman and the ghosts,
// and runs the main loop: read keys, update, draw.
// ================================================================
class Game {
private:
    Maze maze;                     // the map
    Pacman pacman;                 // the player
    std::vector<Ghost> ghosts;     // the four ghosts
    sf::RenderWindow window;       // the game window

    int score;                     // points
    int lives;                     // lives left
    int frame;                     // counts frames (the game runs at 60 per second)
    bool gameOver;                 // true when all lives are lost
    bool won;                      // true when all dots are eaten

public:
    // Constructor: creates the window, sets the starting values and the ghosts.
    Game() {
        // Create the window, sized to fit the whole map
        window.create(sf::VideoMode({ COLS * TILE, ROWS * TILE }), "PacBot");
        window.setFramerateLimit(60);          // 60 frames per second

        score = 0;
        lives = 3;
        frame = 0;
        gameOver = false;
        won = false;

        // Create the four ghosts: start row, start column, color
        ghosts.push_back(Ghost(7, 6, sf::Color::Red));
        ghosts.push_back(Ghost(7, 8, sf::Color(255, 182, 193)));   // pink
        ghosts.push_back(Ghost(7, 10, sf::Color::Cyan));
        ghosts.push_back(Ghost(7, 12, sf::Color(255, 165, 0)));    // orange
    }

    // The main game loop: keeps going until the window is closed.
    void run() {
        while (window.isOpen()) {
            handleInput();     // 1. read the keyboard
            update();          // 2. move things and check the rules
            draw();            // 3. show everything
        }
    }

    // Reads the window events and the arrow keys.
    void handleInput() {
        // Close the window when the X button is clicked
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        // Arrow keys tell Pacman which way to go (row change, column change)
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
            pacman.setDirection(-1, 0);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
            pacman.setDirection(1, 0);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            pacman.setDirection(0, -1);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            pacman.setDirection(0, 1);
    }

    // Moves Pacman and the ghosts, handles eating, and checks if the game ended.
    void update() {
        if (gameOver || won)
            return;                            // the game has ended, nothing moves

        frame++;

        // Pacman moves once every 8 frames
        if (frame % 8 == 0) {
            pacman.move(maze);

            // Eat whatever is on Pacman's square
            char eaten = maze.eat(pacman.getRow(), pacman.getCol());
            if (eaten == '.')
                score += 10;                   // a dot is worth 10 points
            if (eaten == 'o') {
                score += 50;                   // a power pellet is worth 50 points
                for (int i = 0; i < (int)ghosts.size(); i++)
                    ghosts[i].makeScared();    // and scares all the ghosts
            }

            checkCollisions();
            if (gameOver)
                return;
        }

        // The ghosts move once every 12 frames (a bit slower than Pacman)
        if (frame % 12 == 0) {
            for (int i = 0; i < (int)ghosts.size(); i++)
                ghosts[i].move(maze, pacman.getRow(), pacman.getCol());
            checkCollisions();
        }

        // No dots left means the player wins
        if (!maze.hasDots())
            won = true;
    }

    // Checks if Pacman is on the same square as a ghost.
    void checkCollisions() {
        for (int i = 0; i < (int)ghosts.size(); i++) {

            // Is ghost number i on Pacman's square?
            if (ghosts[i].getRow() == pacman.getRow() && ghosts[i].getCol() == pacman.getCol()) {

                if (ghosts[i].isScared()) {
                    score += 200;              // Pacman eats the scared ghost
                    ghosts[i].reset();         // and it goes back to its start
                }
                else {
                    lives--;                   // the ghost catches Pacman
                    if (lives == 0)
                        gameOver = true;
                    else
                        resetPositions();
                    return;                    // lose only one life at a time
                }
            }
        }
    }

    // Puts Pacman and all ghosts back at the start (after losing a life).
    void resetPositions() {
        pacman.reset();
        for (int i = 0; i < (int)ghosts.size(); i++)
            ghosts[i].reset();
    }

    // Draws the maze, Pacman and the ghosts, and shows the score in the title.
    void draw() {
        window.clear(sf::Color::Black);        // erase the old picture

        maze.draw(window);
        pacman.draw(window);
        for (int i = 0; i < (int)ghosts.size(); i++)
            ghosts[i].draw(window);

        // The score, lives and messages are shown in the window's title bar
        if (won)
            window.setTitle("YOU WIN!  Score: " + std::to_string(score));
        else if (gameOver)
            window.setTitle("GAME OVER  Score: " + std::to_string(score));
        else
            window.setTitle("PacBot   Score: " + std::to_string(score) + "   Lives: " + std::to_string(lives));

        window.display();                      // show the new picture
    }
};

// ================================================================
// MAIN - the program starts here
// ================================================================
int main() {
    // Makes the random ghost moves different every time you play
    srand(time(0));

    Game game;     // creates the window, maze, Pacman and ghosts
    game.run();    // plays until the window is closed
    return 0;
}
