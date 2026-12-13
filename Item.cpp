#include "Item.h"

#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <chrono>
#include <thread>
#endif

namespace {
void sleepOneSecond() {
#ifdef _WIN32
    Sleep(1000);
#else
    std::this_thread::sleep_for(std::chrono::seconds(1));
#endif
}
} // namespace

// ==================== Item 實作 ====================

Item::Item(const std::string& name, const std::string& description, int quantity)
    : name(name), description(description), quantity(quantity > 0 ? quantity : 0) {}

const std::string& Item::getName() const {
    return name;
}

const std::string& Item::getDescription() const {
    return description;
}

int Item::getQuantity() const {
    return quantity;
}

bool Item::isDepleted() const {
    return quantity <= 0;
}

void Item::playAdCountdown(const std::string& adTitle, int seconds) {
    if (seconds < 1) {
        seconds = 1;
    }
    std::cout << "\n================= [ 廣告播放中 ] =================\n";
    std::cout << "  贊助內容：" << adTitle << "\n";
    for (int remaining = seconds; remaining > 0; --remaining) {
        std::cout << "  廣告倒數中... 剩餘 " << remaining << " 秒" << std::flush;
        sleepOneSecond();
        std::cout << "\n";
    }
    std::cout << "  廣告觀看完畢！已解鎖獎勵效果！\n";
    std::cout << "==================================================\n";
}

// ==================== DxItem 實作 ====================

DxItem::DxItem(int quantity)
    : Item("dx 秒殺",
           "看廣告施展 d/dx(常數)=0 奧義，直接將目前方塊血量歸零秒殺（消耗回合）",
           quantity) {}

bool DxItem::consumesTurn() const {
    return true;
}

void DxItem::use(Player& player, Enemy& target) {
    if (isDepleted()) {
        throw std::runtime_error("道具「" + name + "」已耗盡，無法繼續使用！");
    }
    if (!target.isAlive()) {
        throw std::runtime_error("目前目標方塊已被擊破，無須使用「" + name + "」。");
    }

    Item::playAdCountdown("《微積分必勝補習班》—— 三秒鐘讓你把常數全部微分歸零！", 3);
    --quantity;

    std::cout << "\n>>> [" << player.getName() << "] 啟動禁術「dx 秒殺」！\n";
    std::cout << ">>> 根據微積分基本法則：d/dx(C) = 0，目標方塊的常數血量瞬間微分歸零！\n";
    target.takeDamage(target.getHealth());
}

// ==================== BallPackItem 實作 ====================

BallPackItem::BallPackItem(int quantity, int bonusBalls)
    : Item("彈珠補充包",
           "立即增加持有彈珠上限 +" + std::to_string(bonusBalls) + " 顆（不消耗當前回合）",
           quantity),
      bonusBalls(bonusBalls > 0 ? bonusBalls : 25) {}

int BallPackItem::getBonusBalls() const {
    return bonusBalls;
}

bool BallPackItem::consumesTurn() const {
    return false;
}

void BallPackItem::use(Player& player, Enemy& /*target*/) {
    if (isDepleted()) {
        throw std::runtime_error("道具「" + name + "」已耗盡，無法繼續使用！");
    }

    --quantity;
    player.addBallCapacity(bonusBalls);
    std::cout << "\n>>> [" << player.getName() << "] 開啟了「" << name << "」！\n";
    std::cout << ">>> 持有彈珠上限立即 +" << bonusBalls
              << " 顆（目前上限：" << player.getMaxBalls()
              << " 顆），且未消耗本回合行動！\n";
}
