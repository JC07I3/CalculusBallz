#include "Game.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <stdexcept>

using std::min;
using std::max;
#include <gdiplus.h>

namespace {
constexpr int PLAY_LEFT = 16;
constexpr int PLAY_TOP = 16;
constexpr int PLAY_W = 540;
constexpr int PLAY_H = 688;
constexpr int PLAY_RIGHT = PLAY_LEFT + PLAY_W;
constexpr int PLAY_BOTTOM = PLAY_TOP + PLAY_H;

constexpr int GRID_COLS = 5;
constexpr float CELL_W = static_cast<float>(PLAY_W) / GRID_COLS;
constexpr float ROW_H = 68.0f;
constexpr float GRID_TOP_Y = 122.0f;
constexpr float DANGER_Y = 534.0f;
constexpr float FLOOR_Y = 668.0f;

constexpr float BALL_RADIUS = 7.0f;
constexpr float PICKUP_RADIUS = 12.0f;
constexpr float BALL_SPEED = 11.5f;

std::string toSuperscript(int n) {
    static const char* supDigits[10] = {
        "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"
    };
    if (n == 0) {
        return supDigits[0];
    }
    std::string prefix;
    if (n < 0) {
        prefix = "⁻";
        n = -n;
    }
    std::string digits = std::to_string(n);
    std::string out = prefix;
    for (char ch : digits) {
        out += supDigits[ch - '0'];
    }
    return out;
}

std::string toSubscript(int n) {
    static const char* subDigits[10] = {
        "₀", "₁", "₂", "₃", "₄", "₅", "₆", "₇", "₈", "₉"
    };
    if (n == 0) {
        return subDigits[0];
    }
    std::string prefix;
    if (n < 0) {
        prefix = "₋";
        n = -n;
    }
    std::string digits = std::to_string(n);
    std::string out = prefix;
    for (char ch : digits) {
        out += subDigits[ch - '0'];
    }
    return out;
}

std::wstring toWide(const std::string& utf8) {
    if (utf8.empty()) {
        return L"";
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (len <= 0) {
        return L"";
    }
    std::wstring out(static_cast<std::size_t>(len - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, &out[0], len);
    return out;
}

void drawTextUtf8(HDC hdc, const std::string& text, const RECT& rc,
                  COLORREF color, int fontSize, bool bold = false,
                  UINT format = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    HFONT font = CreateFontW(
        -fontSize, 0, 0, 0,
        bold ? FW_BOLD : FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS,
        L"Microsoft JhengHei UI");
    HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, font));
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);

    std::wstring wtext = toWide(text);
    RECT mutableRc = rc;
    DrawTextW(hdc, wtext.c_str(), -1, &mutableRc, format);

    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

void fillRoundRect(HDC hdc, int x, int y, int w, int h, int radius,
                   COLORREF fillCol, COLORREF borderCol, int borderW = 1) {
    HBRUSH brush = CreateSolidBrush(fillCol);
    HPEN pen = CreatePen(PS_SOLID, borderW, borderCol);
    HBRUSH oldBrush = static_cast<HBRUSH>(SelectObject(hdc, brush));
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, pen));
    RoundRect(hdc, x, y, x + w, y + h, radius, radius);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

int randInt(int minV, int maxV) {
    if (maxV <= minV) {
        return minV;
    }
    return minV + (std::rand() % (maxV - minV + 1));
}

float randFloat(float minV, float maxV) {
    float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return minV + t * (maxV - minV);
}
} // namespace

// ==================== 建構與初始化 ====================

Game::Game(const std::string& recordFile)
    : player(100, 1),
      waveNumber(0),
      defeatedBlocks(0),
      recordFilePath(recordFile),
      phase(GamePhase::AIMING),
      adStartTick(0),
      adDurationMs(10000),
      adElapsedMs(0),
      currentAdIndex(0),
      dxArmed(false),
      normalBallsToSpawn(0),
      dxBallsToSpawn(0),
      spawnCooldown(0),
      speedBoost2x(false),
      launcherX(PLAY_LEFT + PLAY_W * 0.5f),
      launcherY(FLOOR_Y - BALL_RADIUS - 2.0f),
      nextLauncherX(PLAY_LEFT + PLAY_W * 0.5f),
      nextLauncherSet(false),
      isDraggingAim(false),
      aimDirX(0.0f),
      aimDirY(-1.0f),
      aimValid(false),
      mouseX(0),
      mouseY(0) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    initButtonLayout();
    loadAdImages();
    loadHistory();
    initLevel();
}

Game::~Game() = default;

void Game::loadAdImages() {
    adImages.clear();
    const wchar_t* paths[4] = {
        L"Picture\\Ad1.png",
        L"Picture\\Ad2.png",
        L"Picture\\Ad3.png",
        L"Picture\\Ad4.png"
    };
    for (int i = 0; i < 4; ++i) {
        std::unique_ptr<Gdiplus::Image> img(Gdiplus::Image::FromFile(paths[i]));
        if (img && img->GetLastStatus() == Gdiplus::Ok) {
            adImages.push_back(std::move(img));
        }
    }
}

void Game::initButtonLayout() {
    const int px = 588;
    btnWatchDxAd = {px, 132, 300, 44};
    btnArmDx     = {px, 188, 300, 44};

    btnSpeedToggle = {px, 654, 144, 38};
    btnRestart     = {px + 156, 654, 144, 38};

    btnGameOverRestart = {PLAY_LEFT + 170, 430, 200, 46};
}

