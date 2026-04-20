#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <SDL3/SDL.h>
#include <string>

using namespace std;

const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 800;
const int FPS = 60;

// Lane system
const int NUM_LANES = 10;
const int LANE_WIDTH = SCREEN_WIDTH / NUM_LANES;
const int PLAYER_Y = SCREEN_HEIGHT - 100;

// Difficulty speeds
const float EASY_SPEED = 5.0f;
const float MEDIUM_SPEED = 8.0f;
const float HARD_SPEED = 12.0f;

enum Difficulty { EASY, MEDIUM, HARD };
enum CarType { SEDAN, SUV, TRUCK, SPORTS, MOTORCYCLE };
enum OrbType { COMMON, UNCOMMON, RARE, EPIC, LEGENDARY };
enum Ability {
    SPEED_BOOST, SHIELD, MAGNET, DOUBLE_POINTS, INVISIBLE,
    SLOW_TIME, JUMP_BOOST, LANE_SWITCH, COIN_MULTIPLIER, EXTRA_LIFE
};

struct Color {
    Uint8 r, g, b, a;
};

struct Player {
    float x, y;
    int current_lane;
    float lane_switch_timer;
    bool is_switching;
    float target_y;
    bool vertical_switching;
    float vertical_switch_timer;
    int level;
    int experience;
    Ability current_ability;
    bool ability_active;
    int ability_timer;
    int lives;

    Player() : x(LANE_WIDTH/2), y(PLAYER_Y), current_lane(0), lane_switch_timer(0),
               is_switching(false), target_y(PLAYER_Y), vertical_switching(false),
               vertical_switch_timer(0), level(1), experience(0), current_ability(SPEED_BOOST),
               ability_active(false), ability_timer(0), lives(3) {}
};

struct Car {
    float x, y;
    CarType type;
    float speed;
    int width, height;
    Color color;

    Car(float start_x, CarType car_type, Difficulty diff) : x(start_x), y(-100), type(car_type) {
        switch (car_type) {
            case SEDAN:
                width = 60; height = 30;
                color = {255, 0, 0, 255}; // Red
                break;
            case SUV:
                width = 70; height = 35;
                color = {0, 0, 255, 255}; // Blue
                break;
            case TRUCK:
                width = 80; height = 40;
                color = {0, 255, 0, 255}; // Green
                break;
            case SPORTS:
                width = 65; height = 28;
                color = {255, 255, 0, 255}; // Yellow
                break;
            case MOTORCYCLE:
                width = 25; height = 15;
                color = {255, 0, 255, 255}; // Magenta
                break;
        }

        switch (diff) {
            case EASY: speed = EASY_SPEED + (rand() % 20 - 10) / 10.0f; break;
            case MEDIUM: speed = MEDIUM_SPEED + (rand() % 20 - 10) / 10.0f; break;
            case HARD: speed = HARD_SPEED + (rand() % 20 - 10) / 10.0f; break;
        }
    }
};

struct Orb {
    float x, y;
    int lane;
    bool collected;
    OrbType type;

    Orb(int lane_num) : lane(lane_num), collected(false) {
        x = lane_num * LANE_WIDTH + LANE_WIDTH/2 - 10;
        y = rand() % (SCREEN_HEIGHT - 200) + 50;

        // Rarity: 50% common, 25% uncommon, 15% rare, 7% epic, 3% legendary
        int r = rand() % 100;
        if (r < 50) type = COMMON;
        else if (r < 75) type = UNCOMMON;
        else if (r < 90) type = RARE;
        else if (r < 97) type = EPIC;
        else type = LEGENDARY;
    }
};

class Game {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    const bool* keyState;
    bool running;

    Player player;
    vector<Car> cars;
    vector<Orb> orbs;

    Difficulty difficulty;
    float game_speed;
    int score;
    int spawn_timer;
    int orb_spawn_timer;
    bool game_over;

    const Color COLOR_BLUE = {0, 0, 255, 255};
    const Color COLOR_RED = {255, 0, 0, 255};
    const Color COLOR_GREEN = {0, 255, 0, 255};
    const Color COLOR_GRAY = {128, 128, 128, 255};
    const Color COLOR_WHITE = {255, 255, 255, 255};
    const Color COLOR_BLACK = {0, 0, 0, 255};
    const Color COLOR_YELLOW = {255, 255, 0, 255};
    const Color COLOR_PURPLE = {128, 0, 128, 255};
    const Color COLOR_CYAN = {0, 255, 255, 255};
    const Color COLOR_ORANGE = {255, 165, 0, 255};

public:
    Game(Difficulty diff = MEDIUM) : window(nullptr), renderer(nullptr), running(true),
                                     difficulty(diff), game_speed(3.0f), score(0),
                                     spawn_timer(0), orb_spawn_timer(0), game_over(false) {
        srand(time(0));
        setDifficulty(diff);
    }

