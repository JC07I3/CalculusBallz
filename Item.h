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

public:
    Item(const std::string& name, const std::string& description, int quantity);
    virtual ~Item() = default;

    const std::string& getName() const;
    const std::string& getDescription() const;
    int getQuantity() const;
    bool isDepleted() const;

    // 判斷使用此道具是否會消耗當前回合
    virtual bool consumesTurn() const = 0;

    // 純虛擬函式：供衍生道具實作專屬效果（展現多型）
    virtual void use(Player& player, Enemy& target) = 0;

    // 共用輔助函式：純文字模擬播放廣告倒數
    static void playAdCountdown(const std::string& adTitle, int seconds = 3);
};

// 「dx 秒殺（看廣告使用）」：對應常數微分為 0 的概念，看廣告後直接秒殺當前目標方塊
class DxItem : public Item {
public:
    explicit DxItem(int quantity = 1);

    bool consumesTurn() const override;
    void use(Player& player, Enemy& target) override;
};

// 「彈珠補充包」：立即增加玩家持有彈珠上限，且不消耗當前回合
class BallPackItem : public Item {
private:
    int bonusBalls;

public:
    explicit BallPackItem(int quantity = 2, int bonusBalls = 25);

    int getBonusBalls() const;
    bool consumesTurn() const override;
    void use(Player& player, Enemy& target) override;
};

#endif // ITEM_H
