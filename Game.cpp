#include "Game.h"

#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

// ==================== 建構與初始化 ====================

Game::Game(const std::string& playerName, const std::string& recordFile)
    : player(playerName.empty() ? "無名微積分勇者" : playerName, 100, 45),
      currentEnemyIndex(0),
      turnCount(0),
      defeatedBlocks(0),
      reviveCount(0),
      gameOver(false),
      victory(false),
      recordFilePath(recordFile) {}

void Game::initLevel() {
    enemies.clear();
    items.clear();
    currentEnemyIndex = 0;
    turnCount = 0;
    defeatedBlocks = 0;
    reviveCount = 0;
    gameOver = false;
    victory = false;

    // 內建微積分算式方塊題庫（前四題為指定經典題型，第五題為定積分最終魔王）
    enemies.emplace_back(
        "第 1 關：奇函數對稱區間定積分陷阱",
        "∫_{-100}^{100} x^999 dx + 1",
        1,
        3,
        60,
        "x^999 為奇函數，在對稱區間 [-100, 100] 的定積分為 0，加上 1 後答案為 1。"
    );

    enemies.emplace_back(
        "第 2 關：指數與對數律化簡",
        "e^{3ln2 + ln5}",
        40,
        3,
        80,
        "3ln2 + ln5 = ln(2^3 * 5) = ln(40)，故 e^{ln(40)} = 40。"
    );

    enemies.emplace_back(
        "第 3 關：重要三角極限",
        "lim_{x->0} (325 sin x) / (5x)",
        65,
        3,
        100,
        "因 lim_{x->0} (sin x)/x = 1，原式 = (325 / 5) * 1 = 65。"
    );

    enemies.emplace_back(
        "第 4 關：無窮等比級數",
        "∑_{n=1}^{∞} (2/3)^n",
        2,
        3,
        80,
        "首項 a1 = 2/3，公比 r = 2/3，級數和 = a1 / (1 - r) = (2/3) / (1/3) = 2。"
    );

    enemies.emplace_back(
        "第 5 關（最終魔王）：微積分基本定理定積分",
        "∫_{0}^{3} (6x^2 + 2x) dx",
        63,
        3,
        120,
        "反導函數為 2x^3 + x^2，代入上下限 [2(27) + 9] - 0 = 63。"
    );

    // 透過 std::unique_ptr<Item> 存放不同衍生道具以支援多型呼叫
    items.push_back(std::make_unique<DxItem>(1));
    items.push_back(std::make_unique<BallPackItem>(2, 25));
}

// ==================== 畫面顯示與檔案讀寫 ====================

void Game::displayBanner() const {
    std::cout << "\n==============================================================\n";
    std::cout << "            CalculusBallz —— 微積分彈珠打磚塊 CLI             \n";
    std::cout << "==============================================================\n";
    std::cout << "【玩法規則】\n";
    std::cout << " 1. 每個微積分方塊的「真實數學計算結果（正整數）」即為其隱藏血量。\n";
    std::cout << " 2. 畫面只會顯示算式與剩餘血量比例條，請心算推導答案再發射彈珠！\n";
    std::cout << " 3. 每顆彈珠固定造成 1 點傷害；發射數 >= 剩餘血量即可擊碎方塊。\n";
    std::cout << " 4. 若未擊破，方塊將扣血並向下推進 1 格；距離歸 0 將壓線秒殺玩家！\n";
    std::cout << " 5. 善用「dx 秒殺（看廣告）」、「彈珠補充包（不耗回合）」與「看廣告復活」。\n";
    std::cout << "==============================================================\n";
}

void Game::displayHistory() const {
    std::ifstream inFile(recordFilePath);
    std::cout << "\n------------------- [ 歷史玩家戰績紀錄 ] -------------------\n";
    if (!inFile.is_open()) {
        std::cout << "（目前尚無歷史戰績檔案 " << recordFilePath << "，成為第一位挑戰者吧！）\n";
        std::cout << "------------------------------------------------------------\n";
        return;
    }

    std::string line;
    bool hasContent = false;
    while (std::getline(inFile, line)) {
        if (!line.empty()) {
            std::cout << "  " << line << "\n";
            hasContent = true;
        }
    }
    if (!hasContent) {
        std::cout << "（戰績檔案目前為空白。）\n";
    }
    std::cout << "------------------------------------------------------------\n";
}

