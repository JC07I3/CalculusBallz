#ifndef ITEM_H
#define ITEM_H

#include "Character.h"

#include <string>

// 物品抽象基礎類別：代表可儲存並透過多型呼叫使用的道具
class Item {
protected:
    std::string name;
    std::string description;
    int quantity;
    std::string lastUseMessage;

public:
    Item(const std::string& name, const std::string& description, int quantity);
    virtual ~Item() = default;

    const std::string& getName() const;
    const std::string& getDescription() const;
    int getQuantity() const;
    virtual bool isDepleted() const;
    const std::string& getLastUseMessage() const;

    // 判斷使用此道具是否需要播放看廣告動畫、以及是否消耗當前回合
    virtual bool requiresAd() const = 0;
    virtual bool consumesTurn() const = 0;

    // 純虛擬函式：供衍生道具實作專屬效果（展現多型）
    virtual void use(Player& player, Enemy& target) = 0;
};

// 「dx 微分子彈」：看廣告可補充 +1 顆微分子彈；發射時一次射出全部庫存，命中方塊直接秒殺
class DxItem : public Item {
public:
    explicit DxItem(int initialBullets = 0);

    void addBullet(int count = 1);
    int consumeAllBullets();

    bool requiresAd() const override;
    bool consumesTurn() const override;
    void use(Player& player, Enemy& target) override;
};

// 「彈珠補充包」：立即增加玩家持有彈珠上限，且不消耗當前回合
class BallPackItem : public Item {
private:
    int bonusBalls;

public:
    explicit BallPackItem(int quantity = 2, int bonusBalls = 3);

    int getBonusBalls() const;
    bool requiresAd() const override;
    bool consumesTurn() const override;
    void use(Player& player, Enemy& target) override;
};

#endif // ITEM_H