    void setDifficulty(Difficulty diff) {
        difficulty = diff;
        switch (diff) {
            case EASY:
                game_speed = EASY_SPEED;
                player.lives = 5;
                break;
            case MEDIUM:
                game_speed = MEDIUM_SPEED;
                player.lives = 3;
                break;
            case HARD:
                game_speed = HARD_SPEED;
                player.lives = 1;
                break;
        }
    }

    bool init() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << endl;
            return false;
        }

        window = SDL_CreateWindow(
            "Street Runner",
            SCREEN_WIDTH,
            SCREEN_HEIGHT,
            SDL_WINDOW_RESIZABLE
        );

        if (!window) {
            cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << endl;
            SDL_Quit();
            return false;
        }

        renderer = SDL_CreateRenderer(window, nullptr);

        if (!renderer) {
            cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << endl;
            SDL_DestroyWindow(window);
            SDL_Quit();
            return false;
        }

        keyState = SDL_GetKeyboardState(NULL);

        return true;
    }

    void handleInput() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;
                case SDL_EVENT_KEY_DOWN:
                    if (!game_over) {
                        if ((event.key.key == SDLK_LEFT || event.key.key == SDLK_A) && !player.is_switching) {
                            if (player.current_lane > 0) {
                                player.current_lane--;
                                player.is_switching = true;
                                player.lane_switch_timer = 10;
                            }
                        }
                        if ((event.key.key == SDLK_RIGHT || event.key.key == SDLK_D) && !player.is_switching) {
                            if (player.current_lane < NUM_LANES - 1) {
                                player.current_lane++;
                                player.is_switching = true;
                                player.lane_switch_timer = 10;
                            }
                        }
                        if (event.key.key == SDLK_W && !player.vertical_switching) {
                            if (player.y > 0) {
                                player.target_y = player.y - 50;
                                player.vertical_switching = true;
                                player.vertical_switch_timer = 10;
                            }
                        }
                        if (event.key.key == SDLK_S && !player.vertical_switching) {
                            if (player.y < SCREEN_HEIGHT - 30) {
                                player.target_y = player.y + 50;
                                player.vertical_switching = true;
                                player.vertical_switch_timer = 10;
                            }
                        }
                        if (event.key.key == SDLK_SPACE && player.current_ability == JUMP_BOOST) {
                            // Special jump ability
                            player.y -= 50;
                        }
                    }
                    if (event.key.key == SDLK_R && game_over) {
                        resetGame();
                    }
                    if (event.key.key == SDLK_Q) {
                        running = false;
                    }
                    break;
            }
        }
    }

    void update() {
        if (game_over) return;

        // Update player lane switching
        if (player.is_switching) {
            player.lane_switch_timer--;
            float target_x = player.current_lane * LANE_WIDTH + LANE_WIDTH/2 - 15;
            player.x += (target_x - player.x) * 0.3f;

            if (player.lane_switch_timer <= 0) {
                player.is_switching = false;
                player.x = target_x;
            }
        }

        // Update player vertical switching
        if (player.vertical_switching) {
            player.vertical_switch_timer--;
            player.y += (player.target_y - player.y) * 0.3f;

            if (player.vertical_switch_timer <= 0) {
                player.vertical_switching = false;
                player.y = player.target_y;
            }
        }

        // Clamp player y position
        player.y = max(0.0f, min((float)SCREEN_HEIGHT - 30, player.y));

        // Update ability timer
        if (player.ability_active) {
            player.ability_timer--;
            if (player.ability_timer <= 0) {
                player.ability_active = false;
            }
        }

        // Update cars
        for (auto it = cars.begin(); it != cars.end(); ) {
            it->y += it->speed;
            if (it->y > SCREEN_HEIGHT + 100) {
                it = cars.erase(it);
                score += 10;
            } else {
                ++it;
            }
        }

        // Update orbs
        for (auto it = orbs.begin(); it != orbs.end(); ) {
            if (it->collected) {
                it = orbs.erase(it);
            } else {
                ++it;
            }
        }

        // Spawn cars
        spawn_timer++;
        int spawn_rate = (difficulty == EASY) ? 15 : (difficulty == MEDIUM) ? 10 : 5;
        if (spawn_timer >= spawn_rate) {
            spawnCar();
            spawn_timer = 0;
        }

        // Spawn orbs every 2 seconds (120 frames at 60 FPS)
        orb_spawn_timer++;
        if (orb_spawn_timer >= 120) {
            spawnOrb();
            orb_spawn_timer = 0;
        }

        // Check collisions
        checkCollisions();

        // Increase game speed over time
        game_speed += 0.0002f;
    }

    void spawnCar() {
        int lane = rand() % NUM_LANES;
        CarType type = static_cast<CarType>(rand() % 5);
        float start_x = lane * LANE_WIDTH + LANE_WIDTH/2 - 30;

        cars.push_back(Car(start_x, type, difficulty));
    }

    void spawnOrb() {
        int lane = rand() % NUM_LANES;
        orbs.push_back(Orb(lane));
    }

    void checkCollisions() {
        // Check car collisions
        for (auto& car : cars) {
            if (player.x < car.x + car.width &&
                player.x + 30 > car.x &&
                player.y < car.y + car.height &&
                player.y + 30 > car.y) {

                if (player.ability_active && player.current_ability == SHIELD) {
                    // Shield protects from one hit
                    player.ability_active = false;
                } else if (player.lives > 1) {
                    player.lives--;
                    // Reset player position
                    player.y = PLAYER_Y;
                    player.x = player.current_lane * LANE_WIDTH + LANE_WIDTH/2 - 15;
                } else {
                    game_over = true;
                }
            }
        }

        // Check orb collisions
        for (auto& orb : orbs) {
            if (!orb.collected &&
                player.x < orb.x + 20 &&
                player.x + 30 > orb.x &&
                player.y < orb.y + 20 &&
                player.y + 30 > orb.y) {

                orb.collected = true;
                int exp_values[] = {5, 10, 20, 50, 100};
                player.experience += exp_values[orb.type];

                // Level up check - smaller gaps
                if (player.experience >= player.level * 20) {
                    if (player.level == 9) {
                        player.current_ability = static_cast<Ability>(rand() % 10);
                        player.ability_active = true;
                        player.ability_timer = 600; // 10 seconds at 60 FPS
                    }
                    player.level++;
                    player.experience = 0;

                    // Reset to level 1 at level 10
                    if (player.level == 10) {
                        player.level = 1;
                    }
                }
            }
        }
    }

    void resetGame() {
        player = Player();
        cars.clear();
        orbs.clear();
        score = 0;
        game_speed = (difficulty == EASY) ? EASY_SPEED : (difficulty == MEDIUM) ? MEDIUM_SPEED : HARD_SPEED;
        spawn_timer = 0;
        orb_spawn_timer = 0;
        game_over = false;
    }

    void drawRect(float x, float y, int w, int h, Color color) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_FRect rect = {x, y, (float)w, (float)h};
        SDL_RenderFillRect(renderer, &rect);
    }

    void drawCircle(float x, float y, int radius, Color color) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        for (int w = 0; w < radius * 2; w++) {
            for (int h = 0; h < radius * 2; h++) {
                int dx = radius - w;
                int dy = radius - h;
                if ((dx*dx + dy*dy) <= (radius * radius)) {
                    SDL_RenderPoint(renderer, x + dx, y + dy);
                }
            }
        }
    }

    void drawText(const char* text, int x, int y, Color color) {
        // Draw black background for contrast
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        drawRect(x - 5, y - 5, 200, 30, COLOR_BLACK);
        // Set color to white for text
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDebugText(renderer, (float)x, (float)y, text);
    }

    void render() {
        // Clear screen with road color
        SDL_SetRenderDrawColor(renderer, 64, 64, 64, 255);
        SDL_RenderClear(renderer);

        // Draw lanes
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (int i = 1; i < NUM_LANES; i++) {
            int x = i * LANE_WIDTH;
            SDL_RenderLine(renderer, x, 0, x, SCREEN_HEIGHT);
        }

        // Draw lane numbers
        for (int i = 0; i < NUM_LANES; i++) {
            string lane_num = to_string(i + 1);
            // Simple text representation with rectangles
            int x = i * LANE_WIDTH + LANE_WIDTH/2 - 10;
            drawRect(x, 10, 20, 20, COLOR_WHITE);
        }

        // Draw cars
        for (auto& car : cars) {
            drawRect(car.x, car.y, car.width, car.height, car.color);

            // Add car details
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_FRect outline = {car.x, car.y, (float)car.width, (float)car.height};
            SDL_RenderRect(renderer, &outline);
        }

        // Draw orbs
        for (auto& orb : orbs) {
            if (!orb.collected) {
                Color orb_color;
                switch (orb.type) {
                    case COMMON: orb_color = COLOR_YELLOW; break;
                    case UNCOMMON: orb_color = COLOR_CYAN; break;
                    case RARE: orb_color = COLOR_GREEN; break;
                    case EPIC: orb_color = COLOR_PURPLE; break;
                    case LEGENDARY: orb_color = COLOR_RED; break;
                }
                drawCircle(orb.x + 10, orb.y + 10, 10, orb_color);
            }
        }

        // Draw player
        Color player_color = COLOR_BLUE;
        if (player.ability_active) {
            switch (player.current_ability) {
                case SHIELD: player_color = COLOR_CYAN; break;
                case INVISIBLE: player_color = {255, 255, 255, 128}; break;
                case SPEED_BOOST: player_color = COLOR_ORANGE; break;
                default: player_color = COLOR_BLUE; break;
            }
        }
        drawRect(player.x, player.y, 30, 30, player_color);

        // Draw ability effects
        if (player.ability_active) {
            switch (player.current_ability) {
                case SPEED_BOOST:
                    // Draw speed lines
                    for (int i = 1; i <= 3; i++) {
                        drawRect(player.x - i * 8, player.y + 10, 5, 10, COLOR_ORANGE);
                        drawRect(player.x - i * 8, player.y + 20, 5, 10, COLOR_ORANGE);
                    }
                    break;
                case SHIELD:
                    // Draw shield circle
                    drawCircle(player.x + 15, player.y + 15, 25, {0, 255, 255, 128});
                    break;
                case MAGNET:
                    // Draw magnet field
                    drawCircle(player.x + 15, player.y + 15, 40, {255, 255, 0, 64});
                    break;
                case INVISIBLE:
                    // Draw fading effect
                    for (int i = 0; i < 5; i++) {
                        drawCircle(player.x + 15, player.y + 15, 15 + i * 3, {255, 255, 255, (Uint8)(50 - i * 10)});
                    }
                    break;
                case SLOW_TIME:
                    // Draw clock effect
                    drawCircle(player.x + 15, player.y + 15, 20, {128, 128, 128, 128});
                    break;
                default:
                    // No special effect
                    break;
            }
        }

        // Draw UI
        drawUI();

        // Draw game over screen
        if (game_over) {
            drawGameOverScreen();
        }

        SDL_RenderPresent(renderer);
    }

    void drawUI() {
        // Level
        string level_text = "Level: " + to_string(player.level);
        drawText(level_text.c_str(), SCREEN_WIDTH - 200, 10, COLOR_WHITE);

        // Orbs to next level -> XP
        string orb_text = "XP: " + to_string(player.experience) + "/" + to_string(player.level * 20);
        drawText(orb_text.c_str(), SCREEN_WIDTH - 200, 40, COLOR_WHITE);

        // Lives
        string lives_text = "Lives: " + to_string(player.lives);
        drawText(lives_text.c_str(), SCREEN_WIDTH - 200, 70, COLOR_WHITE);

        // Current ability
        string ability_names[] = {
            "Speed Boost", "Shield", "Magnet", "Double Points", "Invisible",
            "Slow Time", "Jump Boost", "Lane Switch", "Coin Multiplier", "Extra Life"
        };
        string ability_text = "Ability: " + ability_names[player.current_ability];
        if (player.ability_active) {
            ability_text += " (Active)";
        }
        drawText(ability_text.c_str(), SCREEN_WIDTH - 200, 100, COLOR_WHITE);
    }

    void drawGameOverScreen() {
        // Semi-transparent overlay
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 200);
        SDL_FRect overlay = {0, 0, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &overlay);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        // Game Over text
        drawRect(SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 - 50, 200, 40, COLOR_WHITE);
        drawRect(SCREEN_WIDTH/2 - 80, SCREEN_HEIGHT/2 + 20, 160, 30, COLOR_WHITE);
    }

    bool isRunning() const {
        return running;
    }

    void cleanup() {
        if (renderer) {
            SDL_DestroyRenderer(renderer);
        }
        if (window) {
            SDL_DestroyWindow(window);
        }
        SDL_Quit();
    }
};

int main(int argc, char* argv[]) {
    cout << "Street Runner - Choose Difficulty:" << endl;
    cout << "1. Easy" << endl;
    cout << "2. Medium" << endl;
    cout << "3. Hard" << endl;
    cout << "Enter choice (1-3): ";

    int choice;
    cin >> choice;

    Difficulty diff = MEDIUM;
    switch (choice) {
        case 1: diff = EASY; break;
        case 2: diff = MEDIUM; break;
        case 3: diff = HARD; break;
    }

    Game game(diff);

    if (!game.init()) {
        return 1;
    }

    Uint64 frame_start;
    Uint64 frame_time;
    Uint64 frame_delay = 1000 / FPS;

    cout << "\nStreet Runner" << endl;
    cout << "Controls: LEFT/RIGHT arrows to switch lanes, SPACE for special abilities" << endl;
    cout << "Collect yellow orbs to level up! Every 10 levels = random ability!" << endl;

    while (game.isRunning()) {
        frame_start = SDL_GetTicks();

        game.handleInput();
        game.update();
        game.render();

        frame_time = SDL_GetTicks() - frame_start;
        if (frame_time < frame_delay) {
            SDL_Delay(frame_delay - frame_time);
        }
    }

    game.cleanup();

    return 0;
}