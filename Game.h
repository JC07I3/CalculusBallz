#ifndef GAME_H
#define GAME_H

#include "Character.h"
#include "Item.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// ==================== 通用樣板函式（Template） ====================

// 樣板函式 1：將任意可比較型別的數值限制在 [minVal, maxVal] 區間內
template <typename T>
T clampValue(const T& value, const T& minVal, const T& maxVal) {
    if (value < minVal) {
        return minVal;
    }
    if (value > maxVal) {
        return maxVal;
    }
    return value;
}

// 樣板函式 2：在智慧指標容器中依據物件名稱搜尋對應索引，找不到回傳 -1
template <typename T>
int findItemIndexByName(const std::vector<std::unique_ptr<T>>& container,
                        const std::string& targetName) {
    for (std::size_t i = 0; i < container.size(); ++i) {
        if (container[i] && container[i]->getName() == targetName) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ==================== 2D 物理彈珠、場上球數道具、粒子與 UI 結構 ====================

struct Ball {
    float x;
    float y;
    float vx;
    float vy;
    bool active;
    bool isDx; // true 表示為微分子彈，命中方塊直接秒殺
};

struct BallPickup {
    float x;
    float y;
    int gridCol;
    int distanceToLine;
    bool active;
};

struct Particle {
    float x;
    float y;
    float vx;
    float vy;
    int life;
    int maxLife;
    COLORREF color;
};

struct UiRect {
    int x;
    int y;
    int w;
    int h;

    bool contains(int px, int py) const {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }
};

enum class GamePhase {
    AIMING,         // 等待玩家拖曳瞄準或使用道具
    SHOOTING,       // 彈珠連發與物理反彈進行中
    AD_PLAYING,     // 播放模擬廣告倒數（補充 dx 子彈或復活）
    REVIVE_PROMPT,  // 壓線陣亡，詢問是否看廣告復活
    GAME_OVER       // 結算畫面（挑戰結束）
};

enum class AdPurpose {
    NONE,
    REFILL_DX,
    REVIVE
};

// ==================== Game 遊戲主控類別（無盡波次 Win32 GDI 引擎） ====================

class Game {
public:
    static constexpr int CLIENT_W = 920;
    static constexpr int CLIENT_H = 720;

private:
    Player player;
    std::vector<Enemy> enemies;
    std::vector<BallPickup> pickups;
    std::vector<std::unique_ptr<Item>> items;
    int waveNumber;
    int turnCount;
    int defeatedBlocks;
    int reviveCount;
    std::string statusAlert;
    std::string recordFilePath;

    // 遊戲狀態機與物理引擎狀態
    GamePhase phase;
    AdPurpose pendingAdPurpose;
    int adFramesRemaining;
    int adTotalFrames;
    std::string adTitleText;

    bool dxArmed;
    int normalBallsToSpawn;
    int dxBallsToSpawn;
    int spawnCooldown;
    bool speedBoost2x;

    float launcherX;
    float launcherY;
    float nextLauncherX;
    bool nextLauncherSet;

    bool isDraggingAim;
    float aimDirX;
    float aimDirY;
    bool aimValid;
    int mouseX;
    int mouseY;

    std::vector<Ball> balls;
    std::vector<Particle> particles;
    std::vector<std::string> historyRecords;

    // 互動按鈕區域
    UiRect btnWatchDxAd;
    UiRect btnArmDx;
    UiRect btnBallPackItem;
    UiRect btnSpeedToggle;
    UiRect btnRestart;
    UiRect btnReviveYes;
    UiRect btnReviveNo;
    UiRect btnGameOverRestart;

    void initLevel();
    void initButtonLayout();
    void spawnTopWave();
    Enemy createRandomCalculusEnemy(int wave, int gridCol) const;
    void syncEnemyBounds(Enemy& enemy);
    void syncPickupBounds(BallPickup& pickup);
    DxItem* getDxItem() const;

    void loadHistory();
    void saveRecord();

    // 透過 Character 基底類別參考統一呼叫 attack()，展現動態多型
    void executeAttack(Character& attacker, Character& defender);

    void startShooting();
    void startWatchDxAd();
    void toggleArmDx();
    void useBallPack();
    void completeAdReward();
    void advanceBoardAndSpawn();
    void finishShootingTurn();

    void stepPhysics();
    void updateBallSubstep(Ball& ball);
    void spawnParticles(float x, float y, int count, COLORREF color);
    void updateParticles();

    // Win32 GDI 繪圖輔助
    void renderPlayfield(HDC hdc) const;
    void renderAimPreview(HDC hdc) const;
    void renderSidePanel(HDC hdc) const;
    void renderOverlay(HDC hdc) const;
    void drawButton(HDC hdc, const UiRect& rect, const std::string& text,
                    COLORREF bgColor, COLORREF borderColor, bool enabled = true) const;

public:
    explicit Game(const std::string& playerName,
                  const std::string& recordFile = "game_record.txt");

    void updateFrame();
    void render(HDC hdc) const;

    void onMouseDown(int x, int y);
    void onMouseMove(int x, int y);
    void onMouseUp(int x, int y);
    void onRightClick();
};

#endif // GAME_H
