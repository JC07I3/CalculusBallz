#ifndef CHARACTER_H
#define CHARACTER_H

#include <iostream>
#include <string>
#include <vector>

// 函數方塊種類：決定被 dx 微分子彈命中後的真實微分變化
enum class EnemyFuncType {
    CONSTANT,    // 常數算式（積分、極限、級數等）：d/dx = 0 秒殺
    POLYNOMIAL,  // 多項式函數 y = Σ c_i x^i (x = k)：微分降次，可能增血或減血
    EXPONENTIAL, // 指數函數 y = a * e^(b*x) (x = 0)：b=1 無效、b>=2 血量倍增
    TRIG         // 三角函數 y = a * sin/cos(k*x) (x = 1)：無限循環無法秒殺，k>=2 血量暴增
};

// 微分命中結果，供視覺特效區分（秒殺 / 降血 / 無效 / 增血）
enum class DerivativeOutcome {
    KILLED,
    REDUCED,
    NO_EFFECT,
    INCREASED
};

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
    int maxBalls;
    int pendingBallsToFire;

public:
    explicit Player(int health = 100, int initialBalls = 1);

    int getMaxBalls() const;
    int getPendingBalls() const;

    void addBallCapacity(int amount);
    void setPendingBalls(int balls);

    // 覆寫基底類別純虛擬函式：發射彈珠對目標方塊造成傷害
    void attack(Character& target) override;
};

// 敵人類別（公開繼承自 Character）：代表微積分常數或函數方塊
class Enemy : public Character {
private:
    std::string formula;
    int maxHealth;
    int distanceToLine;

    // 函數方塊內部數學狀態
    EnemyFuncType funcType;
    std::vector<int> polyCoeffs; // polyCoeffs[i] 為 x^i 的係數
    int evalX;
    int expCoeffA;
    int expRateB;
    int trigAmpA;
    int trigFreqK;
    int trigPhase; // 0: +sin, 1: +cos, 2: -sin, 3: -cos

    // 2D 物理碰撞矩形與視覺特效狀態
    int gridCol;
    int colSpan;
    float x;
    float y;
    float width;
    float height;
    int hitFlashFrames;
    int buffFlashFrames;

    void rebuildFormulaAndEval(bool updateMaxHp);

public:
    // 常數算式方塊建構子
    Enemy(const std::string& formula,
          int trueHp,
          int distanceToLine,
          int gridCol = 0,
          int colSpan = 1);

    // 工廠靜態方法：建立各類函數方塊
    static Enemy makePolynomial(const std::vector<int>& coeffs, int evalX,
                                int distanceToLine, int gridCol);
    static Enemy makeExponential(int coeffA, int rateB,
                                 int distanceToLine, int gridCol);
    static Enemy makeTrig(int ampA, int freqK, int phase, int evalX,
                          int distanceToLine, int gridCol);

    const std::string& getFormula() const;
    EnemyFuncType getFuncType() const;
    int getMaxHealth() const;
    int getDistanceToLine() const;
    double getHealthRatio() const;

    int getGridCol() const;
    int getColSpan() const;
    float getX() const;
    float getY() const;
    float getWidth() const;
    float getHeight() const;
    int getHitFlashFrames() const;
    int getBuffFlashFrames() const;

    void setBounds(float newX, float newY, float newW, float newH);
    void triggerHitFlash(int frames = 6);
    void triggerBuffFlash(int frames = 10);
    void tickFlashes();

    // 對本方塊進行一次真實數學微分 d/dx
    DerivativeOutcome applyDerivative();

    void advance();
    bool hasReachedDangerLine() const;

    // 覆寫基底類別純虛擬函式：方塊觸底時直接秒殺玩家
    void attack(Character& target) override;

    // 運算子多載：格式化輸出方塊算式與視覺化血量比例條
    friend std::ostream& operator<<(std::ostream& os, const Enemy& enemy);
};

#endif // CHARACTER_H
