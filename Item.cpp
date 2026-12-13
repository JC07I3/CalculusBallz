#include "Item.h"

// ==================== Item 實作 ====================

Item::Item(const std::string& name, int quantity)
    : name(name), quantity(quantity > 0 ? quantity : 0) {}

const std::string& Item::getName() const {
    return name;
}

int Item::getQuantity() const {
    return quantity;
}

bool Item::isDepleted() const {
    return quantity <= 0;
}

// ==================== DxItem 實作 ====================

DxItem::DxItem(int initialBullets)
    : Item("dx 微分子彈", initialBullets),
      lastOutcome(DerivativeOutcome::NO_EFFECT) {}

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

DerivativeOutcome DxItem::getLastOutcome() const {
    return lastOutcome;
}

void DxItem::use(Player& /*player*/, Enemy& target) {
    if (!target.isAlive()) {
        return;
    }
    lastOutcome = target.applyDerivative();
}
