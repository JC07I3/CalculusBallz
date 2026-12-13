#ifndef GAME_H
#define GAME_H

#include "Character.h"
#include "Item.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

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

// ==================== Game 遊戲主控類別 ====================

class Game {
private:
    Player player;
    std::vector<Enemy> enemies;
    std::vector<std::unique_ptr<Item>> items;
    std::size_t currentEnemyIndex;
    int turnCount;
    int defeatedBlocks;
    int reviveCount;
    bool gameOver;
    bool victory;
    std::string recordFilePath;

    void initLevel();
    void displayBanner() const;
    void displayHistory() const;
    void saveRecord() const;
    void displayTurnStatus(const Enemy& enemy) const;
    void displayItems() const;

    // 透過 Character 基底類別參考統一呼叫 attack()，展現動態多型
    void executeAttack(Character& attacker, Character& defender);

    bool handleShoot(Enemy& enemy);
    bool handleUseItemFromList(Enemy& enemy);
    bool handleUseItemByName(Enemy& enemy);
    void onEnemyDefeated(const Enemy& enemy, bool exactShot);
    bool handleDangerLine(Enemy& enemy);
    void displaySummary() const;

    static int readIntInput();
    static std::string readLineTrimmed();

public:
    explicit Game(const std::string& playerName,
                  const std::string& recordFile = "game_record.txt");

    void run();
};

#endif // GAME_H