void Game::initLevel() {
    player = Player(100, 1);
    enemies.clear();
    pickups.clear();
    items.clear();
    balls.clear();
    particles.clear();

    waveNumber = 0;
    defeatedBlocks = 0;
    phase = GamePhase::AIMING;
    dxArmed = false;
    normalBallsToSpawn = 0;
    dxBallsToSpawn = 0;
    launcherX = PLAY_LEFT + PLAY_W * 0.5f;
    launcherY = FLOOR_Y - BALL_RADIUS - 2.0f;
    nextLauncherX = launcherX;
    nextLauncherSet = false;
    isDraggingAim = false;

    items.push_back(std::make_unique<DxItem>(0));

    spawnTopWave();
}

// ==================== 無盡波次生成（常數方塊 + 函數方塊） ====================

Enemy Game::createRandomCalculusEnemy(int wave, int gridCol) const {
    const int minHp = std::max(1, wave);
    const int maxHp = wave * 2 + 1;

    // 混合生成常數方塊（可被 dx 秒殺）與函數方塊（三角、指數、多項式：dx 不一定秒殺，甚至無效或增血）
    int category = randInt(0, 6);

    switch (category) {
        case 0: {
            // 常數方塊：奇函數對稱區間定積分 + C（d/dx = 0 秒殺）
            int trueHp = randInt(minHp, maxHp);
            int bound = randInt(3, 9);
            std::string f = "∫" + toSubscript(-bound) + toSuperscript(bound) +
                            " x⁹⁹ dx\n+ " + std::to_string(trueHp);
            return Enemy(f, trueHp, 6, gridCol, 1);
        }
        case 1: {
            // 常數方塊：三角極限（d/dx = 0 秒殺）
            int a = randInt(minHp, maxHp);
            int b = randInt(2, 6);
            std::string f = "lim(x→0)\n" + std::to_string(a * b) + "sinx / " +
                            std::to_string(b) + "x";
            return Enemy(f, a, 6, gridCol, 1);
        }
        case 2: {
            // 常數方塊：定積分基本定理（d/dx = 0 秒殺）
            int b = randInt(1, std::min(4, 1 + wave / 2));
            int a = std::max(1, randInt(std::max(1, minHp / (b * b)), std::max(1, maxHp / (b * b))));
            int trueHp = a * b * b;
            std::string f = "∫" + toSubscript(0) + toSuperscript(b) + " " +
                            std::to_string(2 * a) + "x dx";
            return Enemy(f, trueHp, 6, gridCol, 1);
        }
        case 3: {
            // 函數方塊：三角函數 y = A sin(kx) / cos(kx), x=1（dx 無限循環無法秒殺，k>=2 增血！）
            int freqK = (wave >= 3 && randInt(0, 1) == 1) ? 2 : 1;
            int ampA = (wave == 1) ? 1 : randInt(1, std::max(1, maxHp / 2));
            int phase = randInt(0, 1); // sin 或 cos
            return Enemy::makeTrig(ampA, freqK, phase, 1, 6, gridCol);
        }
        case 4: {
            // 函數方塊：指數函數 y = a e^(bx), x=0（b=1 時 dx 無效，b>=2 時 dx 翻倍增血！）
            int rateB = (wave >= 2 && randInt(0, 1) == 1) ? 2 : 1;
            int coeffA = randInt(minHp, maxHp);
            return Enemy::makeExponential(coeffA, rateB, 6, gridCol);
        }
        case 5: {
            // 函數方塊：多項式函數（如 y=x³ x=2，微分會從 8 → 12 增血再逐步降次歸零）
            if (wave >= 3 && randInt(0, 1) == 1) {
                int c0 = randInt(0, 2);
                int c1 = randInt(0, 2);
                return Enemy::makePolynomial({c0, c1, 0, 1}, 2, 6, gridCol); // x³ + c1*x + c0, x=2
            }
            int evalX = (wave == 1) ? 1 : 2;
            int c1 = randInt(1, std::max(1, wave));
            int c0 = randInt(0, 2);
            return Enemy::makePolynomial({c0, c1, 1}, evalX, 6, gridCol); // x² + c1*x + c0
        }
        default: {
            // 常數方塊：無窮等比級數（d/dx = 0 秒殺）
            if (wave <= 2) {
                return Enemy("∑(n=1→∞)\n(2/3)ⁿ", 2, 6, gridCol, 1);
            }
            int coeff = randInt(std::max(1, minHp / 2), std::max(1, maxHp / 2));
            return Enemy("∑(n=1→∞)\n" + std::to_string(coeff) + "·(2/3)ⁿ",
                         coeff * 2, 6, gridCol, 1);
        }
    }
}

void Game::spawnTopWave() {
    ++waveNumber;

    std::vector<int> cols = {0, 1, 2, 3, 4};
    for (int i = static_cast<int>(cols.size()) - 1; i > 0; --i) {
        int j = randInt(0, i);
        std::swap(cols[static_cast<std::size_t>(i)], cols[static_cast<std::size_t>(j)]);
    }

    int brickCount = randInt(2, 4);
    for (int i = 0; i < brickCount; ++i) {
        Enemy e = createRandomCalculusEnemy(waveNumber, cols[static_cast<std::size_t>(i)]);
        syncEnemyBounds(e);
        enemies.push_back(e);
    }

    // 在剩餘空格中刷出「+1 球」道具
    int pickupCol = cols[static_cast<std::size_t>(brickCount)];
    BallPickup pickup;
    pickup.gridCol = pickupCol;
    pickup.distanceToLine = 6;
    pickup.active = true;
    syncPickupBounds(pickup);
    pickups.push_back(pickup);
}

