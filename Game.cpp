#include "Game.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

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
constexpr float GRID_TOP_Y = 122.0f; // 頂部預留空間讓彈珠能繞到方塊上方反彈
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

Game::Game(const std::string& playerName, const std::string& recordFile)
    : player(playerName.empty() ? "無名微積分勇者" : playerName, 100, 1),
      waveNumber(0),
      turnCount(0),
      defeatedBlocks(0),
      reviveCount(0),
      recordFilePath(recordFile),
      phase(GamePhase::AIMING),
      pendingAdPurpose(AdPurpose::NONE),
      adFramesRemaining(0),
      adTotalFrames(180),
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
    loadHistory();
    initLevel();
}

void Game::initButtonLayout() {
    const int px = 588;
    btnWatchDxAd    = {px, 244, 300, 44};
    btnArmDx        = {px, 296, 300, 44};
    btnBallPackItem = {px, 348, 300, 44};

    btnSpeedToggle = {px, 656, 144, 36};
    btnRestart     = {px + 156, 656, 144, 36};

    btnReviveYes = {PLAY_LEFT + 90, 390, 170, 46};
    btnReviveNo  = {PLAY_LEFT + 280, 390, 170, 46};
    btnGameOverRestart = {PLAY_LEFT + 170, 455, 200, 46};
}

void Game::initLevel() {
    player = Player(player.getName(), 100, 1);
    enemies.clear();
    pickups.clear();
    items.clear();
    balls.clear();
    particles.clear();
    statusAlert.clear();

    waveNumber = 0;
    turnCount = 0;
    defeatedBlocks = 0;
    reviveCount = 0;
    phase = GamePhase::AIMING;
    pendingAdPurpose = AdPurpose::NONE;
    dxArmed = false;
    normalBallsToSpawn = 0;
    dxBallsToSpawn = 0;
    launcherX = PLAY_LEFT + PLAY_W * 0.5f;
    launcherY = FLOOR_Y - BALL_RADIUS - 2.0f;
    nextLauncherX = launcherX;
    nextLauncherSet = false;
    isDraggingAim = false;

    items.push_back(std::make_unique<DxItem>(0));
    items.push_back(std::make_unique<BallPackItem>(2, 3));

    spawnTopWave();
}

// ==================== 無盡波次生成與 Unicode 數學題庫 ====================

