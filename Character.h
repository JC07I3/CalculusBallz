#ifndef CHARACTER_H
#define CHARACTER_H

#include <iostream>
#include <string>

// 純粹抽象基礎類別：代表遊戲中所有角色（玩家與敵方微積分方塊）
class Character {
protected:
    std::string name;
    int health;

public:
    Character(const std::string& name, int health);
    virtual ~Character() = default;

    const std::string& getName() const;
    int getHealth() const;

    virtual void takeDamage(int damage);
    bool isAlive() const;

    // 純虛擬函式：展現多型，由衍生類別實作各自的攻擊行為
    virtual void attack(Character& target) = 0;
};

// 玩家類別（公開繼承自 Character）：扮演彈珠發射器
class Player : public Character {
private:
    int level;
    int experience;
    int expToNextLevel;
    int maxHealth;
    int maxBalls;
    int pendingBallsToFire;

public:
    Player(const std::string& name, int health = 100, int initialBalls = 50);

    int getLevel() const;
    int getExperience() const;
    int getExpToNextLevel() const;
    int getMaxHealth() const;
    int getMaxBalls() const;
    int getPendingBalls() const;

    void addBallCapacity(int amount);
    void setPendingBalls(int balls);
    void revive();

    // 覆寫基底類別純虛擬函式：發射彈珠對目標方塊造成傷害
    void attack(Character& target) override;

    // 運算子多載：處理獲得經驗值與自動升級邏輯
    Player& operator+=(int exp);
};

// 敵人類別（公開繼承自 Character）：代表逐步逼近的微積分算式方塊（含 2D 視窗座標與格位）
class Enemy : public Character {
private:
    std::string formula;
    std::string explanation;
    int maxHealth;
    int distanceToLine;
    int expReward;

    // 2D 物理碰撞矩形與視覺特效狀態
    int gridCol;
    int colSpan;
    float x;
    float y;
    float width;
    float height;
    int hitFlashFrames;

public:
    Enemy(const std::string& name,
          const std::string& formula,
          int trueHp,
          int distanceToLine,
          int expReward,
          const std::string& explanation,
          int gridCol = 0,
          int colSpan = 2);

    const std::string& getFormula() const;
    const std::string& getExplanation() const;
    int getMaxHealth() const;
    int getDistanceToLine() const;
    int getExpReward() const;
    double getHealthRatio() const;

    int getGridCol() const;
    int getColSpan() const;
    float getX() const;
    float getY() const;
    float getWidth() const;
    float getHeight() const;
    int getHitFlashFrames() const;

    void setBounds(float newX, float newY, float newW, float newH);
    void triggerHitFlash(int frames = 6);
    void tickHitFlash();

    void advance();
    bool hasReachedDangerLine() const;

    // 覆寫基底類別純虛擬函式：方塊壓線時直接秒殺玩家
    void attack(Character& target) override;

    // 運算子多載：格式化輸出方塊算式、警戒距離與視覺化血量比例條（不顯示真實血量數字）
    friend std::ostream& operator<<(std::ostream& os, const Enemy& enemy);
};

#endif // CHARACTER_H