void Game::syncEnemyBounds(Enemy& enemy) {
    int rowIndex = 6 - enemy.getDistanceToLine();
    rowIndex = clampValue(rowIndex, 0, 5);
    float bx = PLAY_LEFT + enemy.getGridCol() * CELL_W + 4.0f;
    float by = GRID_TOP_Y + rowIndex * ROW_H;
    float bw = enemy.getColSpan() * CELL_W - 8.0f;
    float bh = ROW_H - 8.0f;
    enemy.setBounds(bx, by, bw, bh);
}

void Game::syncPickupBounds(BallPickup& pickup) {
    int rowIndex = 6 - pickup.distanceToLine;
    rowIndex = clampValue(rowIndex, 0, 5);
    pickup.x = PLAY_LEFT + (pickup.gridCol + 0.5f) * CELL_W;
    pickup.y = GRID_TOP_Y + rowIndex * ROW_H + (ROW_H - 8.0f) * 0.5f;
}

DxItem* Game::getDxItem() const {
    int idx = findItemIndexByName(items, "dx 微分子彈");
    if (idx < 0) {
        return nullptr;
    }
    return dynamic_cast<DxItem*>(items[static_cast<std::size_t>(idx)].get());
}

// ==================== 檔案讀寫（僅紀錄通關波次） ====================

void Game::loadHistory() {
    historyRecords.clear();
    std::ifstream inFile(recordFilePath);
    if (!inFile.is_open()) {
        return;
    }
    std::string line;
    while (std::getline(inFile, line)) {
        if (!line.empty()) {
            historyRecords.push_back(line);
        }
    }
}

void Game::saveRecord() {
    std::ofstream outFile(recordFilePath, std::ios::app);
    if (!outFile.is_open()) {
        return;
    }
    int clearedWaves = std::max(0, waveNumber - 1);
    outFile << "通關 " << clearedWaves << " 波\n";
    outFile.flush();
    loadHistory();
}

void Game::executeAttack(Character& attacker, Character& defender) {
    attacker.attack(defender);
}

// ==================== 玩家操作 ====================

void Game::startShooting() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    try {
        const int totalNormal = player.getMaxBalls();
        player.setPendingBalls(totalNormal);
        normalBallsToSpawn = player.getPendingBalls();

        dxBallsToSpawn = 0;
        if (dxArmed) {
            DxItem* dx = getDxItem();
            if (dx != nullptr) {
                dxBallsToSpawn = dx->consumeAllBullets();
            }
            dxArmed = false;
        }

        balls.clear();
        spawnCooldown = 0;
        nextLauncherSet = false;
        phase = GamePhase::SHOOTING;
        isDraggingAim = false;
    } catch (const std::exception&) {
        isDraggingAim = false;
    }
}

void Game::startWatchDxAd() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    adDurationMs = 10000; // 真實系統時間 10 秒
    adStartTick = GetTickCount();
    adElapsedMs = 0;
    phase = GamePhase::AD_PLAYING;
}

void Game::toggleArmDx() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    try {
        DxItem* dx = getDxItem();
        if (dx == nullptr || dx->isDepleted()) {
            throw std::runtime_error("沒有可用 dx 微分子彈");
        }
        dxArmed = !dxArmed;
    } catch (const std::exception&) {
        dxArmed = false;
    }
}

void Game::completeAdReward() {
    DxItem* dx = getDxItem();
    if (dx != nullptr) {
        dx->addBullet(1);
    }
    if (!adImages.empty()) {
        currentAdIndex = (currentAdIndex + 1) % static_cast<int>(adImages.size());
    }
    phase = GamePhase::AIMING;
}

void Game::advanceBoardAndSpawn() {
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
                       [](const Enemy& e) { return !e.isAlive(); }),
        enemies.end());

    bool reachedDanger = false;
    Enemy* killer = nullptr;
    for (auto& e : enemies) {
        e.advance();
        syncEnemyBounds(e);
        if (e.hasReachedDangerLine()) {
            reachedDanger = true;
            killer = &e;
        }
    }

    for (auto& pk : pickups) {
        if (!pk.active) {
            continue;
        }
        --pk.distanceToLine;
        if (pk.distanceToLine <= 0) {
            pk.active = false;
        } else {
            syncPickupBounds(pk);
        }
    }
    pickups.erase(
        std::remove_if(pickups.begin(), pickups.end(),
                       [](const BallPickup& pk) { return !pk.active; }),
        pickups.end());

    if (reachedDanger && killer != nullptr) {
        executeAttack(*killer, player);
        phase = GamePhase::GAME_OVER;
        saveRecord();
        return;
    }

    spawnTopWave();
    phase = GamePhase::AIMING;
}

void Game::finishShootingTurn() {
    if (nextLauncherSet) {
        launcherX = clampValue(nextLauncherX, PLAY_LEFT + 20.0f, PLAY_RIGHT - 20.0f);
    }
    advanceBoardAndSpawn();
}

// ==================== 60FPS 物理引擎更新 ====================

void Game::updateFrame() {
    updateParticles();

    for (auto& e : enemies) {
        e.tickFlashes();
    }

    if (phase == GamePhase::AD_PLAYING) {
        adElapsedMs = GetTickCount() - adStartTick;
        if (adElapsedMs >= adDurationMs) {
            completeAdReward();
        }
        return;
    }

    if (phase == GamePhase::SHOOTING) {
        int ticks = speedBoost2x ? 2 : 1;
        for (int t = 0; t < ticks; ++t) {
            if (phase == GamePhase::SHOOTING) {
                stepPhysics();
            }
        }
    }
}

