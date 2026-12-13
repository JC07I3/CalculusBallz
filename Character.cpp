#include "Character.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

// ==================== Character 實作 ====================

Character::Character(const std::string& name, int health)
    : name(name), health(health > 0 ? health : 0) {}

const std::string& Character::getName() const {
    return name;
}

int Character::getHealth() const {
    return health;
}

void Character::takeDamage(int damage) {
    if (damage < 0) {
        throw std::invalid_argument("傷害值不可為負數。");
    }
    health = (health > damage) ? (health - damage) : 0;
}

bool Character::isAlive() const {
    return health > 0;
}

// ==================== Player 實作 ====================

Player::Player(const std::string& name, int health, int initialBalls)
    : Character(name, health),
      level(1),
      experience(0),
      expToNextLevel(100),
      maxHealth(health > 0 ? health : 100),
      maxBalls(initialBalls > 0 ? initialBalls : 50),
      pendingBallsToFire(0) {}

int Player::getLevel() const {
    return level;
}

int Player::getExperience() const {
    return experience;
}

int Player::getExpToNextLevel() const {
    return expToNextLevel;
}

int Player::getMaxHealth() const {
    return maxHealth;
}

int Player::getMaxBalls() const {
    return maxBalls;
}

int Player::getPendingBalls() const {
    return pendingBallsToFire;
}

void Player::addBallCapacity(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("增加的彈珠上限必須大於 0。");
    }
    maxBalls += amount;
}

void Player::setPendingBalls(int balls) {
    if (balls <= 0) {
        throw std::out_of_range("發射的彈珠數量必須至少為 1 顆，不可為 0 或負數！");
    }
    if (balls > maxBalls) {
        throw std::out_of_range("發射的彈珠數量超過目前持有上限（上限：" +
                                std::to_string(maxBalls) + " 顆）！");
    }
    pendingBallsToFire = balls;
}

void Player::revive() {
    health = maxHealth;
}

void Player::attack(Character& target) {
    if (pendingBallsToFire <= 0) {
        throw std::runtime_error("尚未設定欲發射的彈珠數量，無法發動攻擊！");
    }
    target.takeDamage(pendingBallsToFire);
    pendingBallsToFire = 0;
}

Player& Player::operator+=(int exp) {
    if (exp <= 0) {
        return *this;
    }
    experience += exp;

    while (experience >= expToNextLevel) {
        experience -= expToNextLevel;
        ++level;
        expToNextLevel = level * 100;
        maxBalls += 15;
    }
    return *this;
}

// ==================== Enemy 實作 ====================

Enemy::Enemy(const std::string& name,
             const std::string& formula,
             int trueHp,
             int distanceToLine,
             int expReward,
             const std::string& explanation,
             int gridCol,
             int colSpan)
    : Character(name, trueHp),
      formula(formula),
      explanation(explanation),
      maxHealth(trueHp > 0 ? trueHp : 1),
      distanceToLine(distanceToLine > 0 ? distanceToLine : 1),
      expReward(expReward > 0 ? expReward : 50),
      gridCol(gridCol),
      colSpan(colSpan > 0 ? colSpan : 1),
      x(0.0f),
      y(0.0f),
      width(100.0f),
      height(70.0f),
      hitFlashFrames(0) {}

const std::string& Enemy::getFormula() const {
    return formula;
}

const std::string& Enemy::getExplanation() const {
    return explanation;
}

int Enemy::getMaxHealth() const {
    return maxHealth;
}

int Enemy::getDistanceToLine() const {
    return distanceToLine;
}

int Enemy::getExpReward() const {
    return expReward;
}

double Enemy::getHealthRatio() const {
    if (maxHealth <= 0 || health <= 0) {
        return 0.0;
    }
    return static_cast<double>(health) / static_cast<double>(maxHealth);
}

int Enemy::getGridCol() const {
    return gridCol;
}

int Enemy::getColSpan() const {
    return colSpan;
}

float Enemy::getX() const {
    return x;
}

float Enemy::getY() const {
    return y;
}

float Enemy::getWidth() const {
    return width;
}

float Enemy::getHeight() const {
    return height;
}

int Enemy::getHitFlashFrames() const {
    return hitFlashFrames;
}

void Enemy::setBounds(float newX, float newY, float newW, float newH) {
    x = newX;
    y = newY;
    width = newW;
    height = newH;
}

void Enemy::triggerHitFlash(int frames) {
    hitFlashFrames = frames;
}

void Enemy::tickHitFlash() {
    if (hitFlashFrames > 0) {
        --hitFlashFrames;
    }
}

void Enemy::advance() {
    if (distanceToLine > 0) {
        --distanceToLine;
    }
}

bool Enemy::hasReachedDangerLine() const {
    return distanceToLine <= 0;
}

void Enemy::attack(Character& target) {
    target.takeDamage(target.getHealth());
}

std::ostream& operator<<(std::ostream& os, const Enemy& enemy) {
    constexpr int barWidth = 20;
    const double ratio = enemy.getHealthRatio();
    int filled = static_cast<int>(std::round(ratio * barWidth));
    if (enemy.isAlive() && filled == 0) {
        filled = 1;
    }
    filled = std::max(0, std::min(filled, barWidth));

    std::string hpBar(static_cast<std::size_t>(filled), '#');
    hpBar.append(static_cast<std::size_t>(barWidth - filled), '-');

    os << enemy.name << " | " << enemy.formula
       << " | [" << hpBar << "] | 距離警戒線: " << enemy.distanceToLine << " 格";
    return os;
}
