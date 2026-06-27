#include "bird_game.h"
#include <iostream>
#include <algorithm>
#include <random>

// ==================== CONSTANTS ====================

const float Bird::SPEED        = 500.0f;
const float Bird::MAX_VELOCITY = 400.0f;
const float Bird::GRAVITY      = 200.0f;
const float Insect::INSECT_SPEED   = 150.0f;
const float EnemyBird::ENEMY_SPEED = 300.0f;

// ==================== BIRD IMPLEMENTATION ====================

Bird::Bird(float start_x, float start_y)
    : GameObject(start_x, start_y, 30.0f, 25.0f), velocity_y(0), velocity_x(0) {}

void Bird::moveUp()    { velocity_y = -SPEED; }
void Bird::moveDown()  { velocity_y =  SPEED; }
void Bird::moveRight() { velocity_x =  SPEED; }
void Bird::moveLeft()  { velocity_x = -SPEED; }

void Bird::update(float deltaTime) {
    // Gravity removed per user request
    // velocity_y += GRAVITY * deltaTime;

    if (velocity_y >  MAX_VELOCITY) velocity_y =  MAX_VELOCITY;
    if (velocity_y < -MAX_VELOCITY) velocity_y = -MAX_VELOCITY;

    y += velocity_y * deltaTime;
    x += velocity_x * deltaTime;

    velocity_x = 0;  // horizontal velocity is set fresh each frame from input
    velocity_y = 0;  // vertical velocity is also set fresh each frame
}

Json::Value Bird::serialize() const {
    Json::Value json;
    json["type"]   = "bird";
    json["x"]      = x;
    json["y"]      = y;
    json["width"]  = width;
    json["height"] = height;
    return json;
}

// ==================== WALL IMPLEMENTATION ====================

Wall::Wall(float y, std::string dir, float gap_position, float gap_sz)
    : GameObject(0, y, 1024, 50), direction(dir), gap_x(gap_position), gap_width(gap_sz) {}

void Wall::update(float /*deltaTime*/) {
    // Walls are stationary; nothing to do
}

Json::Value Wall::serialize() const {
    Json::Value json;
    json["type"]      = "wall";
    json["x"]         = x;
    json["y"]         = y;
    json["width"]     = width;
    json["height"]    = height;
    json["gap_x"]     = gap_x;
    json["gap_width"] = gap_width;
    json["direction"] = direction;
    return json;
}

bool Wall::canPassThrough(const Bird& bird) const {
    float bird_x     = bird.getX();
    float bird_width = bird.getWidth();
    return (bird_x + bird_width > gap_x) && (bird_x < gap_x + gap_width);
}

// ==================== FOOD BASE IMPLEMENTATION ====================

// FIX: Food constructor was declared in the header but never defined here.
// Fruit and Insect both delegate to Food(...) via initializer list,
// so the linker reported "undefined reference to Food::Food(...)".
Food::Food(float x, float y, float w, float h, int pts)
    : GameObject(x, y, w, h), points(pts), eaten(false), lifetime(10.0f) {}

// ==================== FRUIT IMPLEMENTATION ====================

Fruit::Fruit(float x, float y)
    : Food(x, y, 20.0f, 20.0f, 10) {}

void Fruit::update(float deltaTime) {
    lifetime -= deltaTime;
}

Json::Value Fruit::serialize() const {
    Json::Value json;
    json["type"]   = "fruit";
    json["x"]      = x;
    json["y"]      = y;
    json["width"]  = width;
    json["height"] = height;
    json["points"] = points;
    json["eaten"]  = eaten;
    return json;
}

// ==================== INSECT IMPLEMENTATION ====================

Insect::Insect(float x, float y, float screen_w)
    : Food(x, y, 15.0f, 15.0f, 15), velocity_x(INSECT_SPEED), screen_width(screen_w) {}

void Insect::update(float deltaTime) {
    lifetime -= deltaTime;
}