void Game::stepPhysics() {
    if (dxBallsToSpawn > 0 || normalBallsToSpawn > 0) {
        if (spawnCooldown <= 0) {
            Ball b;
            b.x = launcherX;
            b.y = launcherY;
            b.vx = aimDirX * BALL_SPEED;
            b.vy = aimDirY * BALL_SPEED;
            b.active = true;
            if (dxBallsToSpawn > 0) {
                b.isDx = true;
                --dxBallsToSpawn;
            } else {
                b.isDx = false;
                --normalBallsToSpawn;
            }
            balls.push_back(b);
            spawnCooldown = 3;
        } else {
            --spawnCooldown;
        }
    }

    constexpr int subSteps = 3;
    bool anyActive = false;
    for (auto& b : balls) {
        if (!b.active) {
            continue;
        }
        for (int s = 0; s < subSteps; ++s) {
            if (!b.active) {
                break;
            }
            updateBallSubstep(b);
        }
        if (b.active) {
            anyActive = true;
        }
    }

    if (dxBallsToSpawn == 0 && normalBallsToSpawn == 0 && !anyActive) {
        finishShootingTurn();
    }
}

void Game::updateBallSubstep(Ball& ball) {
    constexpr float invSub = 1.0f / 3.0f;
    ball.x += ball.vx * invSub;
    ball.y += ball.vy * invSub;

    if (ball.x - BALL_RADIUS < PLAY_LEFT) {
        ball.x = PLAY_LEFT + BALL_RADIUS;
        ball.vx = std::abs(ball.vx);
    } else if (ball.x + BALL_RADIUS > PLAY_RIGHT) {
        ball.x = PLAY_RIGHT - BALL_RADIUS;
        ball.vx = -std::abs(ball.vx);
    }

    if (ball.y - BALL_RADIUS < PLAY_TOP + 48.0f) {
        ball.y = PLAY_TOP + 48.0f + BALL_RADIUS;
        ball.vy = std::abs(ball.vy);
    }

    if (ball.y + BALL_RADIUS >= FLOOR_Y) {
        ball.active = false;
        if (!nextLauncherSet) {
            nextLauncherX = ball.x;
            nextLauncherSet = true;
        }
        return;
    }

    // 碰撞場上「+1 球」道具
    for (auto& pk : pickups) {
        if (!pk.active) {
            continue;
        }
        float dx = ball.x - pk.x;
        float dy = ball.y - pk.y;
        float rSum = BALL_RADIUS + PICKUP_RADIUS;
        if (dx * dx + dy * dy <= rSum * rSum) {
            pk.active = false;
            player.addBallCapacity(1);
            spawnParticles(pk.x, pk.y, 18, RGB(80, 255, 165));
        }
    }

    // 碰撞場上所有存活方塊
    for (auto& target : enemies) {
        if (!target.isAlive()) {
            continue;
        }
        float rx = target.getX();
        float ry = target.getY();
        float rw = target.getWidth();
        float rh = target.getHeight();

        float closestX = clampValue(ball.x, rx, rx + rw);
        float closestY = clampValue(ball.y, ry, ry + rh);
        float dx = ball.x - closestX;
        float dy = ball.y - closestY;

        if (dx * dx + dy * dy <= BALL_RADIUS * BALL_RADIUS) {
            float overlapLeft   = (ball.x + BALL_RADIUS) - rx;
            float overlapRight  = (rx + rw) - (ball.x - BALL_RADIUS);
            float overlapTop    = (ball.y + BALL_RADIUS) - ry;
            float overlapBottom = (ry + rh) - (ball.y - BALL_RADIUS);
            float minOverlapX = std::min(overlapLeft, overlapRight);
            float minOverlapY = std::min(overlapTop, overlapBottom);

            if (minOverlapX < minOverlapY) {
                ball.vx = -ball.vx;
                ball.x += (overlapLeft < overlapRight) ? -minOverlapX : minOverlapX;
            } else {
                ball.vy = -ball.vy;
                ball.y += (overlapTop < overlapBottom) ? -minOverlapY : minOverlapY;
            }

            if (std::abs(ball.vy) < 0.8f) {
                ball.vy = (ball.vy >= 0.0f) ? 0.8f : -0.8f;
            }

            if (ball.isDx) {
                DxItem* dxItem = getDxItem();
                DerivativeOutcome outcome = DerivativeOutcome::NO_EFFECT;
                if (dxItem != nullptr) {
                    dxItem->use(player, target);
                    outcome = dxItem->getLastOutcome();
                } else {
                    outcome = target.applyDerivative();
                }
                if (outcome == DerivativeOutcome::INCREASED || outcome == DerivativeOutcome::NO_EFFECT) {
                    // 微分無效或反而增血：橘紅色警示粒子
                    spawnParticles(closestX, closestY, 14, RGB(255, 110, 50));
                } else {
                    spawnParticles(closestX, closestY, 16, RGB(255, 95, 220));
                }
            } else {
                target.takeDamage(1);
                target.triggerHitFlash(5);
                spawnParticles(closestX, closestY, 5, RGB(255, 220, 90));
            }

            if (!target.isAlive()) {
                ++defeatedBlocks;
                spawnParticles(rx + rw * 0.5f, ry + rh * 0.5f, 28,
                               ball.isDx ? RGB(255, 110, 230) : RGB(80, 220, 255));
            }
            break;
        }
    }
}