Enemy Game::createRandomCalculusEnemy(int wave, int gridCol) const {
    const int minHp = std::max(1, wave);
    const int maxHp = wave * 2 + 1;
    const int expReward = 35 + wave * 10;

    // 第一波穿插經典微積分入門題型，之後隨波次隨機生成
    if (wave == 1 && gridCol % 2 == 0) {
        if (randInt(0, 1) == 0) {
            return Enemy("微積分方塊", "∫₋₉⁹ x⁹⁹ dx + 1", 1, 6, expReward,
                         "奇函數對稱區間積分為 0，+1 = 1", gridCol, 1);
        }
        return Enemy("微積分方塊", "∑(n=1→∞)\n(2/3)ⁿ", 2, 6, expReward,
                     "無窮等比級數 (2/3)/(1-2/3) = 2", gridCol, 1);
    }

    int type = randInt(0, 4);
    std::string formula;
    std::string explanation;
    int trueHp = 1;

    switch (type) {
        case 0: {
            // 奇函數對稱區間定積分 + 常數 C
            trueHp = randInt(minHp, maxHp);
            int bound = randInt(3, 9);
            formula = "∫" + toSubscript(-bound) + toSuperscript(bound) +
                      " x⁹⁹ dx\n+ " + std::to_string(trueHp);
            explanation = "奇函數對稱區間積分為 0，結果 = " + std::to_string(trueHp);
            break;
        }
        case 1: {
            // 指數與對數律：e^(k ln2 + ln m) = 2^k * m
            int k = randInt(1, std::min(3, 1 + wave / 3));
            int pow2 = 1 << k;
            int m = std::max(1, randInt(std::max(1, minHp / pow2), std::max(1, maxHp / pow2)));
            trueHp = pow2 * m;
            formula = "e" + toSuperscript(k) + "ˡⁿ²⁺ˡⁿ" + toSuperscript(m);
            // 若數字較大，使用清楚括號寫法
            formula = "e^(" + std::to_string(k) + "ln2+ln" + std::to_string(m) + ")";
            explanation = "2" + toSuperscript(k) + " × " + std::to_string(m) + " = " +
                          std::to_string(trueHp);
            break;
        }
        case 2: {
            // 重要三角極限：lim(x→0) (A*B sinx)/(Bx) = A
            int a = randInt(minHp, maxHp);
            int b = randInt(2, 6);
            trueHp = a;
            formula = "lim(x→0)\n" + std::to_string(a * b) + "sinx / " + std::to_string(b) + "x";
            explanation = "lim(sinx/x)=1，結果 = " + std::to_string(a);
            break;
        }
        case 3: {
            // 定積分基本定理：∫₀ᵇ 2ax dx = a * b²
            int b = randInt(1, std::min(4, 1 + wave / 2));
            int a = std::max(1, randInt(std::max(1, minHp / (b * b)), std::max(1, maxHp / (b * b))));
            trueHp = a * b * b;
            formula = "∫" + toSubscript(0) + toSuperscript(b) + " " +
                      std::to_string(2 * a) + "x dx";
            explanation = std::to_string(a) + "x² 代入 0.." + std::to_string(b) +
                          " = " + std::to_string(trueHp);
            break;
        }
        default: {
            // 導數求值：(x² + bx)' | x=c = 2c + b
            int c = randInt(1, 3);
            int b = std::max(1, randInt(minHp, maxHp) - 2 * c);
            trueHp = 2 * c + b;
            formula = "(x²+" + std::to_string(b) + "x)'\nx=" + std::to_string(c);
            explanation = "2(" + std::to_string(c) + ")+" + std::to_string(b) +
                          " = " + std::to_string(trueHp);
            break;
        }
    }

    return Enemy("微積分方塊", formula, trueHp, 6, expReward, explanation, gridCol, 1);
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

    // 在剩餘空格中隨機刷出「+1 球」道具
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

// ==================== 檔案讀寫與戰鬥呼叫 ====================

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
        statusAlert = "[檔案錯誤] 無法寫入 " + recordFilePath;
        return;
    }

    std::time_t now = std::time(nullptr);
    std::tm* localTm = std::localtime(&now);
    std::ostringstream ts;
    if (localTm != nullptr) {
        ts << std::put_time(localTm, "%m-%d %H:%M");
    } else {
        ts << "Unknown";
    }

    outFile << "[" << ts.str() << "] "
            << player.getName()
            << " | 第" << waveNumber << "波"
            << " | Lv." << player.getLevel()
            << " | 擊破 " << defeatedBlocks << " 塊"
            << " | 復活 " << reviveCount << "次\n";
    outFile.flush();
    loadHistory();
}

void Game::executeAttack(Character& attacker, Character& defender) {
    attacker.attack(defender);
}

// ==================== 玩家操作與道具多型 ====================

void Game::startShooting() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    try {
        statusAlert.clear();
        // 不可選擇球數，每次一定發射全部持有彈珠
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
    } catch (const std::exception& e) {
        statusAlert = std::string("[例外] ") + e.what();
        isDraggingAim = false;
    }
}

void Game::startWatchDxAd() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    statusAlert.clear();
    pendingAdPurpose = AdPurpose::REFILL_DX;
    adTotalFrames = 180;
    adFramesRemaining = adTotalFrames;
    adTitleText = "《微積分必勝補習班》—— 觀看廣告獲得 +1 顆 dx 微分子彈！";
    phase = GamePhase::AD_PLAYING;
}

void Game::toggleArmDx() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    try {
        statusAlert.clear();
        DxItem* dx = getDxItem();
        if (dx == nullptr || dx->isDepleted()) {
            throw std::runtime_error("尚未持有 dx 微分子彈，請先點擊上方看廣告補充！");
        }
        dxArmed = !dxArmed;
    } catch (const std::exception& e) {
        statusAlert = std::string("[例外] ") + e.what();
    }
}

