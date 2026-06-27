#ifndef BIRD_GAME_H
#define BIRD_GAME_H

#include <vector>
#include <string>
#include <fstream>
#include <json/json.h>   // resolved by CMakeLists.txt include path fix
#include <cmath>
#include <cstdlib>
#include <ctime>

// ==================== BASE CLASSES ====================

class GameObject {
protected:
    float x, y;
    float width, height;

public:
    GameObject(float x, float y, float w, float h)
        : x(x), y(y), width(w), height(h) {}

    virtual ~GameObject() {}

    virtual void update(float deltaTime) = 0;
    virtual Json::Value serialize() const = 0;

    // FIX: Added missing virtual getType() method.
    // Food::getType() used 'override' but this base declaration didn't exist,
    // which caused a compile-time error.
    virtual std::string getType() const { return "object"; }

    float getX()      const { return x; }
    float getY()      const { return y; }
    float getWidth()  const { return width; }
    float getHeight() const { return height; }

    bool checkCollision(const GameObject& other) const {
        return (x < other.x + other.width  &&
                x + width  > other.x       &&
                y < other.y + other.height &&
                y + height > other.y);
    }
};

// ==================== BIRD (PLAYER) ====================

class Bird : public GameObject {
private:
    float velocity_y;
    float velocity_x;
    static const float SPEED;
    static const float MAX_VELOCITY;
    static const float GRAVITY;

public:
    Bird(float start_x, float start_y);

    void moveUp();
    void moveDown();
    void moveRight();
    void moveLeft();

    void update(float deltaTime) override;
    Json::Value serialize() const override;

    float getVelocityY() const { return velocity_y; }
    void setPosition(float nx, float ny) { x = nx; y = ny; }
};

// ==================== WALL ====================

class Wall : public GameObject {
private:
    std::string direction;  // "top" or "bottom"
    float gap_x;            // starting x of the passable gap
    float gap_width;        // width of the passable gap

public:
    Wall(float y, std::string dir, float gap_position, float gap_sz);

    void update(float deltaTime) override;
    Json::Value serialize() const override;

    bool canPassThrough(const Bird& bird) const;
    std::string getDirection() const { return direction; }
};

// ==================== FOOD (BASE) ====================

class Food : public GameObject {
protected:
    int  points;
    bool eaten;
    float lifetime;

public:
    Food(float x, float y, float w, float h, int pts);
    virtual ~Food() {}

    int  getPoints() const { return points; }
    bool isEaten()   const { return eaten; }
    void setEaten()        { eaten = true; }
    bool isExpired() const { return lifetime <= 0; }   // ADD THIS

    // Now valid: base class declares getType() as virtual above.
    std::string getType() const override { return "food"; }
};

// ==================== FRUIT (STATIONARY) ====================

class Fruit : public Food {
public:
    Fruit(float x, float y);

    void update(float deltaTime) override;
    Json::Value serialize() const override;
};

// ==================== INSECT (MOVING) ====================

class Insect : public Food {
private:
    float velocity_x;
    static const float INSECT_SPEED;
    float screen_width;

public:
    Insect(float x, float y, float screen_w);

    void update(float deltaTime) override;
    Json::Value serialize() const override;
};

// ==================== ENEMY BIRD ====================

class EnemyBird : public GameObject {
private:
    float velocity_x;
    static const float ENEMY_SPEED;
    float screen_width;

public:
    EnemyBird(float x, float y, float screen_w);

    void update(float deltaTime) override;
    Json::Value serialize() const override;

    float getVelocityX() const { return velocity_x; }
};

// ==================== GAME ENGINE ====================

class GameEngine {
private:
    float screen_width, screen_height;

    Bird player;
    std::vector<Wall>      walls;
    std::vector<Fruit>     fruits;
    std::vector<Insect>    insects;
    std::vector<EnemyBird> enemies;

    int   score;
    int   best_score;
    bool  game_over;
    float elapsed_time;
    float spawn_timer;

    float spawn_rate;
    float enemy_speed_multiplier;

    void spawnWall();
    void spawnFood();
    void spawnEnemy();
    void checkCollisions();
    void updateDifficulty();
    void loadBestScore();
    void saveBestScore();

public:
    GameEngine(float width, float height);

    void update(float deltaTime);
    void handleInput(const std::string& input);  // "up","down","left","right"
    void saveGameState(const std::string& filename);

    bool isGameOver()   const { return game_over;   }
    int  getScore()     const { return score;        }
    int  getBestScore() const { return best_score;   }

    const Bird&                   getPlayer()  const { return player;  }
    const std::vector<Wall>&      getWalls()   const { return walls;   }
    const std::vector<Fruit>&     getFruits()  const { return fruits;  }
    const std::vector<Insect>&    getInsects() const { return insects; }
    const std::vector<EnemyBird>& getEnemies() const { return enemies; }
};

#endif
