#ifndef ITEM_H
#define ITEM_H

#include "Character.h"

#include <string>

// 物品抽象基礎類別：代表可儲存並透過多型呼叫使用的道具
class Item {
protected:
    std::string name;
    int quantity;

public:
    Item(const std::string& name, int quantity);
    virtual ~Item() = default;

    const std::string& getName() const;
    int getQuantity() const;
    virtual bool isDepleted() const;

    // 純虛擬函式：供衍生道具實作專屬效果（展現多型）
    virtual void use(Player& player, Enemy& target) = 0;
};

// 「dx 微分子彈」：看廣告補充庫存，命中方塊時對該方塊進行真實微分 d/dx
class DxItem : public Item {
private:
    DerivativeOutcome lastOutcome;

public:
    explicit DxItem(int initialBullets = 0);

    void addBullet(int count = 1);
    int consumeAllBullets();
    DerivativeOutcome getLastOutcome() const;

    void use(Player& player, Enemy& target) override;
};

#endif // ITEM_H