void Game::useBallPack() {
    if (phase != GamePhase::AIMING) {
        return;
    }
    try {
        statusAlert.clear();
        int idx = findItemIndexByName(items, "彈珠補充包");
        if (idx < 0) {
            throw std::invalid_argument("找不到道具：彈珠補充包");
        }
        Item& pack = *items[static_cast<std::size_t>(idx)];
        Enemy dummy("無目標", "0", 1, 1, 1, "");
        pack.use(player, dummy);
    } catch (const std::exception& e) {
        statusAlert = std::string("[例外] ") + e.what();
    }
}

void Game::completeAdReward() {
    if (pendingAdPurpose == AdPurpose::REFILL_DX) {
        // 觀看廣告僅補充 +1 顆 dx 微分子彈，不消耗回合也不會刷新敵人
        DxItem* dx = getDxItem();
        if (dx != nullptr) {
            dx->addBullet(1);
        }
        phase = GamePhase::AIMING;
    } else if (pendingAdPurpose == AdPurpose::REVIVE) {
        player.revive();
        ++reviveCount;
        for (auto& e : enemies) {
            if (e.isAlive() && e.getDistanceToLine() <= 1) {
                e.takeDamage(e.getHealth());
                spawnParticles(e.getX() + e.getWidth() * 0.5f,
                               e.getY() + e.getHeight() * 0.5f,
                               30, RGB(100, 255, 160));
                ++defeatedBlocks;
            }
        }
        enemies.erase(
            std::remove_if(enemies.begin(), enemies.end(),
                           [](const Enemy& e) { return !e.isAlive(); }),
            enemies.end());
        spawnTopWave();
        phase = GamePhase::AIMING;
    }
    pendingAdPurpose = AdPurpose::NONE;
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
        phase = GamePhase::REVIVE_PROMPT;
        return;
    }

    spawnTopWave();
    phase = GamePhase::AIMING;
}

void Game::finishShootingTurn() {
    ++turnCount;
    if (nextLauncherSet) {
        launcherX = clampValue(nextLauncherX, PLAY_LEFT + 20.0f, PLAY_RIGHT - 20.0f);
    }
    advanceBoardAndSpawn();
}

// ==================== 60FPS 物理引擎更新 ====================

