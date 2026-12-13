#include "Game.h"

#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 設定 Windows 主控台輸出入編碼為 UTF-8，以正確顯示中文與微積分符號（∫、∑、∞）
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout << "歡迎來到 CalculusBallz（微積分彈珠打磚塊）！\n";
    std::cout << "請輸入你的玩家名稱：";

    std::string playerName;
    if (!std::getline(std::cin, playerName) || playerName.empty()) {
        playerName = "微積分挑戰者";
    }

    Game game(playerName);
    game.run();

    return 0;
}
