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
constexpr float ROW_H = 76.0f;
constexpr float GRID_TOP_Y = 78.0f;
constexpr float DANGER_Y = 610.0f;
constexpr float FLOOR_Y = 668.0f;

constexpr float BALL_RADIUS = 7.0f;
constexpr float BALL_SPEED = 11.5f;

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

float randFloat(float minV, float maxV) {
    float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
    return minV + t * (maxV - minV);
}
} // namespace

// ==================== 建構與初始化 ====================

Game::Game(const std::string& playerName, const std::string& recordFile)
    : player(playerName.empty() ? "無名微積分勇者" : playerName, 100, 45),
      currentEnemyIndex(0),
      turnCount(0),
      defeatedBlocks(0),
      reviveCount(0),
      victory(false),
      recordFilePath(recordFile),
      phase(GamePhase::AIMING),
      pendingAdPurpose(AdPurpose::NONE),
      adFramesRemaining(0),
      adTotalFrames(180),
      selectedBalls(45),
      ballsToSpawn(0),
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
    btnMinus10 = {px, 240, 52, 32};
    btnMinus1  = {px + 58, 240, 46, 32};
    btnPlus1   = {px + 196, 240, 46, 32};
    btnPlus10  = {px + 248, 240, 52, 32};
    btnMaxBalls = {px + 110, 278, 80, 26};

    btnDxItem       = {px, 332, 300, 44};
    btnBallPackItem = {px, 384, 300, 44};

    btnSpeedToggle = {px, 656, 144, 36};
    btnRestart     = {px + 156, 656, 144, 36};

    btnReviveYes = {PLAY_LEFT + 90, 390, 170, 46};
    btnReviveNo  = {PLAY_LEFT + 280, 390, 170, 46};
    btnGameOverRestart = {PLAY_LEFT + 170, 455, 200, 46};
}

void Game::initLevel() {
    player = Player(player.getName(), 100, 45);
    enemies.clear();
    items.clear();
    balls.clear();
    particles.clear();
    battleLogs.clear();

    currentEnemyIndex = 0;
    turnCount = 0;
    defeatedBlocks = 0;
    reviveCount = 0;
    victory = false;
    phase = GamePhase::AIMING;
    pendingAdPurpose = AdPurpose::NONE;
    selectedBalls = player.getMaxBalls();
    ballsToSpawn = 0;
    launcherX = PLAY_LEFT + PLAY_W * 0.5f;
    launcherY = FLOOR_Y - BALL_RADIUS - 2.0f;
    nextLauncherX = launcherX;
    nextLauncherSet = false;
    isDraggingAim = false;

    enemies.emplace_back(
        "第 1 關：奇函數對稱區間定積分",
        "∫_{-100}^{100} x^999 dx + 1",
        1, 5, 60,
        "奇函數對稱區間積分為 0，加上 1 得真實血量 1。",
        1, 3);

    enemies.emplace_back(
        "第 2 關：指數與對數律化簡",
        "e^{3ln2 + ln5}",
        40, 5, 80,
        "3ln2 + ln5 = ln(8*5) = ln(40)，故 e^{ln40} = 40。",
        0, 3);

    enemies.emplace_back(
        "第 3 關：重要三角極限",
        "lim_{x->0} (325 sin x) / (5x)",
        65, 5, 100,
        "lim(sin x / x) = 1，故原式 = (325/5)*1 = 65。",
        2, 3);

    enemies.emplace_back(
        "第 4 關：無窮等比級數",
        "∑_{n=1}^{∞} (2/3)^n",
        2, 5, 80,
        "首項 2/3、公比 2/3，級數和 = (2/3)/(1-2/3) = 2。",
        1, 3);

    enemies.emplace_back(
        "第 5 關（魔王）：定積分基本定理",
        "∫_{0}^{3} (6x^2 + 2x) dx",
        63, 5, 120,
        "反導函數 2x^3 + x^2，代入 [54+9] - 0 = 63。",
        1, 3);

    for (auto& e : enemies) {
        syncEnemyBounds(e);
    }

    items.push_back(std::make_unique<DxItem>(1));
    items.push_back(std::make_unique<BallPackItem>(2, 25));

    addLog("遊戲開始！左鍵拖曳瞄準放開即發射彈珠。");
    addLog("提示：滾輪或右側按鈕可調整發射球數！");
}