void Game::updateFrame() {
    updateParticles();

    for (auto& e : enemies) {
        e.tickHitFlash();
    }

    if (phase == GamePhase::AD_PLAYING) {
        --adFramesRemaining;
        if (adFramesRemaining <= 0) {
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
    // 優先將已裝填的所有 dx 微分子彈一次依序發射，接著發射全部一般彈珠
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

    // 碰撞場上所有存活中的微積分方塊（Circle-AABB）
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
                // 微分子彈命中：透過多型呼叫 DxItem::use 直接將方塊血量歸零秒殺
                DxItem* dxItem = getDxItem();
                if (dxItem != nullptr) {
                    dxItem->use(player, target);
                } else {
                    target.takeDamage(target.getHealth());
                }
                spawnParticles(closestX, closestY, 18, RGB(255, 95, 220));
            } else {
                target.takeDamage(1);
                target.triggerHitFlash(5);
                spawnParticles(closestX, closestY, 5, RGB(255, 220, 90));
            }

            if (!target.isAlive()) {
                ++defeatedBlocks;
                player += target.getExpReward();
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

    if (phase == GamePhase::REVIVE_PROMPT) {
        if (btnReviveYes.contains(x, y)) {
            pendingAdPurpose = AdPurpose::REVIVE;
            adTotalFrames = 180;
            adFramesRemaining = adTotalFrames;
            adTitleText = "《CalculusBallz 復活急救站》—— 觀看廣告滿血復活！";
            phase = GamePhase::AD_PLAYING;
        } else if (btnReviveNo.contains(x, y)) {
            phase = GamePhase::GAME_OVER;
            saveRecord();
        }
        return;
    }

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
    if (btnBallPackItem.contains(x, y)) {
        useBallPack();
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
    std::string stageStr = "CalculusBallz 無盡模式  |  第 " + std::to_string(waveNumber) +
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

    RECT dangerRc = {PLAY_LEFT + 12, static_cast<int>(DANGER_Y) + 4, PLAY_RIGHT - 12, static_cast<int>(DANGER_Y) + 22};
    drawTextUtf8(hdc, "▲ 底部警戒線（觸底即失敗）", dangerRc, RGB(235, 95, 110), 12, false, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // 繪製所有存活的微積分算式方塊
    for (const auto& enemy : enemies) {
        if (!enemy.isAlive()) {
            continue;
        }
        int bx = static_cast<int>(enemy.getX());
        int by = static_cast<int>(enemy.getY());
        int bw = static_cast<int>(enemy.getWidth());
        int bh = static_cast<int>(enemy.getHeight());

        COLORREF brickFill = RGB(36, 98, 168);
        COLORREF brickBorder = RGB(90, 175, 255);
        if (enemy.getDistanceToLine() <= 1) {
            brickFill = RGB(165, 42, 58);
            brickBorder = RGB(255, 115, 130);
        } else if (enemy.getDistanceToLine() == 2) {
            brickFill = RGB(168, 108, 32);
            brickBorder = RGB(255, 190, 85);
        }
        if (enemy.getHitFlashFrames() > 0) {
            brickFill = RGB(220, 238, 255);
            brickBorder = RGB(255, 255, 255);
        }

        fillRoundRect(hdc, bx, by, bw, bh, 8, brickFill, brickBorder, 2);

        RECT formulaRc = {bx + 4, by + 4, bx + bw - 4, by + bh - 14};
        COLORREF fCol = (enemy.getHitFlashFrames() > 0) ? RGB(20, 30, 50) : RGB(255, 255, 255);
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

    // 繪製發射器底座與全部發射球數提示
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

    // 繪製飛行中的彈珠（dx 微分子彈為粉紫發光，一般彈珠為金黃色）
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
    // 玩家狀態卡
    fillRoundRect(hdc, px, 28, 300, 134, 8, RGB(30, 37, 56), RGB(68, 86, 122), 1);
    drawTextUtf8(hdc, "玩家：" + player.getName(), {px + 12, 34, px + 288, 58},
                 RGB(235, 242, 255), 16, true);
    drawTextUtf8(hdc, "等級：Lv." + std::to_string(player.getLevel()) +
                      "   波次：第 " + std::to_string(waveNumber) + " 波",
                 {px + 12, 62, px + 288, 84}, RGB(180, 210, 250), 14);
    drawTextUtf8(hdc, "連發彈珠數：" + std::to_string(player.getMaxBalls()) + " 顆（全數射出）",
                 {px + 12, 88, px + 288, 110}, RGB(120, 235, 255), 14, true);

    double expRatio = (player.getExpToNextLevel() > 0)
        ? static_cast<double>(player.getExperience()) / player.getExpToNextLevel()
        : 0.0;
    expRatio = clampValue(expRatio, 0.0, 1.0);
    fillRoundRect(hdc, px + 12, 120, 276, 12, 6, RGB(15, 20, 30), RGB(65, 80, 110), 1);
    int expW = clampValue(static_cast<int>(expRatio * 276), 0, 276);
    if (expW > 0) {
        fillRoundRect(hdc, px + 12, 120, expW, 12, 6, RGB(110, 165, 255), RGB(110, 165, 255), 1);
    }
    drawTextUtf8(hdc, "EXP: " + std::to_string(player.getExperience()) + "/" +
                      std::to_string(player.getExpToNextLevel()),
                 {px + 12, 136, px + 288, 154}, RGB(160, 175, 205), 12);

    // dx 微分子彈庫存與操作資訊卡
    DxItem* dxItem = getDxItem();
    int dxQty = (dxItem != nullptr) ? dxItem->getQuantity() : 0;

    fillRoundRect(hdc, px, 174, 300, 58, 8, RGB(28, 34, 50), RGB(60, 75, 108), 1);
    drawTextUtf8(hdc, "dx 微分子彈庫存：" + std::to_string(dxQty) + " 顆",
                 {px + 12, 180, px + 288, 204},
                 dxQty > 0 ? RGB(255, 145, 235) : RGB(190, 200, 220), 15, true);
    drawTextUtf8(hdc, "看廣告可無限次補充（不跳波次，也不會立刻消耗）",
                 {px + 12, 204, px + 288, 224}, RGB(150, 165, 195), 11);

    bool canAim = (phase == GamePhase::AIMING);
    drawButton(hdc, btnWatchDxAd,
               "看廣告補充 +1 顆 dx 微分子彈",
               RGB(95, 50, 110), RGB(210, 130, 235), canAim);

    std::string armText = dxArmed
        ? "已裝填！下次射擊一次發射 " + std::to_string(dxQty) + " 顆 dx（點擊取消）"
        : "裝填 dx 微分子彈（下次發射全數射出）";
    drawButton(hdc, btnArmDx, armText,
               dxArmed ? RGB(175, 45, 135) : RGB(58, 46, 82),
               dxArmed ? RGB(255, 155, 225) : RGB(155, 125, 200),
               canAim && dxQty > 0);

    int packIdx = findItemIndexByName(items, "彈珠補充包");
    int packQty = (packIdx >= 0) ? items[static_cast<std::size_t>(packIdx)]->getQuantity() : 0;
    drawButton(hdc, btnBallPackItem,
               "彈珠補充包 +3 顆  [剩 " + std::to_string(packQty) + "]",
               RGB(38, 102, 86), RGB(95, 215, 175), canAim && packQty > 0);

    // 無盡模式說明 / 例外提示卡
    fillRoundRect(hdc, px, 410, 300, 96, 8, RGB(18, 22, 34), RGB(55, 68, 96), 1);
    if (!statusAlert.empty()) {
        drawTextUtf8(hdc, statusAlert, {px + 10, 418, px + 290, 498},
                     RGB(255, 130, 145), 12, true, DT_LEFT | DT_VCENTER | DT_WORDBREAK);
    } else {
        drawTextUtf8(hdc, "玩法說明", {px + 10, 416, px + 290, 436},
                     RGB(130, 210, 255), 12, true);
        drawTextUtf8(hdc, "• 在左側場內按住左鍵拖曳瞄準，放開即射出全部球。\n• 撞擊綠色「+1」光球可增加彈珠數。\n• dx 微分子彈命中方塊即秒殺（d/dx(C)=0）。",
                     {px + 10, 438, px + 290, 498}, RGB(185, 200, 220), 11, false,
                     DT_LEFT | DT_TOP | DT_WORDBREAK);
    }

    // 歷史戰績區（game_record.txt）
    fillRoundRect(hdc, px, 518, 300, 126, 8, RGB(18, 22, 34), RGB(55, 68, 96), 1);
    drawTextUtf8(hdc, "歷史戰績 (game_record.txt)", {px + 10, 524, px + 290, 544},
                 RGB(255, 210, 120), 12, true);
    if (historyRecords.empty()) {
        drawTextUtf8(hdc, "（尚無紀錄，結束一局後自動寫入）", {px + 10, 552, px + 290, 574},
                     RGB(140, 150, 175), 11);
    } else {
        int startIdx = (historyRecords.size() > 5)
            ? static_cast<int>(historyRecords.size() - 5)
            : 0;
        int hy = 548;
        for (int i = startIdx; i < static_cast<int>(historyRecords.size()); ++i) {
            drawTextUtf8(hdc, historyRecords[static_cast<std::size_t>(i)],
                         {px + 10, hy, px + 290, hy + 18}, RGB(185, 200, 220), 11);
            hy += 18;
        }
    }

    drawButton(hdc, btnSpeedToggle,
               speedBoost2x ? "速度：2x 加速" : "速度：1x 正常",
               speedBoost2x ? RGB(145, 95, 32) : RGB(45, 58, 84),
               RGB(130, 165, 220), true);
    drawButton(hdc, btnRestart, "重新開始", RGB(75, 45, 55), RGB(195, 105, 120), true);
}

void Game::renderOverlay(HDC hdc) const {
    if (phase == GamePhase::AD_PLAYING) {
        fillRoundRect(hdc, PLAY_LEFT + 40, 230, PLAY_W - 80, 210, 14,
                      RGB(22, 28, 44), RGB(110, 215, 255), 2);
        drawTextUtf8(hdc, "模擬廣告播放中...", {PLAY_LEFT + 60, 250, PLAY_RIGHT - 60, 282},
                     RGB(255, 225, 115), 20, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, adTitleText, {PLAY_LEFT + 60, 290, PLAY_RIGHT - 60, 322},
                     RGB(220, 235, 255), 14, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        int secLeft = (adFramesRemaining + 59) / 60;
        drawTextUtf8(hdc, "倒數 " + std::to_string(secLeft) + " 秒後自動發放獎勵",
                     {PLAY_LEFT + 60, 330, PLAY_RIGHT - 60, 358},
                     RGB(150, 230, 255), 15, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        float prog = 1.0f - static_cast<float>(adFramesRemaining) / static_cast<float>(adTotalFrames);
        prog = clampValue(prog, 0.0f, 1.0f);
        int bw = PLAY_W - 160;
        fillRoundRect(hdc, PLAY_LEFT + 80, 376, bw, 16, 8, RGB(12, 16, 26), RGB(80, 120, 180), 1);
        int fw = clampValue(static_cast<int>(prog * bw), 4, bw);
        fillRoundRect(hdc, PLAY_LEFT + 80, 376, fw, 16, 8, RGB(85, 225, 165), RGB(85, 225, 165), 1);
        return;
    }

    if (phase == GamePhase::REVIVE_PROMPT) {
        fillRoundRect(hdc, PLAY_LEFT + 40, 220, PLAY_W - 80, 250, 14,
                      RGB(36, 20, 28), RGB(255, 95, 115), 2);
        drawTextUtf8(hdc, "方塊觸底！你已遭到秒殺！",
                     {PLAY_LEFT + 60, 245, PLAY_RIGHT - 60, 280},
                     RGB(255, 125, 140), 22, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, "是否要「死掉看廣告復活」？",
                     {PLAY_LEFT + 60, 295, PLAY_RIGHT - 60, 325},
                     RGB(240, 240, 250), 16, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, "觀看 3 秒廣告後將滿血復活，並清除底層危險方塊！",
                     {PLAY_LEFT + 60, 330, PLAY_RIGHT - 60, 360},
                     RGB(190, 205, 225), 13, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        drawButton(hdc, btnReviveYes, "看廣告復活", RGB(42, 130, 96), RGB(105, 240, 185), true);
        drawButton(hdc, btnReviveNo, "放棄挑戰", RGB(120, 48, 58), RGB(230, 110, 125), true);
        return;
    }

    if (phase == GamePhase::GAME_OVER) {
        COLORREF borderCol = RGB(240, 100, 120);
        fillRoundRect(hdc, PLAY_LEFT + 50, 180, PLAY_W - 100, 350, 14,
                      RGB(20, 26, 42), borderCol, 2);

        drawTextUtf8(hdc, "無盡挑戰結束！", {PLAY_LEFT + 70, 205, PLAY_RIGHT - 70, 245},
                     borderCol, 22, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        std::string s1 = "玩家名稱：" + player.getName() + "  |  最終等級：Lv." + std::to_string(player.getLevel());
        std::string s2 = "推進波次：第 " + std::to_string(waveNumber) + " 波  |  擊破方塊：" + std::to_string(defeatedBlocks) + " 塊";
        std::string s3 = "彈珠上限：" + std::to_string(player.getMaxBalls()) + " 顆  |  已存檔至 " + recordFilePath;

        drawTextUtf8(hdc, s1, {PLAY_LEFT + 70, 270, PLAY_RIGHT - 70, 300}, RGB(225, 235, 255), 15, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, s2, {PLAY_LEFT + 70, 310, PLAY_RIGHT - 70, 340}, RGB(225, 235, 255), 15, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, s3, {PLAY_LEFT + 70, 350, PLAY_RIGHT - 70, 380}, RGB(165, 210, 255), 13, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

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
    drawTextUtf8(hdc, text, rc, txtCol, 12, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