void Game::spawnParticles(float x, float y, int count, COLORREF color) {
    for (int i = 0; i < count; ++i) {
        float angle = randFloat(0.0f, 6.28318f);
        float spd = randFloat(1.5f, 5.5f);
        Particle p;
        p.x = x;
        p.y = y;
        p.vx = std::cos(angle) * spd;
        p.vy = std::sin(angle) * spd;
        p.maxLife = 22;
        p.life = p.maxLife;
        p.color = color;
        particles.push_back(p);
    }
}

void Game::updateParticles() {
    for (auto& p : particles) {
        p.x += p.vx;
        p.y += p.vy;
        p.vx *= 0.94f;
        p.vy *= 0.94f;
        --p.life;
    }
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
                       [](const Particle& p) { return p.life <= 0; }),
        particles.end());
}

// ==================== 滑鼠互動事件 ====================

void Game::onMouseDown(int x, int y) {
    mouseX = x;
    mouseY = y;

    if (phase == GamePhase::GAME_OVER) {
        if (btnGameOverRestart.contains(x, y) || btnRestart.contains(x, y)) {
            initLevel();
        }
        return;
    }

    if (phase == GamePhase::AD_PLAYING) {
        return;
    }

    if (btnSpeedToggle.contains(x, y)) {
        speedBoost2x = !speedBoost2x;
        return;
    }
    if (btnRestart.contains(x, y)) {
        initLevel();
        return;
    }

    if (phase != GamePhase::AIMING) {
        return;
    }

    if (btnWatchDxAd.contains(x, y)) {
        startWatchDxAd();
        return;
    }
    if (btnArmDx.contains(x, y)) {
        toggleArmDx();
        return;
    }

    if (x >= PLAY_LEFT && x <= PLAY_RIGHT && y >= PLAY_TOP && y <= PLAY_BOTTOM) {
        isDraggingAim = true;
        onMouseMove(x, y);
    }
}

void Game::onMouseMove(int x, int y) {
    mouseX = x;
    mouseY = y;
    if (!isDraggingAim || phase != GamePhase::AIMING) {
        return;
    }

    float dx = static_cast<float>(x) - launcherX;
    float dy = static_cast<float>(y) - launcherY;
    if (dy > -16.0f) {
        aimValid = false;
        return;
    }

    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 12.0f) {
        aimValid = false;
        return;
    }
    aimDirX = dx / len;
    aimDirY = dy / len;
    if (aimDirY > -0.18f) {
        aimDirY = -0.18f;
        float norm = std::sqrt(aimDirX * aimDirX + aimDirY * aimDirY);
        aimDirX /= norm;
        aimDirY /= norm;
    }
    aimValid = true;
}

void Game::onMouseUp(int x, int y) {
    mouseX = x;
    mouseY = y;
    if (!isDraggingAim) {
        return;
    }
    if (aimValid && phase == GamePhase::AIMING) {
        startShooting();
    } else {
        isDraggingAim = false;
    }
}

void Game::onRightClick() {
    isDraggingAim = false;
    aimValid = false;
}

// ==================== Win32 GDI 雙緩衝畫面繪製 ====================

void Game::render(HDC hdc) const {
    RECT bgRc = {0, 0, CLIENT_W, CLIENT_H};
    HBRUSH bgBrush = CreateSolidBrush(RGB(14, 17, 26));
    FillRect(hdc, &bgRc, bgBrush);
    DeleteObject(bgBrush);

    renderPlayfield(hdc);
    renderSidePanel(hdc);
    renderOverlay(hdc);
}