void Game::syncEnemyBounds(Enemy& enemy) {
    int rowIndex = 6 - enemy.getDistanceToLine();
    rowIndex = clampValue(rowIndex, 0, 6);
    float bx = PLAY_LEFT + enemy.getGridCol() * CELL_W + 6.0f;
    float by = GRID_TOP_Y + rowIndex * ROW_H;
    float bw = enemy.getColSpan() * CELL_W - 12.0f;
    float bh = ROW_H - 10.0f;
    enemy.setBounds(bx, by, bw, bh);
}

// ==================== 檔案讀寫與日誌 ====================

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
        addLog("[檔案錯誤] 無法寫入 " + recordFilePath);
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
            << " | Lv." << player.getLevel()
            << " | 破關 " << defeatedBlocks << "/" << enemies.size()
            << " | 復活 " << reviveCount << "次"
            << " | " << (victory ? "勝利" : "失敗") << "\n";
    outFile.flush();
    loadHistory();
}

void Game::addLog(const std::string& msg) {
    battleLogs.push_front(msg);
    while (battleLogs.size() > 6) {
        battleLogs.pop_back();
    }
}

void Game::executeAttack(Character& attacker, Character& defender) {
    attacker.attack(defender);
}

// ==================== 玩家操作與道具多型 ====================

void Game::adjustSelectedBalls(int delta) {
    if (phase != GamePhase::AIMING) {
        return;
    }
    selectedBalls = clampValue(selectedBalls + delta, 1, player.getMaxBalls());
}

void Game::startShooting() {
    if (phase != GamePhase::AIMING || currentEnemyIndex >= enemies.size()) {
        return;
    }
    try {
        player.setPendingBalls(selectedBalls);
        ballsToSpawn = player.getPendingBalls();
        balls.clear();
        spawnCooldown = 0;
        nextLauncherSet = false;
        phase = GamePhase::SHOOTING;
        isDraggingAim = false;
        addLog("發射 " + std::to_string(ballsToSpawn) + " 顆彈珠！");
    } catch (const std::exception& e) {
        addLog(std::string("[例外] ") + e.what());
        isDraggingAim = false;
    }
}

void Game::useItemByName(const std::string& itemName) {
    if (phase != GamePhase::AIMING || currentEnemyIndex >= enemies.size()) {
        return;
    }
    try {
        int idx = findItemIndexByName(items, itemName);
        if (idx < 0) {
            throw std::invalid_argument("找不到道具：" + itemName);
        }

        Item& item = *items[static_cast<std::size_t>(idx)];
        if (item.isDepleted()) {
            throw std::runtime_error("道具「" + item.getName() + "」已耗盡！");
        }

        if (item.requiresAd()) {
            pendingAdPurpose = AdPurpose::DX_KILL;
            adTotalFrames = 180;
            adFramesRemaining = adTotalFrames;
            adTitleText = "《微積分必勝補習班》—— d/dx(常數) = 0！";
            phase = GamePhase::AD_PLAYING;
        } else {
            item.use(player, enemies[currentEnemyIndex]);
            selectedBalls = player.getMaxBalls();
            addLog(item.getLastUseMessage());
        }
    } catch (const std::exception& e) {
        addLog(std::string("[例外] ") + e.what());
    }
}

