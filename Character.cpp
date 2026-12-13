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
    std::cout << "\n>>> [" << name << "] 鎖定目標，一口氣發射了 "
              << pendingBallsToFire << " 顆彈珠！\n";
    target.takeDamage(pendingBallsToFire);
    pendingBallsToFire = 0;
}

Player& Player::operator+=(int exp) {
    if (exp <= 0) {
        return *this;
    }
    experience += exp;
    std::cout << "[經驗值] 獲得 +" << exp << " EXP！（目前累計："
              << experience << "/" << expToNextLevel << "）\n";

    while (experience >= expToNextLevel) {
        experience -= expToNextLevel;
        ++level;
        expToNextLevel = level * 100;
        const int bonusBalls = 15;
        maxBalls += bonusBalls;
        std::cout << "★ 升級啦！等級提升至 Lv." << level
                  << "！彈珠持有上限永久提升 +" << bonusBalls
                  << " 顆（目前上限：" << maxBalls << " 顆）！\n";
    }
    return *this;
}

// ==================== Enemy 實作 ====================

Enemy::Enemy(const std::string& name,
             const std::string& formula,
             int trueHp,
             int distanceToLine,
             int expReward,
             const std::string& explanation)
    : Character(name, trueHp),
      formula(formula),
      explanation(explanation),
      maxHealth(trueHp > 0 ? trueHp : 1),
      distanceToLine(distanceToLine > 0 ? distanceToLine : 1),
      expReward(expReward > 0 ? expReward : 50) {}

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

void Enemy::advance() {
    if (distanceToLine > 0) {
        --distanceToLine;
    }
}

bool Enemy::hasReachedDangerLine() const {
    return distanceToLine <= 0;
}

void Enemy::attack(Character& target) {
    std::cout << "\n!!! [警報] 微積分方塊「" << name
              << "」已壓到底部警戒線，釋放無限大微積分衝擊波！\n";
    std::cout << "!!! [" << target.getName() << "] 遭到瞬間秒殺！\n";
    target.takeDamage(target.getHealth());
}

std::ostream& operator<<(std::ostream& os, const Enemy& enemy) {
    constexpr int barWidth = 20;
    const double ratio = enemy.getHealthRatio();
    int filled = static_cast<int>(std::round(ratio * barWidth));
    if (enemy.isAlive() && filled == 0) {
        filled = 1; // 方塊尚未歸零時，至少保留 1 格顯示，避免誤判為已死亡
    }
    filled = std::max(0, std::min(filled, barWidth));

    std::string hpBar(static_cast<std::size_t>(filled), '#');
    hpBar.append(static_cast<std::size_t>(barWidth - filled), '-');

    os << "+--------------------------------------------------------------+\n";
    os << "| 目標方塊：" << enemy.name << "\n";
    os << "| 微積分算式：" << enemy.formula << "\n";
    os << "| 剩餘血量比例：[" << hpBar << "] (隱藏數值，請心算推導)\n";
    os << "| 距離底部警戒線：剩餘 " << enemy.distanceToLine << " 格";
    if (enemy.distanceToLine == 1) {
        os << "  << 危險！下回合未擊破將壓線秒殺 >>";
    }
    os << "\n+--------------------------------------------------------------+";
    return os;
}
