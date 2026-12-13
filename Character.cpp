#include "Character.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
std::string supDigit(int n) {
    static const char* sup[10] = {
        "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"
    };
    if (n <= 1) {
        return "";
    }
    std::string digits = std::to_string(n);
    std::string out;
    for (char ch : digits) {
        out += sup[ch - '0'];
    }
    return out;
}

std::string formatPolynomial(const std::vector<int>& coeffs, int evalX) {
    std::string expr;
    for (int deg = static_cast<int>(coeffs.size()) - 1; deg >= 0; --deg) {
        int c = coeffs[static_cast<std::size_t>(deg)];
        if (c == 0) {
            continue;
        }
        if (!expr.empty()) {
            expr += (c > 0) ? "+" : "-";
        } else if (c < 0) {
            expr += "-";
        }
        int absC = std::abs(c);
        if (deg == 0) {
            expr += std::to_string(absC);
        } else {
            if (absC != 1) {
                expr += std::to_string(absC);
            }
            expr += "x";
            if (deg >= 2) {
                expr += supDigit(deg);
            }
        }
    }
    if (expr.empty()) {
        return "y=0";
    }
    // 若已微分為常數（只剩常數項），不再顯示 x=...
    bool hasVariable = false;
    for (std::size_t i = 1; i < coeffs.size(); ++i) {
        if (coeffs[i] != 0) {
            hasVariable = true;
            break;
        }
    }
    if (!hasVariable) {
        return "y=" + expr;
    }
    return "y=" + expr + "\nx=" + std::to_string(evalX);
}

std::string formatExponential(int a, int b) {
    std::string coeffStr = (a == 1) ? "" : std::to_string(a);
    std::string expStr = (b == 1) ? "ˣ" : (supDigit(b) + "ˣ");
    return "y=" + coeffStr + "e" + expStr + "\nx=0";
}

std::string formatTrig(int ampA, int freqK, int phase, int evalX) {
    const bool isNeg = (phase == 2 || phase == 3);
    const bool isCos = (phase == 1 || phase == 3);
    std::string sign = isNeg ? "-" : "";
    std::string amp = (ampA == 1) ? "" : std::to_string(ampA);
    std::string fn = isCos ? "cos" : "sin";
    std::string arg = (freqK == 1) ? "x" : (std::to_string(freqK) + "x");
    return "y=" + sign + amp + fn + "(" + arg + ")\nx=" + std::to_string(evalX);
}
} // namespace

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

Player::Player(int health, int initialBalls)
    : Character("Player", health),
      maxBalls(initialBalls > 0 ? initialBalls : 1),
      pendingBallsToFire(0) {}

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
    if (balls <= 0 || balls > maxBalls) {
        throw std::out_of_range("彈珠數量超出有效範圍！");
    }
    pendingBallsToFire = balls;
}

void Player::attack(Character& target) {
    if (pendingBallsToFire <= 0) {
        throw std::runtime_error("尚未設定欲發射的彈珠數量！");
    }
    target.takeDamage(pendingBallsToFire);
    pendingBallsToFire = 0;
}

// ==================== Enemy 實作 ====================

Enemy::Enemy(const std::string& formula,
             int trueHp,
             int distanceToLine,
             int gridCol,
             int colSpan)
    : Character("Block", trueHp),
      formula(formula),
      maxHealth(trueHp > 0 ? trueHp : 1),
      distanceToLine(distanceToLine > 0 ? distanceToLine : 1),
      funcType(EnemyFuncType::CONSTANT),
      evalX(0),
      expCoeffA(1),
      expRateB(1),
      trigAmpA(1),
      trigFreqK(1),
      trigPhase(0),
      gridCol(gridCol),
      colSpan(colSpan > 0 ? colSpan : 1),
      x(0.0f),
      y(0.0f),
      width(100.0f),
      height(60.0f),
      hitFlashFrames(0),
      buffFlashFrames(0) {}

Enemy Enemy::makePolynomial(const std::vector<int>& coeffs, int evalX,
                            int distanceToLine, int gridCol) {
    Enemy e("", 1, distanceToLine, gridCol, 1);
    e.funcType = EnemyFuncType::POLYNOMIAL;
    e.polyCoeffs = coeffs;
    e.evalX = evalX;
    e.rebuildFormulaAndEval(true);
    e.maxHealth = std::max(1, e.health);
    return e;
}

Enemy Enemy::makeExponential(int coeffA, int rateB,
                             int distanceToLine, int gridCol) {
    Enemy e("", 1, distanceToLine, gridCol, 1);
    e.funcType = EnemyFuncType::EXPONENTIAL;
    e.expCoeffA = std::max(1, coeffA);
    e.expRateB = std::max(1, rateB);
    e.evalX = 0;
    e.rebuildFormulaAndEval(true);
    e.maxHealth = std::max(1, e.health);
    return e;
}