void Game::completeAdReward() {
    if (currentEnemyIndex >= enemies.size()) {
        phase = GamePhase::GAME_OVER;
        return;
    }
    Enemy& enemy = enemies[currentEnemyIndex];

    if (pendingAdPurpose == AdPurpose::DX_KILL) {
        try {
            int idx = findItemIndexByName(items, "dx 秒殺");
            if (idx >= 0) {
                Item& dx = *items[static_cast<std::size_t>(idx)];
                dx.use(player, enemy);
                addLog(dx.getLastUseMessage());
                spawnParticles(enemy.getX() + enemy.getWidth() * 0.5f,
                               enemy.getY() + enemy.getHeight() * 0.5f,
                               36, RGB(0, 230, 255));
                ++turnCount;
                onEnemyDefeated(enemy, false);
                ++defeatedBlocks;
                ++currentEnemyIndex;
                if (currentEnemyIndex >= enemies.size()) {
                    victory = true;
                    phase = GamePhase::GAME_OVER;
                    saveRecord();
                } else {
                    phase = GamePhase::AIMING;
                    selectedBalls = clampValue(selectedBalls, 1, player.getMaxBalls());
                }
            }
        } catch (const std::exception& e) {
            addLog(std::string("[例外] ") + e.what());
            phase = GamePhase::AIMING;
        }
    } else if (pendingAdPurpose == AdPurpose::REVIVE) {
        player.revive();
        ++reviveCount;
        enemy.takeDamage(enemy.getHealth());
        spawnParticles(enemy.getX() + enemy.getWidth() * 0.5f,
                       enemy.getY() + enemy.getHeight() * 0.5f,
                       36, RGB(100, 255, 160));
        addLog("看廣告復活成功！已強制清除壓線方塊！");
        addLog("解析：" + enemy.getExplanation());

        ++defeatedBlocks;
        ++currentEnemyIndex;
        if (currentEnemyIndex >= enemies.size()) {
            victory = true;
            phase = GamePhase::GAME_OVER;
            saveRecord();
        } else {
            phase = GamePhase::AIMING;
            selectedBalls = clampValue(selectedBalls, 1, player.getMaxBalls());
        }
    }
    pendingAdPurpose = AdPurpose::NONE;
}

void Game::onEnemyDefeated(const Enemy& enemy, bool exactShot) {
    int expGain = enemy.getExpReward();
    if (exactShot) {
        expGain += 20;
        addLog("★ 精準心算一擊擊破！額外 +20 EXP！");
    } else {
        addLog("擊破「" + enemy.getName() + "」！真實血量=" +
               std::to_string(enemy.getMaxHealth()));
    }
    addLog("解析：" + enemy.getExplanation());

    int oldLevel = player.getLevel();
    player += expGain;
    if (player.getLevel() > oldLevel) {
        addLog("★ 升級至 Lv." + std::to_string(player.getLevel()) +
               "！彈珠上限提升為 " + std::to_string(player.getMaxBalls()) + " 顆");
    }
}

void Game::finishShootingTurn() {
    ++turnCount;
    if (nextLauncherSet) {
        launcherX = clampValue(nextLauncherX, PLAY_LEFT + 20.0f, PLAY_RIGHT - 20.0f);
    }

    if (currentEnemyIndex >= enemies.size()) {
        victory = true;
        phase = GamePhase::GAME_OVER;
        saveRecord();
        return;
    }

    Enemy& enemy = enemies[currentEnemyIndex];
    if (!enemy.isAlive()) {
        bool exactShot = (player.getPendingBalls() == enemy.getMaxHealth());
        onEnemyDefeated(enemy, exactShot);
        ++defeatedBlocks;
        ++currentEnemyIndex;

        if (currentEnemyIndex >= enemies.size()) {
            victory = true;
            phase = GamePhase::GAME_OVER;
            saveRecord();
        } else {
            phase = GamePhase::AIMING;
            selectedBalls = clampValue(selectedBalls, 1, player.getMaxBalls());
        }
        return;
    }

    enemy.advance();
    syncEnemyBounds(enemy);
    addLog("方塊未擊破，向下逼近！剩餘警戒距離：" +
           std::to_string(enemy.getDistanceToLine()) + " 格");

    if (enemy.hasReachedDangerLine()) {
        executeAttack(enemy, player);
        addLog("!!! 方塊壓線秒殺玩家！可選擇看廣告復活。");
        phase = GamePhase::REVIVE_PROMPT;
    } else {
        phase = GamePhase::AIMING;
        selectedBalls = clampValue(selectedBalls, 1, player.getMaxBalls());
    }
}

// ==================== 60FPS 物理引擎更新 ====================