Json::Value Insect::serialize() const {
    Json::Value json;
    json["type"]   = "insect";
    json["x"]      = x;
    json["y"]      = y;
    json["width"]  = width;
    json["height"] = height;
    json["points"] = points;
    json["eaten"]  = eaten;
    return json;
}

// ==================== ENEMY BIRD IMPLEMENTATION ====================

EnemyBird::EnemyBird(float x, float y, float screen_w)
    : GameObject(x, y, 40.0f, 30.0f), velocity_x(-ENEMY_SPEED), screen_width(screen_w) {}

void EnemyBird::update(float deltaTime) {
    x += velocity_x * deltaTime;
}

Json::Value EnemyBird::serialize() const {
    Json::Value json;
    json["type"]   = "enemy";
    json["x"]      = x;
    json["y"]      = y;
    json["width"]  = width;
    json["height"] = height;
    return json;
}

// ==================== GAME ENGINE IMPLEMENTATION ====================

GameEngine::GameEngine(float width, float height)
    : screen_width(width), screen_height(height),
      player(width / 2, height / 2),
      score(0), best_score(0), game_over(false),
      elapsed_time(0), spawn_timer(0),
      spawn_rate(1.5f), enemy_speed_multiplier(1.0f) {

    srand(time(0));
    loadBestScore();

    spawnWall();
    spawnFood();
    spawnEnemy();
}

void GameEngine::update(float deltaTime) {
    if (game_over) return;

    elapsed_time += deltaTime;
    spawn_timer  += deltaTime;

    player.update(deltaTime);

    // Clamp player to screen bounds
    if (player.getY() < 0)
        player.setPosition(player.getX(), 0);
    if (player.getY() + player.getHeight() > screen_height)
        player.setPosition(player.getX(), screen_height - player.getHeight());
    if (player.getX() < 0)
        player.setPosition(0, player.getY());
    if (player.getX() + player.getWidth() > screen_width)
        player.setPosition(screen_width - player.getWidth(), player.getY());

    for (auto& wall   : walls)   wall.update(deltaTime);
    for (auto& fruit  : fruits)  fruit.update(deltaTime);
    for (auto& insect : insects) insect.update(deltaTime);
    for (auto& enemy  : enemies) enemy.update(deltaTime);

    // FIX: Enemy removal condition was reversed.
    // Enemies spawn at x = screen_width and move LEFT (velocity_x < 0).
    // They exit via the LEFT edge, so remove when fully past x = 0.
    // Original code removed at x > screen_width (the spawn point — completely wrong).
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
            [](const EnemyBird& e) { return e.getX() + e.getWidth() < 0.0f; }),
        enemies.end()
    );

    // FIX: Remove eaten food so vectors don't grow forever.
    // Original code only set eaten = true but never erased the objects.
   fruits.erase(
    std::remove_if(fruits.begin(), fruits.end(),
        [](const Fruit& f) { return f.isEaten() || f.isExpired(); }),
    fruits.end()
);
insects.erase(
    std::remove_if(insects.begin(), insects.end(),
        [](const Insect& i) { return i.isEaten() || i.isExpired(); }),
    insects.end()
);

    if (spawn_timer >= spawn_rate) {
        spawn_timer = 0;
        spawnWall();
        spawnFood();
        spawnEnemy();
        updateDifficulty();
    }

    checkCollisions();
}

void GameEngine::handleInput(const std::string& input) {
    if      (input == "up")    player.moveUp();
    else if (input == "down")  player.moveDown();
    else if (input == "left")  player.moveLeft();
    else if (input == "right") player.moveRight();
}

void GameEngine::spawnWall() {
    // FIX: Cap the wall vector to prevent unbounded memory growth.
    // Stationary walls were added every spawn cycle but never removed.
    if (walls.size() >= 8) walls.erase(walls.begin());

    float gap_width = 150.0f;
    float gap_x     = rand() % (int)(screen_width - gap_width);

    bool  from_top = (rand() % 2 == 0);
    float wall_y   = from_top ? 50.0f : screen_height - 100.0f;

    walls.push_back(Wall(wall_y, from_top ? "top" : "bottom", gap_x, gap_width));
}