void Game::saveRecord() const {
    std::ofstream outFile(recordFilePath, std::ios::app);
    if (!outFile.is_open()) {
        std::cerr << "\n[檔案錯誤] 無法開啟 " << recordFilePath << " 寫入戰績！\n";
        return;
    }

    std::time_t now = std::time(nullptr);
    std::tm* localTm = std::localtime(&now);
    std::ostringstream timeStream;
    if (localTm != nullptr) {
        timeStream << std::put_time(localTm, "%Y-%m-%d %H:%M:%S");
    } else {
        timeStream << "UnknownTime";
    }

    outFile << "[" << timeStream.str() << "] "
            << "玩家: " << player.getName()
            << " | 最終等級: Lv." << player.getLevel()
            << " | 擊破方塊數: " << defeatedBlocks << "/" << enemies.size()
            << " | 廣告復活次數: " << reviveCount
            << " | 結果: " << (victory ? "通關勝利" : "挑戰失敗")
            << "\n";

    if (outFile.good()) {
        std::cout << "\n[存檔完成] 本局戰績已附加寫入至 " << recordFilePath << "。\n";
    }
}

void Game::displayTurnStatus(const Enemy& enemy) const {
    constexpr int expBarWidth = 10;
    double rawExpRatio = (player.getExpToNextLevel() > 0)
        ? static_cast<double>(player.getExperience()) /
          static_cast<double>(player.getExpToNextLevel())
        : 0.0;
    // 呼叫樣板函式 clampValue 確保比例與進度格數不越界
    const double expRatio = clampValue(rawExpRatio, 0.0, 1.0);
    const int expFilled = clampValue(static_cast<int>(expRatio * expBarWidth), 0, expBarWidth);
    std::string expBar(static_cast<std::size_t>(expFilled), '=');
    expBar.append(static_cast<std::size_t>(expBarWidth - expFilled), '-');

    std::cout << "\n==============================================================\n";
    std::cout << "【關卡進度】第 " << (currentEnemyIndex + 1) << " / " << enemies.size()
              << " 題  |  已進行回合數：" << turnCount << "\n";
    std::cout << "【玩家狀態】" << player.getName()
              << "  |  Lv." << player.getLevel()
              << "  |  EXP: [" << expBar << "] "
              << player.getExperience() << "/" << player.getExpToNextLevel() << "\n";
    std::cout << "            HP: " << player.getHealth() << "/" << player.getMaxHealth()
              << "  |  目前持有彈珠上限：" << player.getMaxBalls() << " 顆\n";
    std::cout << "==============================================================\n";

    // 使用重載的 operator<< 輸出 Enemy 方塊（隱藏真實血量數字）
    std::cout << enemy << "\n";
}

void Game::displayItems() const {
    std::cout << "\n--- [ 特殊道具清單 ] ---\n";
    for (std::size_t i = 0; i < items.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << items[i]->getName()
                  << " (剩餘次數：" << items[i]->getQuantity() << ")\n"
                  << "      說明：" << items[i]->getDescription() << "\n";
    }
    std::cout << "------------------------\n";
}

// ==================== 輸入輔助與戰鬥流程 ====================

int Game::readIntInput() {
    int value = 0;
    if (!(std::cin >> value)) {
        if (std::cin.eof()) {
            throw std::runtime_error("偵測到輸入串流結束 (EOF)，遊戲將自動結束。");
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw std::invalid_argument("輸入格式錯誤：請輸入有效的整數，不可包含非數字字元！");
    }

    // 清除同列剩餘字元並檢查是否夾雜非空白字元（如 "12abc"）
    std::string remainder;
    std::getline(std::cin, remainder);
    for (char ch : remainder) {
        if (!std::isspace(static_cast<unsigned char>(ch))) {
            throw std::invalid_argument("輸入格式錯誤：數字後方不可夾雜其他字元！");
        }
    }
    return value;
}

std::string Game::readLineTrimmed() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("偵測到輸入串流結束 (EOF)，遊戲將自動結束。");
    }
    std::size_t start = 0;
    while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start]))) {
        ++start;
    }
    std::size_t end = line.size();
    while (end > start && std::isspace(static_cast<unsigned char>(line[end - 1]))) {
        --end;
    }
    return line.substr(start, end - start);
}

void Game::executeAttack(Character& attacker, Character& defender) {
    attacker.attack(defender);
}

bool Game::handleShoot(Enemy& enemy) {
    std::cout << "請輸入要發射的彈珠數量 (1 ~ " << player.getMaxBalls() << ")：";
    const int balls = readIntInput();

    // 驗證彈珠數量（若為負數、0 或超過持有上限，會拋出 std::out_of_range）
    player.setPendingBalls(balls);

    const int hpBeforeHit = enemy.getHealth();
    executeAttack(player, enemy);

    if (!enemy.isAlive()) {
        const bool exactShot = (balls == hpBeforeHit);
        onEnemyDefeated(enemy, exactShot);
    } else {
        std::cout << ">>> 彈珠猛烈撞擊！方塊已受損（血量比例下降），但尚未擊破！\n";
    }
    return true;
}