void Game::updateFrame() {
    updateParticles();

    if (currentEnemyIndex < enemies.size()) {
        enemies[currentEnemyIndex].tickHitFlash();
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
    if (ballsToSpawn > 0) {
        if (spawnCooldown <= 0) {
            Ball b;
            b.x = launcherX;
            b.y = launcherY;
            b.vx = aimDirX * BALL_SPEED;
            b.vy = aimDirY * BALL_SPEED;
            b.active = true;
            balls.push_back(b);
            --ballsToSpawn;
            spawnCooldown = 3;
        } else {
            --spawnCooldown;
        }
    }

    Enemy* target = (currentEnemyIndex < enemies.size()) ? &enemies[currentEnemyIndex] : nullptr;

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
            updateBallSubstep(b, target);
        }
        if (b.active) {
            anyActive = true;
        }
    }

    if (ballsToSpawn == 0 && !anyActive) {
        finishShootingTurn();
    }
}

void Game::updateBallSubstep(Ball& ball, Enemy* target) {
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

    if (target != nullptr && target->isAlive()) {
        float rx = target->getX();
        float ry = target->getY();
        float rw = target->getWidth();
        float rh = target->getHeight();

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

            target->takeDamage(1);
            target->triggerHitFlash(5);
            spawnParticles(closestX, closestY, 6, RGB(255, 220, 90));

            if (!target->isAlive()) {
                spawnParticles(rx + rw * 0.5f, ry + rh * 0.5f, 32, RGB(80, 220, 255));
            }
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
            victory = false;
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

    if (btnMinus10.contains(x, y)) { adjustSelectedBalls(-10); return; }
    if (btnMinus1.contains(x, y))  { adjustSelectedBalls(-1);  return; }
    if (btnPlus1.contains(x, y))   { adjustSelectedBalls(1);   return; }
    if (btnPlus10.contains(x, y))  { adjustSelectedBalls(10);  return; }
    if (btnMaxBalls.contains(x, y)) {
        selectedBalls = player.getMaxBalls();
        return;
    }

    if (btnDxItem.contains(x, y)) {
        useItemByName("dx 秒殺");
        return;
    }
    if (btnBallPackItem.contains(x, y)) {
        useItemByName("彈珠補充包");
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

void Game::onMouseWheel(int delta) {
    int step = (delta > 0) ? 1 : -1;
    adjustSelectedBalls(step);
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
    std::string stageStr = "CalculusBallz  |  第 " +
                           std::to_string(std::min(currentEnemyIndex + 1, enemies.size())) +
                           " / " + std::to_string(enemies.size()) +
                           " 關  |  回合：" + std::to_string(turnCount);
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

    RECT dangerRc = {PLAY_LEFT + 12, static_cast<int>(DANGER_Y) - 18, PLAY_RIGHT - 12, static_cast<int>(DANGER_Y)};
    drawTextUtf8(hdc, "▼ 底部警戒線（壓線即秒殺）", dangerRc, RGB(235, 95, 110), 12, false, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    if (currentEnemyIndex < enemies.size()) {
        const Enemy& enemy = enemies[currentEnemyIndex];
        if (enemy.isAlive()) {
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

            fillRoundRect(hdc, bx, by, bw, bh, 10, brickFill, brickBorder, 2);

            RECT titleRc = {bx + 8, by + 6, bx + bw - 8, by + 24};
            drawTextUtf8(hdc, enemy.getName(), titleRc, RGB(205, 228, 255), 12, false,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            RECT formulaRc = {bx + 8, by + 22, bx + bw - 8, by + bh - 18};
            COLORREF fCol = (enemy.getHitFlashFrames() > 0) ? RGB(20, 30, 50) : RGB(255, 255, 255);
            drawTextUtf8(hdc, enemy.getFormula(), formulaRc, fCol, 18, true,
                         DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            int barX = bx + 14;
            int barY = by + bh - 14;
            int barW = bw - 28;
            int barH = 7;
            fillRoundRect(hdc, barX, barY, barW, barH, 4, RGB(15, 20, 30), RGB(60, 80, 110), 1);
            int filledW = clampValue(static_cast<int>(std::round(enemy.getHealthRatio() * barW)), 2, barW);
            fillRoundRect(hdc, barX, barY, filledW, barH, 4, RGB(75, 235, 175), RGB(75, 235, 175), 1);
        }
    }

    if (isDraggingAim && aimValid && phase == GamePhase::AIMING) {
        renderAimPreview(hdc);
    }

    int lx = static_cast<int>(launcherX);
    int ly = static_cast<int>(launcherY);
    HBRUSH lBrush = CreateSolidBrush(RGB(80, 215, 255));
    HPEN lPen = CreatePen(PS_SOLID, 2, RGB(220, 248, 255));
    HBRUSH oldB = static_cast<HBRUSH>(SelectObject(hdc, lBrush));
    HPEN oldP = static_cast<HPEN>(SelectObject(hdc, lPen));
    Ellipse(hdc, lx - 9, ly - 9, lx + 9, ly + 9);
    SelectObject(hdc, oldB);
    SelectObject(hdc, oldP);
    DeleteObject(lBrush);
    DeleteObject(lPen);

    RECT ballCntRc = {lx - 50, ly + 10, lx + 50, ly + 30};
    drawTextUtf8(hdc, "x" + std::to_string(selectedBalls), ballCntRc,
                 RGB(140, 230, 255), 13, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    HBRUSH bBrush = CreateSolidBrush(RGB(255, 235, 120));
    HPEN bPen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
    oldB = static_cast<HBRUSH>(SelectObject(hdc, bBrush));
    oldP = static_cast<HPEN>(SelectObject(hdc, bPen));
    for (const auto& b : balls) {
        if (!b.active) {
            continue;
        }
        int bx = static_cast<int>(b.x);
        int by = static_cast<int>(b.y);
        int r = static_cast<int>(BALL_RADIUS);
        Ellipse(hdc, bx - r, by - r, bx + r, by + r);
    }
    SelectObject(hdc, oldB);
    SelectObject(hdc, oldP);
    DeleteObject(bBrush);
    DeleteObject(bPen);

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

    HPEN aimPen = CreatePen(PS_DOT, 2, RGB(120, 240, 255));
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
    fillRoundRect(hdc, px, 28, 300, 134, 8, RGB(30, 37, 56), RGB(68, 86, 122), 1);
    drawTextUtf8(hdc, "玩家：" + player.getName(), {px + 12, 34, px + 288, 58},
                 RGB(235, 242, 255), 16, true);
    drawTextUtf8(hdc, "等級：Lv." + std::to_string(player.getLevel()) +
                      "   HP：" + std::to_string(player.getHealth()) + "/" +
                      std::to_string(player.getMaxHealth()),
                 {px + 12, 62, px + 288, 84}, RGB(180, 210, 250), 14);
    drawTextUtf8(hdc, "持有彈珠上限：" + std::to_string(player.getMaxBalls()) + " 顆",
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

    fillRoundRect(hdc, px, 174, 300, 140, 8, RGB(28, 34, 50), RGB(60, 75, 108), 1);
    drawTextUtf8(hdc, "心算發射球數（左鍵拖曳瞄準發射）", {px + 10, 182, px + 290, 204},
                 RGB(215, 225, 245), 13, true);
    drawTextUtf8(hdc, "滾輪可微調；若射太多會浪費或不足會被推進", {px + 10, 204, px + 290, 224},
                 RGB(145, 160, 190), 11);

    bool canAim = (phase == GamePhase::AIMING);
    drawButton(hdc, btnMinus10, "-10", RGB(48, 58, 84), RGB(90, 110, 150), canAim);
    drawButton(hdc, btnMinus1, "-1", RGB(48, 58, 84), RGB(90, 110, 150), canAim);

    fillRoundRect(hdc, px + 110, 240, 80, 32, 6, RGB(18, 22, 34), RGB(100, 210, 255), 1);
    drawTextUtf8(hdc, std::to_string(selectedBalls), {px + 110, 240, px + 190, 272},
                 RGB(255, 235, 120), 17, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    drawButton(hdc, btnPlus1, "+1", RGB(48, 58, 84), RGB(90, 110, 150), canAim);
    drawButton(hdc, btnPlus10, "+10", RGB(48, 58, 84), RGB(90, 110, 150), canAim);
    drawButton(hdc, btnMaxBalls, "MAX", RGB(40, 85, 125), RGB(95, 175, 255), canAim);

    int dxQty = items.empty() ? 0 : items[0]->getQuantity();
    int packQty = (items.size() > 1) ? items[1]->getQuantity() : 0;
    drawButton(hdc, btnDxItem,
               "dx 秒殺（看廣告）  [剩 " + std::to_string(dxQty) + "]",
               RGB(115, 48, 92), RGB(225, 115, 185), canAim && dxQty > 0);
    drawButton(hdc, btnBallPackItem,
               "彈珠補充包 +25 顆  [剩 " + std::to_string(packQty) + "]",
               RGB(38, 102, 86), RGB(95, 215, 175), canAim && packQty > 0);

    fillRoundRect(hdc, px, 438, 300, 124, 8, RGB(18, 22, 34), RGB(55, 68, 96), 1);
    drawTextUtf8(hdc, "戰況 / 數學解析日誌", {px + 10, 444, px + 290, 464},
                 RGB(130, 210, 255), 13, true);
    int logY = 466;
    for (const auto& line : battleLogs) {
        drawTextUtf8(hdc, "• " + line, {px + 10, logY, px + 290, logY + 16},
                     RGB(210, 220, 235), 11);
        logY += 16;
        if (logY > 548) break;
    }

    fillRoundRect(hdc, px, 568, 300, 80, 8, RGB(18, 22, 34), RGB(55, 68, 96), 1);
    drawTextUtf8(hdc, "歷史戰績 (game_record.txt)", {px + 10, 572, px + 290, 590},
                 RGB(255, 210, 120), 12, true);
    if (historyRecords.empty()) {
        drawTextUtf8(hdc, "（尚無紀錄，完成一局後自動寫入）", {px + 10, 594, px + 290, 612},
                     RGB(140, 150, 175), 11);
    } else {
        int startIdx = (historyRecords.size() > 3)
            ? static_cast<int>(historyRecords.size() - 3)
            : 0;
        int hy = 592;
        for (int i = startIdx; i < static_cast<int>(historyRecords.size()); ++i) {
            drawTextUtf8(hdc, historyRecords[static_cast<std::size_t>(i)],
                         {px + 10, hy, px + 290, hy + 16}, RGB(185, 200, 220), 10);
            hy += 17;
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
        drawTextUtf8(hdc, "方塊壓線！你已遭到秒殺！",
                     {PLAY_LEFT + 60, 245, PLAY_RIGHT - 60, 280},
                     RGB(255, 125, 140), 22, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, "是否要「死掉看廣告復活」？",
                     {PLAY_LEFT + 60, 295, PLAY_RIGHT - 60, 325},
                     RGB(240, 240, 250), 16, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        drawTextUtf8(hdc, "觀看 3 秒廣告後將滿血復活，並直接清除該壓線方塊！",
                     {PLAY_LEFT + 60, 330, PLAY_RIGHT - 60, 360},
                     RGB(190, 205, 225), 13, false, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        drawButton(hdc, btnReviveYes, "看廣告復活", RGB(42, 130, 96), RGB(105, 240, 185), true);
        drawButton(hdc, btnReviveNo, "放棄挑戰", RGB(120, 48, 58), RGB(230, 110, 125), true);
        return;
    }

    if (phase == GamePhase::GAME_OVER) {
        COLORREF borderCol = victory ? RGB(95, 235, 175) : RGB(240, 100, 120);
        fillRoundRect(hdc, PLAY_LEFT + 50, 180, PLAY_W - 100, 350, 14,
                      RGB(20, 26, 42), borderCol, 2);

        std::string title = victory ? "恭喜通關！微積分試煉制霸！" : "挑戰結束！再接再厲！";
        drawTextUtf8(hdc, title, {PLAY_LEFT + 70, 205, PLAY_RIGHT - 70, 245},
                     borderCol, 22, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        std::string s1 = "玩家名稱：" + player.getName() + "  |  最終等級：Lv." + std::to_string(player.getLevel());
        std::string s2 = "擊破方塊：" + std::to_string(defeatedBlocks) + " / " + std::to_string(enemies.size()) +
                         "  |  總回合數：" + std::to_string(turnCount);
        std::string s3 = "廣告復活：" + std::to_string(reviveCount) + " 次  |  已存檔至 " + recordFilePath;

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
    drawTextUtf8(hdc, text, rc, txtCol, 13, true, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