void GameEngine::spawnFood() {
    // FIX: Cap food vectors to prevent unbounded growth.
    // Fruits and insects are only removed when eaten, so without a cap
    // they accumulate indefinitely. After ~1 min the JSON written 60x/sec
    // grows so large that file I/O exceeds the 16ms frame budget → freeze.
    // Same pattern already applied to walls (capped at 8).
    if (fruits.size()  >= 10) fruits.erase(fruits.begin());
    if (insects.size() >= 10) insects.erase(insects.begin());

    if (rand() % 2 == 0) {
        float fx = rand() % (int)(screen_width  - 20);
        float fy = rand() % (int)(screen_height - 20);
        fruits.push_back(Fruit(fx, fy));
    } else {
        float ix = rand() % (int)(screen_width  - 15);
        float iy = rand() % (int)(screen_height - 15);
        insects.push_back(Insect(ix, iy, screen_width));
    }
}

void GameEngine::spawnEnemy() {

    // prevent unlimited enemy growth
    if(enemies.size() >= 15)
        enemies.erase(enemies.begin());

    float ey = 100.0f + rand() % (int)(screen_height - 200.0f);

    enemies.push_back(EnemyBird(screen_width, ey, screen_width));
}

void GameEngine::checkCollisions() {
    for (const auto& wall : walls) {
        if (player.checkCollision(wall) && !wall.canPassThrough(player)) {
            game_over = true;
            saveBestScore();
            return;
        }
    }

    for (auto& fruit : fruits) {
        if (!fruit.isEaten() && player.checkCollision(fruit)) {
            fruit.setEaten();
            score += fruit.getPoints();
        }
    }

    for (auto& insect : insects) {
        if (!insect.isEaten() && player.checkCollision(insect)) {
            insect.setEaten();
            score += insect.getPoints();
        }
    }

    for (const auto& enemy : enemies) {
        if (player.checkCollision(enemy)) {
            game_over = true;
            saveBestScore();
            return;
        }
    }
}

void GameEngine::updateDifficulty() {
    // FIX: elapsed_time accumulates deltaTime which is in SECONDS.
    // Original threshold was 3000, meaning ~50 minutes — difficulty never scaled.
    // Corrected to 3.0f seconds.
    if (elapsed_time > 3.0f) {
        spawn_rate             *= 0.95f;   // entities spawn faster
        enemy_speed_multiplier *= 1.05f;   // enemies move faster
        elapsed_time = 0;
    }
}

void GameEngine::loadBestScore() {
    std::ifstream file("best_score.txt");
    if (file.is_open()) {
        file >> best_score;
        file.close();
    }
}

void GameEngine::saveBestScore() {
    if (score > best_score) {
        best_score = score;
        std::ofstream file("best_score.txt");
        file << best_score;
        file.close();
    }
}

void GameEngine::saveGameState(const std::string& filename) {
    Json::Value root;

    root["score"]     = score;
    root["best_score"] = best_score;
    root["game_over"] = game_over;

    root["player"] = player.serialize();

    Json::Value wallsArr(Json::arrayValue);
    for (const auto& w : walls) wallsArr.append(w.serialize());
    root["walls"] = wallsArr;

    Json::Value fruitsArr(Json::arrayValue);
    for (const auto& f : fruits)
        if (!f.isEaten()) fruitsArr.append(f.serialize());
    root["fruits"] = fruitsArr;

    Json::Value insectsArr(Json::arrayValue);
    for (const auto& i : insects)
        if (!i.isEaten()) insectsArr.append(i.serialize());
    root["insects"] = insectsArr;

    Json::Value enemiesArr(Json::arrayValue);
    for (const auto& e : enemies) enemiesArr.append(e.serialize());
    root["enemies"] = enemiesArr;

    Json::StreamWriterBuilder writer;
    std::ofstream file(filename);
    file << Json::writeString(writer, root);
    file.close();
}