void Game::renderPlayfield(HDC hdc) const {
    fillRoundRect(hdc, PLAY_LEFT, PLAY_TOP, PLAY_W, PLAY_H, 12,
                  RGB(20, 25, 38), RGB(50, 62, 88), 2);

    fillRoundRect(hdc, PLAY_LEFT + 8, PLAY_TOP + 8, PLAY_W - 16, 36, 8,
                  RGB(28, 35, 52), RGB(60, 75, 105), 1);
    std::string stageStr = "CalculusBallz  |  第 " + std::to_string(waveNumber) +
                           " 波  |  已擊破：" + std::to_string(defeatedBlocks) + " 塊";
    RECT hdrRc = {PLAY_LEFT + 18, PLAY_TOP + 8, PLAY_RIGHT - 18, PLAY_TOP + 44};
    drawTextUtf8(hdc, stageStr, hdrRc, RGB(215, 230, 255), 15, true);

    HPEN gridPen = CreatePen(PS_DOT, 1, RGB(32, 40, 58));
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, gridPen));
    for (int c = 1; c < GRID_COLS; ++c) {
        int gx = static_cast<int>(PLAY_LEFT + c * CELL_W);
        MoveToEx(hdc, gx, PLAY_TOP + 52, nullptr);
        LineTo(hdc, gx, static_cast<int>(DANGER_Y));
    }
    SelectObject(hdc, oldPen);
    DeleteObject(gridPen);

    HPEN dangerPen = CreatePen(PS_DASH, 2, RGB(230, 68, 88));
    oldPen = static_cast<HPEN>(SelectObject(hdc, dangerPen));
    MoveToEx(hdc, PLAY_LEFT + 6, static_cast<int>(DANGER_Y), nullptr);
    LineTo(hdc, PLAY_RIGHT - 6, static_cast<int>(DANGER_Y));
    SelectObject(hdc, oldPen);
    DeleteObject(dangerPen);

    // 繪製所有存活方塊（常數方塊為藍色系，函數方塊為紫靛色系）
    for (const auto& enemy : enemies) {
        if (!enemy.isAlive()) {
            continue;
        }
        int bx = static_cast<int>(enemy.getX());
        int by = static_cast<int>(enemy.getY());
        int bw = static_cast<int>(enemy.getWidth());
        int bh = static_cast<int>(enemy.getHeight());

        bool isFunctionBlock = (enemy.getFuncType() != EnemyFuncType::CONSTANT);
        COLORREF brickFill   = isFunctionBlock ? RGB(72, 54, 140) : RGB(36, 98, 168);
        COLORREF brickBorder = isFunctionBlock ? RGB(165, 138, 255) : RGB(90, 175, 255);

        if (enemy.getDistanceToLine() <= 1) {
            brickFill = RGB(165, 42, 58);
            brickBorder = RGB(255, 115, 130);
        } else if (enemy.getDistanceToLine() == 2) {
            brickFill = RGB(168, 108, 32);
            brickBorder = RGB(255, 190, 85);
        }

        if (enemy.getBuffFlashFrames() > 0) {
            // 微分無效或增血時閃橘紅色
            brickFill = RGB(230, 95, 45);
            brickBorder = RGB(255, 210, 120);
        } else if (enemy.getHitFlashFrames() > 0) {
            brickFill = RGB(220, 238, 255);
            brickBorder = RGB(255, 255, 255);
        }

        fillRoundRect(hdc, bx, by, bw, bh, 8, brickFill, brickBorder, 2);

        RECT formulaRc = {bx + 4, by + 4, bx + bw - 4, by + bh - 14};
        COLORREF fCol = (enemy.getHitFlashFrames() > 0 && enemy.getBuffFlashFrames() == 0)
            ? RGB(20, 30, 50)
            : RGB(255, 255, 255);
        drawTextUtf8(hdc, enemy.getFormula(), formulaRc, fCol, 13, true,
                     DT_CENTER | DT_VCENTER | DT_WORDBREAK);

        int barX = bx + 8;
        int barY = by + bh - 11;
        int barW = bw - 16;
        int barH = 6;
        fillRoundRect(hdc, barX, barY, barW, barH, 3, RGB(15, 20, 30), RGB(60, 80, 110), 1);
        int filledW = clampValue(static_cast<int>(std::round(enemy.getHealthRatio() * barW)), 2, barW);
        fillRoundRect(hdc, barX, barY, filledW, barH, 3, RGB(75, 235, 175), RGB(75, 235, 175), 1);
    }

    // 繪製場上「+1 球」道具
    for (const auto& pk : pickups) {
        if (!pk.active) {
            continue;
        }
        int px = static_cast<int>(pk.x);
        int py = static_cast<int>(pk.y);
        int r = static_cast<int>(PICKUP_RADIUS);

        HBRUSH pkBrush = CreateSolidBrush(RGB(25, 135, 95));
        HPEN pkPen = CreatePen(PS_SOLID, 2, RGB(105, 255, 185));
        HBRUSH oldB = static_cast<HBRUSH>(SelectObject(hdc, pkBrush));
        HPEN oldP = static_cast<HPEN>(SelectObject(hdc, pkPen));
        Ellipse(hdc, px - r, py - r, px + r, py + r);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
        DeleteObject(pkBrush);
        DeleteObject(pkPen);

        RECT pkRc = {px - r, py - r, px + r, py + r};
        drawTextUtf8(hdc, "+1", pkRc, RGB(230, 255, 240), 12, true,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    if (isDraggingAim && aimValid && phase == GamePhase::AIMING) {
        renderAimPreview(hdc);
    }

    // 繪製發射器底座
    int lx = static_cast<int>(launcherX);
    int ly = static_cast<int>(launcherY);
    COLORREF lFill = dxArmed ? RGB(255, 100, 220) : RGB(80, 215, 255);
    COLORREF lRim  = dxArmed ? RGB(255, 220, 250) : RGB(220, 248, 255);
    HBRUSH lBrush = CreateSolidBrush(lFill);
    HPEN lPen = CreatePen(PS_SOLID, 2, lRim);
    HBRUSH oldB = static_cast<HBRUSH>(SelectObject(hdc, lBrush));
    HPEN oldP = static_cast<HPEN>(SelectObject(hdc, lPen));
    Ellipse(hdc, lx - 9, ly - 9, lx + 9, ly + 9);
    SelectObject(hdc, oldB);
    SelectObject(hdc, oldP);
    DeleteObject(lBrush);
    DeleteObject(lPen);

    DxItem* dxItem = getDxItem();
    int dxCount = (dxArmed && dxItem != nullptr) ? dxItem->getQuantity() : 0;
    std::string launcherLabel = "x" + std::to_string(player.getMaxBalls());
    if (dxCount > 0) {
        launcherLabel += " + " + std::to_string(dxCount) + "dx";
    }
    RECT ballCntRc = {lx - 70, ly + 10, lx + 70, ly + 30};
    drawTextUtf8(hdc, launcherLabel, ballCntRc,
                 dxCount > 0 ? RGB(255, 145, 235) : RGB(140, 230, 255),
                 13, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 繪製飛行中的彈珠
    for (const auto& b : balls) {
        if (!b.active) {
            continue;
        }
        COLORREF bCol = b.isDx ? RGB(255, 85, 225) : RGB(255, 235, 120);
        COLORREF bRim = b.isDx ? RGB(255, 220, 255) : RGB(255, 255, 255);
        HBRUSH bBrush = CreateSolidBrush(bCol);
        HPEN bPen = CreatePen(PS_SOLID, b.isDx ? 2 : 1, bRim);
        oldB = static_cast<HBRUSH>(SelectObject(hdc, bBrush));
        oldP = static_cast<HPEN>(SelectObject(hdc, bPen));
        int bx = static_cast<int>(b.x);
        int by = static_cast<int>(b.y);
        int r = static_cast<int>(BALL_RADIUS) + (b.isDx ? 1 : 0);
        Ellipse(hdc, bx - r, by - r, bx + r, by + r);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
        DeleteObject(bBrush);
        DeleteObject(bPen);
    }

    for (const auto& p : particles) {
        HBRUSH pBrush = CreateSolidBrush(p.color);
        HPEN pPen = CreatePen(PS_SOLID, 1, p.color);
        oldB = static_cast<HBRUSH>(SelectObject(hdc, pBrush));
        oldP = static_cast<HPEN>(SelectObject(hdc, pPen));
        int px = static_cast<int>(p.x);
        int py = static_cast<int>(p.y);
        Ellipse(hdc, px - 3, py - 3, px + 3, py + 3);
        SelectObject(hdc, oldB);
        SelectObject(hdc, oldP);
        DeleteObject(pBrush);
        DeleteObject(pPen);
    }
}

void Game::renderAimPreview(HDC hdc) const {
    float cx = launcherX;
    float cy = launcherY;
    float dx = aimDirX;
    float dy = aimDirY;

    HPEN aimPen = CreatePen(PS_DOT, 2, dxArmed ? RGB(255, 120, 235) : RGB(120, 240, 255));
    HPEN oldPen = static_cast<HPEN>(SelectObject(hdc, aimPen));

    for (int seg = 0; seg < 2; ++seg) {
        float tMin = 9999.0f;
        int hitAxis = 0;

        if (dx < -0.001f) {
            float t = (PLAY_LEFT + BALL_RADIUS - cx) / dx;
            if (t > 0 && t < tMin) { tMin = t; hitAxis = 1; }
        } else if (dx > 0.001f) {
            float t = (PLAY_RIGHT - BALL_RADIUS - cx) / dx;
            if (t > 0 && t < tMin) { tMin = t; hitAxis = 1; }
        }
        if (dy < -0.001f) {
            float t = (PLAY_TOP + 48.0f + BALL_RADIUS - cy) / dy;
            if (t > 0 && t < tMin) { tMin = t; hitAxis = 2; }
        }

        float maxSegLen = (seg == 0) ? 450.0f : 180.0f;
        float dist = std::min(tMin, maxSegLen);
        float nx = cx + dx * dist;
        float ny = cy + dy * dist;

        MoveToEx(hdc, static_cast<int>(cx), static_cast<int>(cy), nullptr);
        LineTo(hdc, static_cast<int>(nx), static_cast<int>(ny));

        if (tMin > maxSegLen || hitAxis == 0) {
            break;
        }
        cx = nx;
        cy = ny;
        if (hitAxis == 1) dx = -dx;
        if (hitAxis == 2) dy = -dy;
    }

    SelectObject(hdc, oldPen);
    DeleteObject(aimPen);
}

void Game::renderSidePanel(HDC hdc) const {
    const int sx = 572;
    const int sw = 332;
    fillRoundRect(hdc, sx, 16, sw, 688, 12, RGB(22, 27, 42), RGB(50, 62, 88), 2);

    const int px = 588;
    DxItem* dxItem = getDxItem();
    int dxQty = (dxItem != nullptr) ? dxItem->getQuantity() : 0;

    // 精簡狀態卡（無玩家名稱、無等級/EXP、不重複顯示波次）
    fillRoundRect(hdc, px, 28, 300, 88, 8, RGB(30, 37, 56), RGB(68, 86, 122), 1);
    drawTextUtf8(hdc, "持有彈珠：" + std::to_string(player.getMaxBalls()) + " 顆",
                 {px + 16, 40, px + 284, 68}, RGB(120, 235, 255), 16, true);
    drawTextUtf8(hdc, "dx 微分子彈：" + std::to_string(dxQty) + " 顆",
                 {px + 16, 74, px + 284, 102},
                 dxQty > 0 ? RGB(255, 145, 235) : RGB(190, 200, 220), 16, true);

    bool canAim = (phase == GamePhase::AIMING);
    drawButton(hdc, btnWatchDxAd, "看廣告獲得 +1 dx",
               RGB(95, 50, 110), RGB(210, 130, 235), canAim);

    std::string armText = dxArmed
        ? "已裝填 " + std::to_string(dxQty) + " 顆 dx（點擊取消）"
        : "裝填 dx 微分子彈";
    drawButton(hdc, btnArmDx, armText,
               dxArmed ? RGB(175, 45, 135) : RGB(58, 46, 82),
               dxArmed ? RGB(255, 155, 225) : RGB(155, 125, 200),
               canAim && dxQty > 0);

    // 歷史戰績（僅顯示通關波次，無檔案名補充說明）
    fillRoundRect(hdc, px, 248, 300, 390, 8, RGB(18, 22, 34), RGB(55, 68, 96), 1);
    drawTextUtf8(hdc, "歷史戰績", {px + 14, 258, px + 286, 284},
                 RGB(255, 210, 120), 15, true);

    int startIdx = (historyRecords.size() > 12)
        ? static_cast<int>(historyRecords.size() - 12)
        : 0;
    int hy = 294;
    for (int i = startIdx; i < static_cast<int>(historyRecords.size()); ++i) {
        drawTextUtf8(hdc, historyRecords[static_cast<std::size_t>(i)],
                     {px + 16, hy, px + 284, hy + 24}, RGB(205, 218, 238), 14);
        hy += 27;
    }

    drawButton(hdc, btnSpeedToggle,
               speedBoost2x ? "速度：2x" : "速度：1x",
               speedBoost2x ? RGB(145, 95, 32) : RGB(45, 58, 84),
               RGB(130, 165, 220), true);
    drawButton(hdc, btnRestart, "重新開始", RGB(75, 45, 55), RGB(195, 105, 120), true);
}

void Game::renderOverlay(HDC hdc) const {
    if (phase == GamePhase::AD_PLAYING) {
        const int cardX = PLAY_LEFT + 24;
        const int cardY = 104;
        const int cardW = PLAY_W - 48;
        const int cardH = 480;
        fillRoundRect(hdc, cardX, cardY, cardW, cardH, 14,
                      RGB(22, 28, 44), RGB(110, 215, 255), 2);

        drawTextUtf8(hdc, "廣告播放中", {cardX + 16, cardY + 12, cardX + cardW - 16, cardY + 42},
                     RGB(255, 225, 115), 18, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        const int imgBoxX = cardX + 20;
        const int imgBoxY = cardY + 48;
        const int imgBoxW = cardW - 40;
        const int imgBoxH = 340;
        fillRoundRect(hdc, imgBoxX, imgBoxY, imgBoxW, imgBoxH, 8,
                      RGB(12, 16, 26), RGB(55, 72, 102), 1);

        if (!adImages.empty()) {
            const std::size_t idx = static_cast<std::size_t>(currentAdIndex) % adImages.size();
            Gdiplus::Image* img = adImages[idx].get();
            if (img != nullptr && img->GetWidth() > 0 && img->GetHeight() > 0) {
                const float iw = static_cast<float>(img->GetWidth());
                const float ih = static_cast<float>(img->GetHeight());
                const float maxW = static_cast<float>(imgBoxW - 12);
                const float maxH = static_cast<float>(imgBoxH - 12);
                const float scale = std::min(maxW / iw, maxH / ih);
                const float drawW = iw * scale;
                const float drawH = ih * scale;
                const float drawX = static_cast<float>(imgBoxX) + (static_cast<float>(imgBoxW) - drawW) * 0.5f;
                const float drawY = static_cast<float>(imgBoxY) + (static_cast<float>(imgBoxH) - drawH) * 0.5f;

                Gdiplus::Graphics graphics(hdc);
                graphics.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
                graphics.DrawImage(img, drawX, drawY, drawW, drawH);
            }
        } else {
            drawTextUtf8(hdc, "找不到 Picture\\Ad1.png ~ Ad4.png",
                         {imgBoxX, imgBoxY, imgBoxX + imgBoxW, imgBoxY + imgBoxH},
                         RGB(170, 185, 210), 14, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        DWORD remainingMs = (adElapsedMs < adDurationMs) ? (adDurationMs - adElapsedMs) : 0;
        int secLeft = static_cast<int>((remainingMs + 999) / 1000);
        drawTextUtf8(hdc, "倒數 " + std::to_string(secLeft) + " 秒",
                     {cardX + 20, cardY + 398, cardX + cardW - 20, cardY + 428},
                     RGB(150, 230, 255), 16, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        float prog = static_cast<float>(adElapsedMs) / static_cast<float>(adDurationMs);
        prog = clampValue(prog, 0.0f, 1.0f);
        int bw = cardW - 80;
        fillRoundRect(hdc, cardX + 40, cardY + 438, bw, 16, 8, RGB(12, 16, 26), RGB(80, 120, 180), 1);
        int fw = clampValue(static_cast<int>(prog * bw), 4, bw);
        fillRoundRect(hdc, cardX + 40, cardY + 438, fw, 16, 8, RGB(85, 225, 165), RGB(85, 225, 165), 1);
        return;
    }

    if (phase == GamePhase::GAME_OVER) {
        COLORREF borderCol = RGB(240, 100, 120);
        fillRoundRect(hdc, PLAY_LEFT + 60, 220, PLAY_W - 120, 280, 14,
                      RGB(20, 26, 42), borderCol, 2);

        drawTextUtf8(hdc, "挑戰結束", {PLAY_LEFT + 70, 248, PLAY_RIGHT - 70, 288},
                     borderCol, 24, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        int clearedWaves = std::max(0, waveNumber - 1);
        drawTextUtf8(hdc, "通關波次：" + std::to_string(clearedWaves) + " 波",
                     {PLAY_LEFT + 70, 314, PLAY_RIGHT - 70, 346},
                     RGB(225, 235, 255), 17, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, "擊破方塊：" + std::to_string(defeatedBlocks) + " 塊",
                     {PLAY_LEFT + 70, 354, PLAY_RIGHT - 70, 386},
                     RGB(185, 210, 245), 15, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        drawButton(hdc, btnGameOverRestart, "再玩一局", RGB(45, 115, 185), RGB(125, 205, 255), true);
    }
}

void Game::drawButton(HDC hdc, const UiRect& rect, const std::string& text,
                      COLORREF bgColor, COLORREF borderColor, bool enabled) const {
    COLORREF fill = enabled ? bgColor : RGB(35, 38, 48);
    COLORREF border = enabled ? borderColor : RGB(65, 70, 82);
    COLORREF txtCol = enabled ? RGB(245, 248, 255) : RGB(110, 118, 132);

    fillRoundRect(hdc, rect.x, rect.y, rect.w, rect.h, 8, fill, border, 1);
    RECT rc = {rect.x + 4, rect.y, rect.x + rect.w - 4, rect.y + rect.h};
    drawTextUtf8(hdc, text, rc, txtCol, 13, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
