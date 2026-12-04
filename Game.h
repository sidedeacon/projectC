#pragma once
#include <string>
#include <vector>
#include "Customer.h"
#include "Console.h"

struct Batch {
    int qty;
    int expireDay;
    int unitCost;
};

struct Product {
    std::string name;
    std::string category;
    int price;
    int cost;
    int shelfLife;
    std::string desc;
    std::vector<Batch> batches;
    int soldTotal = 0;
};

enum Event {
    EVENT_NORMAL,
    EVENT_DUBAI_TREND,
    EVENT_SEASON,
    EVENT_HEATWAVE,
    EVENT_SUGAR_UP,
    EVENT_DELIVERY_STRIKE,
    EVENT_INSPECTION,
    EVENT_INFLUENCER,
    EVENT_RAIN,
    EVENT_COUNT
};

enum Panel {
    PANEL_HOME,
    PANEL_PRODUCTS,
    PANEL_DETAIL,
    PANEL_DISCOUNT,
    PANEL_NEWS,
    PANEL_INFO,
    PANEL_CHAT,
    PANEL_RESULT,
    PANEL_SETTLE,
    PANEL_ENDING
};

enum Phase {
    PHASE_PREP,
    PHASE_OPEN,
    PHASE_RESULT,
    PHASE_SETTLE,
    PHASE_ENDING
};

enum ChatState {
    CS_ARRIVING,
    CS_WAITING,
    CS_REACTING,
    CS_ASKING,
    CS_DECIDING,
    CS_DONE
};

struct ChatMsg {
    int who;
    std::string text;
};

struct Chat {
    int day = 0;
    std::string name;
    int type = 0;
    int product = 0;
    int qty = 1;
    int favor = 50;

    std::vector<int> inquiryOrder;
    int round = 0;

    ChatState state = CS_ARRIVING;
    unsigned long long stateUntil = 0;
    unsigned long long waitStart = 0;
    unsigned long long lastDecay = 0;
    int pendingReply = -1;

    int pricePercent = 100;
    int giftCost = 0;

    std::vector<ChatMsg> msgs;
    int unread = 0;

    bool bought = false;
    bool left = false;
    int soldQty = 0;
    int revenue = 0;
    int stars = 0;
    std::string review;
};

struct Review {
    int day;
    std::string name;
    std::string product;
    int stars;
    std::string text;
};

struct NewsItem {
    int day;
    std::string title;
    std::string body;
    std::string effect;
};

enum ButtonId {
    BTN_HOME = 1,
    BTN_TAB_PRODUCTS,
    BTN_TAB_DISCOUNT,
    BTN_TAB_NEWS,
    BTN_TAB_INFO,
    BTN_CHAT_ICON,
    BTN_MAIN = 10,
    BTN_QUIT,
    BTN_BACK,
    BTN_CARD = 100,
    BTN_DETAIL_BUY = 200,
    BTN_DISCOUNT = 300,
    BTN_UPGRADE = 400,
    BTN_REPLY = 500,
    BTN_CHAT = 1000
};

std::string won(int value);
std::string signedWon(int value);
std::string starText(int stars);
std::string clockText(int minutes);

class Game
{
private:
    static const int MAX_DAY = 30;
    static const int START_MONEY = 150000;
    static const int DAILY_COST = 30000;
    static const int MAX_STOCK = 40;
    static const int OPEN_MIN = 9 * 60;
    static const int CLOSE_MIN = 21 * 60;
    static const int BUY_FAVOR = 40;

    int day = 1;
    int money = START_MONEY;
    int discountRate = 0;

    bool premiumPack = false;
    bool fastAlert = false;
    bool coldStorage = false;
    bool adToday = false;

    Event todayEvent = EVENT_NORMAL;
    bool inspectionPass = false;
    int todayRevenue = 0;
    int todayStockCost = 0;
    int todayGiftCost = 0;
    int todayFine = 0;
    int todayWasteQty = 0;
    int todayWasteCost = 0;
    int lastProfit = 0;

    int totalCustomers = 0;
    int totalBought = 0;
    int totalLeft = 0;
    int bestRevenue = 0;
    int totalWasteCost = 0;

    bool gameOver = false;
    std::string endReason;

    std::vector<Product> products;
    std::vector<CustomerType> customerTypes;
    std::vector<std::string> nicknames;
    std::vector<Review> reviews;
    std::vector<NewsItem> news;
    bool newsUnread = false;

    std::vector<Chat> chats;
    int selectedChat = -1;
    int listScroll = 0;
    int convScroll = 0;
    unsigned long long openStartMs = 0;
    unsigned long long nextArrivalMs = 0;
    double passedMin = 0;
    unsigned long long lastClockMs = 0;
    unsigned long long nextSpeedMs = 0;
    int minPerRealMin = 60;
    bool closingTime = false;

    Console con;
    Phase phase = PHASE_PREP;
    Panel panel = PANEL_HOME;
    int selectedProduct = 0;
    bool running = true;
    bool escPressed = false;
    std::string toast;
    int toastColor = C_TEXT;

    int cx = 0, cy = 0, cw = 0, ch = 0;
    int listX = 0, listY = 0, listW = 0, listH = 0;

    void render();
    void drawHeader();
    void drawNav();
    void drawBottomBar();
    void drawHome();
    void drawProducts();
    void drawDetail();
    void drawDiscount();
    void drawNews();
    void drawInfo();
    void drawChat();
    void drawChatList(int x, int y, int w, int h);
    void drawConversation(int x, int y, int w, int h);
    void drawResult();
    void drawSettle();
    void drawEnding();
    void drawGauge(int x, int y, int w, int value);

    void handleInput(const InputEvent& e);
    void onButton(int id);
    void update();

    void startDay();
    void rollEvent();
    void openShop();
    void spawnCustomer();
    void buyStock(int product, int amount);
    void setDiscount(int rate);
    void upgradeShop(int choice);
    void reply(int chatIdx, int replyIdx);
    void advanceChat(int idx, unsigned long long now);
    void customerLeaves(int idx);
    void finishChat(int idx);
    void showResult();
    void closeDay();
    void nextDay();
    void openChat(int idx);

    int stockOf(int p) const;
    int nearestExpire(int p) const;
    int totalStock() const;
    int wholesalePrice(int p) const;
    int salePrice(int p) const;
    int maxBuyable(int p) const;
    void consumeStock(int p, int qty);
    int pickProduct();
    int clockMin() const;
    double rating() const;
    int activeChats() const;
    int waitingChats() const;
    int unreadTotal() const;
    std::string fillText(const std::string& text, const Chat& c) const;
    const Inquiry& currentInquiry(const Chat& c) const;
    void pushMsg(int chatIdx, int who, const std::string& text);
    void say(const std::string& msg, int color);

public:
    Game();
    void start();
};