bool Game::handleUseItemFromList(Enemy& enemy) {
    displayItems();
    std::cout << "請輸入欲使用的道具編號 (1 ~ " << items.size() << "，輸入 0 返回)：";
    const int itemChoice = readIntInput();

    if (itemChoice == 0) {
        std::cout << "已取消使用道具。\n";
        return false;
    }
    if (itemChoice < 1 || itemChoice > static_cast<int>(items.size())) {
        throw std::out_of_range("道具編號超出範圍，請輸入有效編號！");
    }

    Item& selectedItem = *items[static_cast<std::size_t>(itemChoice - 1)];
    // 透過基底類別參考/指標多型呼叫不同衍生道具的專屬效果
    selectedItem.use(player, enemy);

    if (!enemy.isAlive()) {
        onEnemyDefeated(enemy, false);
    }
    return selectedItem.consumesTurn();
}

bool Game::handleUseItemByName(Enemy& enemy) {
    displayItems();
    std::cout << "請輸入道具完整名稱（例如「dx 秒殺」或「彈珠補充包」，空白取消）：";
    const std::string itemName = readLineTrimmed();

    if (itemName.empty()) {
        std::cout << "已取消依名稱搜尋道具。\n";
        return false;
    }

    // 呼叫樣板函式 findItemIndexByName 搜尋道具索引
    const int foundIndex = findItemIndexByName(items, itemName);
    if (foundIndex < 0) {
        throw std::invalid_argument("找不到名稱為「" + itemName + "」的道具！");
    }

    Item& selectedItem = *items[static_cast<std::size_t>(foundIndex)];
    selectedItem.use(player, enemy);

    if (!enemy.isAlive()) {
        onEnemyDefeated(enemy, false);
    }
    return selectedItem.consumesTurn();
}

void Game::onEnemyDefeated(const Enemy& enemy, bool exactShot) {
    std::cout << "\n*** 擊破成功！微積分方塊「" << enemy.getName() << "」已碎裂消除！ ***\n";
    std::cout << "    [解答揭曉] 算式真實結果（原始血量）為：" << enemy.getMaxHealth() << "\n";
    std::cout << "    [數學解析] " << enemy.getExplanation() << "\n";

    int earnedExp = enemy.getExpReward();
    if (exactShot) {
        constexpr int precisionBonus = 20;
        earnedExp += precisionBonus;
        std::cout << "    ★ 精準心算一擊命中！額外獲得 +" << precisionBonus << " EXP！\n";
    }

    // 使用重載的 operator+= 處理玩家經驗值累積與自動升級
    player += earnedExp;
}

bool Game::handleDangerLine(Enemy& enemy) {
    executeAttack(enemy, player);

    while (true) {
        std::cout << "\n==============================================================\n";
        std::cout << "你已陣亡！是否要「死掉看廣告復活」？\n";
        std::cout << "（觀看模擬廣告後可立即滿血復活，並直接清除這個壓線方塊）\n";
        std::cout << "請選擇 [y] 看廣告復活 / [n] 放棄挑戰：";

        try {
            const std::string reply = readLineTrimmed();
            if (reply == "y" || reply == "Y") {
                Item::playAdCountdown(
                    "《CalculusBallz 復活急救站》—— 觀看 3 秒廣告滿血復活並粉碎壓線方塊！", 3);
                player.revive();
                ++reviveCount;
                enemy.takeDamage(enemy.getHealth());

                std::cout << "\n>>> 復活成功！[" << player.getName()
                          << "] 已恢復至滿血，壓線方塊「" << enemy.getName()
                          << "」已被強制清除！\n";
                std::cout << "    [解答揭曉] 該題真實答案為：" << enemy.getMaxHealth() << "\n";
                std::cout << "    [數學解析] " << enemy.getExplanation() << "\n";
                return true;
            }
            if (reply == "n" || reply == "N") {
                std::cout << "\n>>> 你選擇放棄復活，接受本次挑戰失敗。\n";
                std::cout << "    [解答揭曉] 該題真實答案為：" << enemy.getMaxHealth() << "\n";
                std::cout << "    [數學解析] " << enemy.getExplanation() << "\n";
                return false;
            }
            throw std::invalid_argument("請輸入 y 或 n 做出選擇！");
        } catch (const std::invalid_argument& e) {
            std::cout << "[輸入錯誤] " << e.what() << "\n";
        } catch (const std::runtime_error& e) {
            std::cout << "[系統訊息] " << e.what() << "\n";
            return false;
        }
    }
}