Enemy Enemy::makeTrig(int ampA, int freqK, int phase, int evalX,
                      int distanceToLine, int gridCol) {
    Enemy e("", 1, distanceToLine, gridCol, 1);
    e.funcType = EnemyFuncType::TRIG;
    e.trigAmpA = std::max(1, ampA);
    e.trigFreqK = std::max(1, freqK);
    e.trigPhase = ((phase % 4) + 4) % 4;
    e.evalX = evalX;
    e.rebuildFormulaAndEval(true);
    e.maxHealth = std::max(1, e.health);
    return e;
}

void Enemy::rebuildFormulaAndEval(bool updateMaxHp) {
    int computedHp = health;

    if (funcType == EnemyFuncType::POLYNOMIAL) {
        while (!polyCoeffs.empty() && polyCoeffs.back() == 0) {
            polyCoeffs.pop_back();
        }
        long long sum = 0;
        long long xPow = 1;
        for (int c : polyCoeffs) {
            sum += static_cast<long long>(c) * xPow;
            xPow *= evalX;
        }
        computedHp = static_cast<int>(std::min<long long>(999, std::abs(sum)));
        formula = formatPolynomial(polyCoeffs, evalX);
    } else if (funcType == EnemyFuncType::EXPONENTIAL) {
        // y = a * e^(b*x) 在 x = 0 時真實值恰為 a
        computedHp = std::min(999, std::max(1, expCoeffA));
        formula = formatExponential(expCoeffA, expRateB);
    } else if (funcType == EnemyFuncType::TRIG) {
        const double arg = static_cast<double>(trigFreqK * evalX);
        const bool isCos = (trigPhase == 1 || trigPhase == 3);
        const double val = static_cast<double>(trigAmpA) * (isCos ? std::cos(arg) : std::sin(arg));
        computedHp = std::min(999, std::max(1, static_cast<int>(std::round(std::abs(val)))));
        formula = formatTrig(trigAmpA, trigFreqK, trigPhase, evalX);
    }

    health = computedHp;
    if (updateMaxHp && health > maxHealth) {
        maxHealth = health;
    }
}

DerivativeOutcome Enemy::applyDerivative() {
    const int oldHp = health;

    if (funcType == EnemyFuncType::CONSTANT) {
        health = 0;
        return DerivativeOutcome::KILLED;
    }

    if (funcType == EnemyFuncType::POLYNOMIAL) {
        if (polyCoeffs.size() <= 1) {
            polyCoeffs.clear();
            health = 0;
            formula = "y=0";
            return DerivativeOutcome::KILLED;
        }
        std::vector<int> deriv(polyCoeffs.size() - 1, 0);
        for (std::size_t deg = 1; deg < polyCoeffs.size(); ++deg) {
            deriv[deg - 1] = polyCoeffs[deg] * static_cast<int>(deg);
        }
        polyCoeffs = deriv;
        rebuildFormulaAndEval(true);
    } else if (funcType == EnemyFuncType::EXPONENTIAL) {
        // d/dx (a * e^(b*x)) = (a*b) * e^(b*x)
        // 若 b == 1 則血量與算式不變（無效）；若 b >= 2 則血量乘以 b（增血！）
        expCoeffA = std::min(999, expCoeffA * expRateB);
        rebuildFormulaAndEval(true);
    } else if (funcType == EnemyFuncType::TRIG) {
        // d/dx: +sin -> +cos -> -sin -> -cos -> +sin，並乘上內層係數 k
        trigPhase = (trigPhase + 1) % 4;
        trigAmpA = std::min(999, trigAmpA * trigFreqK);
        rebuildFormulaAndEval(true);
    }

    if (health <= 0) {
        return DerivativeOutcome::KILLED;
    }
    if (health > oldHp) {
        triggerBuffFlash(12);
        return DerivativeOutcome::INCREASED;
    }
    if (health == oldHp) {
        triggerBuffFlash(8);
        return DerivativeOutcome::NO_EFFECT;
    }
    triggerHitFlash(6);
    return DerivativeOutcome::REDUCED;
}

const std::string& Enemy::getFormula() const {
    return formula;
}

EnemyFuncType Enemy::getFuncType() const {
    return funcType;
}

int Enemy::getMaxHealth() const {
    return maxHealth;
}

int Enemy::getDistanceToLine() const {
    return distanceToLine;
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

int Enemy::getBuffFlashFrames() const {
    return buffFlashFrames;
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

void Enemy::triggerBuffFlash(int frames) {
    buffFlashFrames = frames;
}

void Enemy::tickFlashes() {
    if (hitFlashFrames > 0) {
        --hitFlashFrames;
    }
    if (buffFlashFrames > 0) {
        --buffFlashFrames;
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

    os << enemy.formula << " | [" << hpBar << "]";
    return os;
}
