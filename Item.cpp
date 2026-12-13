#include "Item.h"

#include <stdexcept>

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

const std::string& Item::getLastUseMessage() const {
    return lastUseMessage;
}

// ==================== DxItem 實作 ====================

DxItem::DxItem(int initialBullets)
    : Item("dx 微分子彈",
           "看廣告補充 1 顆 dx 子彈，裝填後下次射擊一次全部發射，命中方塊直接秒殺",
           initialBullets) {}

void DxItem::addBullet(int count) {
    if (count > 0) {
        quantity += count;
    }
}

int DxItem::consumeAllBullets() {
    int count = quantity;
    quantity = 0;
    return count;
}

bool DxItem::requiresAd() const {
    return true;
}

bool DxItem::consumesTurn() const {
    return false;
}

void DxItem::use(Player& player, Enemy& target) {
    if (!target.isAlive()) {
        return;
    }
    target.takeDamage(target.getHealth());
    lastUseMessage = player.getName() + " 的 dx 微分子彈命中！d/dx(C)=0 秒殺方塊！";
}

// ==================== BallPackItem 實作 ====================

BallPackItem::BallPackItem(int quantity, int bonusBalls)
    : Item("彈珠補充包",
           "持有彈珠上限 +" + std::to_string(bonusBalls) + " 顆（不耗回合）",
           quantity),
      bonusBalls(bonusBalls > 0 ? bonusBalls : 3) {}

int BallPackItem::getBonusBalls() const {
    return bonusBalls;
}

bool BallPackItem::requiresAd() const {
    return false;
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
    lastUseMessage = "開啟「彈珠補充包」成功！彈珠上限 +" + std::to_string(bonusBalls) +
                     "（目前 " + std::to_string(player.getMaxBalls()) + " 顆）";
}