void Game::displaySummary() const {
    std::cout << "\n==============================================================\n";
    if (victory) {
        std::cout << "          恭喜通關！你已稱霸 CalculusBallz 微積分試煉！        \n";
    } else {
        std::cout << "                挑戰結束！再接再厲，微積分永不止息！            \n";
    }
    std::cout << "==============================================================\n";
    std::cout << "  玩家名稱   ：" << player.getName() << "\n";
    std::cout << "  最終等級   ：Lv." << player.getLevel()
              << "（剩餘經驗值：" << player.getExperience() << "/"
              << player.getExpToNextLevel() << "）\n";
    std::cout << "  最終彈珠數 ：" << player.getMaxBalls() << " 顆\n";
    std::cout << "  擊破方塊數 ：" << defeatedBlocks << " / " << enemies.size() << "\n";
    std::cout << "  總消耗回合 ：" << turnCount << " 回合\n";
    std::cout << "  看廣告復活 ：" << reviveCount << " 次\n";
    std::cout << "  挑戰結果   ：" << (victory ? "通關勝利" : "挑戰失敗") << "\n";
    std::cout << "==============================================================\n";
}

// ==================== 主遊戲迴圈 ====================

void Game::run() {
    displayBanner();
    displayHistory();
    initLevel();

    while (!gameOver && currentEnemyIndex < enemies.size()) {
        Enemy& currentEnemy = enemies[currentEnemyIndex];
        displayTurnStatus(currentEnemy);

        // 主遊戲迴圈例外處理區塊：確保任何非法輸入或道具耗盡皆不致崩潰
        try {
            std::cout << "\n請選擇本回合行動：\n"
                      << "  [1] 發射彈珠攻擊\n"
                      << "  [2] 使用特殊道具（清單選擇）\n"
                      << "  [3] 依名稱搜尋並使用道具\n"
                      << "  [4] 放棄挑戰並結算\n"
                      << "請輸入選項 (1-4)：";

            const int choice = readIntInput();
            bool turnConsumed = false;

            if (choice == 1) {
                turnConsumed = handleShoot(currentEnemy);
            } else if (choice == 2) {
                turnConsumed = handleUseItemFromList(currentEnemy);
            } else if (choice == 3) {
                turnConsumed = handleUseItemByName(currentEnemy);
            } else if (choice == 4) {
                std::cout << "\n你選擇放棄本次挑戰，即將進入結算...\n";
                victory = false;
                gameOver = true;
                break;
            } else {
                throw std::out_of_range("無效的選項編號，請輸入 1 到 4 之間的整數！");
            }

            if (turnConsumed) {
                ++turnCount;
            }

            // 檢查目前方塊是否已被擊碎（彈珠擊破或 dx 秒殺）
            if (!currentEnemy.isAlive()) {
                ++defeatedBlocks;
                ++currentEnemyIndex;
                if (currentEnemyIndex >= enemies.size()) {
                    victory = true;
                    gameOver = true;
                }
                continue;
            }

            // 若本回合消耗了行動且方塊仍存活，方塊向下推進一格
            if (turnConsumed) {
                currentEnemy.advance();
                std::cout << "\n[警戒推進] 方塊未被擊破，向下逼近了 1 格！"
                          << "（距離底部警戒線剩餘 "
                          << currentEnemy.getDistanceToLine() << " 格）\n";

                if (currentEnemy.hasReachedDangerLine()) {
                    if (handleDangerLine(currentEnemy)) {
                        ++defeatedBlocks;
                        ++currentEnemyIndex;
                        if (currentEnemyIndex >= enemies.size()) {
                            victory = true;
                            gameOver = true;
                        }
                    } else {
                        victory = false;
                        gameOver = true;
                    }
                }
            }
        } catch (const std::invalid_argument& e) {
            std::cout << "\n[輸入例外] " << e.what() << "\n";
        } catch (const std::out_of_range& e) {
            std::cout << "\n[數值範圍例外] " << e.what() << "\n";
        } catch (const std::runtime_error& e) {
            std::cout << "\n[執行例外] " << e.what() << "\n";
            if (std::cin.eof()) {
                victory = false;
                gameOver = true;
            }
        } catch (const std::exception& e) {
            std::cout << "\n[未預期例外] " << e.what() << "\n";
        }
    }

    displaySummary();
    saveRecord();
}
