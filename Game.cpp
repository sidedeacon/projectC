#include "Game.h"
#include <cstdlib>
#include <ctime>
using namespace std;

string won(int value) {
    bool neg = value < 0;
    if (neg) value = -value;
    string digits = to_string(value);
    string out;
    int count = 0;
    for (int i = (int)digits.size() - 1; i >= 0; i--) {
        out.insert(out.begin(), digits[i]);
        if (++count % 3 == 0 && i > 0) out.insert(out.begin(), ',');
    }
    return (neg ? "-" : "") + out + "원";
}

string signedWon(int value) {
    return (value >= 0 ? "+" : "") + won(value);
}

string starText(int stars) {
    string s;
    for (int i = 0; i < 5; i++) s += (i < stars ? "★" : "☆");
    return s;
}

string clockText(int minutes) {
    int h = minutes / 60, m = minutes % 60;
    return (h < 10 ? "0" : "") + to_string(h) + ":" + (m < 10 ? "0" : "") + to_string(m);
}

static void replaceAll(string& s, const string& from, const string& to) {
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
}

static bool hasBatchim(const string& s) {
    wstring w = toWide(s);
    if (w.empty()) return false;
    wchar_t last = w[w.size() - 1];
    if (last < 0xAC00 || last > 0xD7A3) return false;
    return (last - 0xAC00) % 28 != 0;
}

static int clampInt(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

Game::Game() {
    products.push_back({ "수제 초콜릿", "초콜릿", 4500, 2000, 10, "카카오 버터를 듬뿍 넣은 수제 초콜릿" });
    products.push_back({ "쿠키세트", "쿠키", 12000, 5500, 7, "버터쿠키 6종 선물 세트" });
    products.push_back({ "수제청", "음료", 15000, 6500, 14, "레몬, 자몽, 청귤 수제청 (500ml)" });
    products.push_back({ "초코사탕 선물세트", "선물", 25000, 12000, 10, "초콜릿 + 사탕 묶음 선물세트" });
    products.push_back({ "수제 사탕", "사탕", 3000, 1200, 20, "알록달록 과일맛 수제 사탕" });
    products.push_back({ "탕후루", "과일", 4000, 1500, 1, "주문 당일 만드는 바삭한 탕후루 (당일 판매)" });
    products.push_back({ "두바이쫀득쿠키", "쿠키", 6500, 3000, 3, "피스타치오 크림과 카다이프가 든 쫀득 쿠키" });
    products.push_back({ "요거트모찌 딸기", "모찌", 3800, 1600, 2, "생딸기를 넣은 요거트 크림 모찌" });
    products.push_back({ "요거트모찌 바나나", "모찌", 3800, 1600, 2, "바나나 요거트 크림 모찌" });
    products.push_back({ "요거트모찌 블루베리", "모찌", 3800, 1600, 2, "블루베리 요거트 크림 모찌" });
    products.push_back({ "요거트모찌 파인애플", "모찌", 3800, 1600, 2, "파인애플 요거트 크림 모찌" });
    products.push_back({ "요거트모찌 무화과", "모찌", 4500, 2000, 2, "무화과 요거트 크림 모찌 (프리미엄)" });

    products[0].batches.push_back({ 6, products[0].shelfLife, products[0].cost });
    products[1].batches.push_back({ 2, products[1].shelfLife, products[1].cost });
    products[4].batches.push_back({ 6, products[4].shelfLife, products[4].cost });

    customerTypes = createCustomerTypes();
    nicknames = createNicknames();

    reviews.push_back({ 0, "동네주민", "수제 초콜릿", 5, "오픈 기념으로 샀는데 맛있어요!" });
    reviews.push_back({ 0, "첫손님", "쿠키세트", 4, "포장이 예뻐요." });
    reviews.push_back({ 0, "아이엄마", "수제 사탕", 4, "아이들이 좋아해요." });
}

int Game::stockOf(int p) const {
    int total = 0;
    for (const Batch& b : products[p].batches) total += b.qty;
    return total;
}

int Game::totalStock() const {
    int total = 0;
    for (int i = 0; i < (int)products.size(); i++) total += stockOf(i);
    return total;
}

int Game::nearestExpire(int p) const {
    int best = -1;
    for (const Batch& b : products[p].batches)
        if (b.qty > 0 && (best < 0 || b.expireDay < best)) best = b.expireDay;
    return best;
}

int Game::wholesalePrice(int p) const {
    int c = products[p].cost;
    if (todayEvent == EVENT_SUGAR_UP) c = c * 3 / 2;
    return c;
}

int Game::salePrice(int p) const {
    return products[p].price * (100 - discountRate) / 100;
}

int Game::maxBuyable(int p) const {
    int canAfford = money / wholesalePrice(p);
    int space = MAX_STOCK - stockOf(p);
    int m = canAfford < space ? canAfford : space;
    return m < 0 ? 0 : m;
}

void Game::consumeStock(int p, int qty) {
    vector<Batch>& bs = products[p].batches;
    for (int i = 0; i < (int)bs.size(); i++) {
        for (int j = 0; j < (int)bs.size() - 1 - i; j++) {
            if (bs[j].expireDay > bs[j + 1].expireDay) {
                Batch temp = bs[j];
                bs[j] = bs[j + 1];
                bs[j + 1] = temp;
            }
        }
    }
    for (int i = 0; i < (int)bs.size(); i++) {
        int take = qty;
        if (bs[i].qty < take) take = bs[i].qty;
        bs[i].qty -= take;
        qty -= take;
        if (qty == 0) break;
    }
    vector<Batch> left;
    for (int i = 0; i < (int)bs.size(); i++) {
        if (bs[i].qty > 0) left.push_back(bs[i]);
    }
    bs = left;
}

int Game::pickProduct() {
    vector<int> w(products.size(), 10);
    for (int i = 7; i <= 11; i++) w[i] = 5;
    w[6] = 12;

    switch (todayEvent) {
    case EVENT_DUBAI_TREND: w[6] *= 4; break;
    case EVENT_SEASON:      w[0] *= 3; w[3] *= 3; w[4] *= 3; break;
    case EVENT_HEATWAVE:
        w[5] = w[5] * 5 / 2;
        for (int i = 7; i <= 11; i++) w[i] = w[i] * 5 / 2;
        w[0] /= 2;
        break;
    default: break;
    }

    int total = 0;
    for (int x : w) total += x;
    int r = rand() % total;
    for (int i = 0; i < (int)w.size(); i++) {
        if (r < w[i]) return i;
        r -= w[i];
    }
    return 0;
}

int Game::clockMin() const {
    if (phase == PHASE_PREP) return OPEN_MIN - 30;
    if (phase != PHASE_OPEN) return CLOSE_MIN;
    int m = OPEN_MIN + (int)passedMin;
    return m > CLOSE_MIN ? CLOSE_MIN : m;
}

double Game::rating() const {
    if (reviews.empty()) return 0.0;
    int sum = 0;
    for (const Review& r : reviews) sum += r.stars;
    return (double)sum / reviews.size();
}

int Game::activeChats() const {
    int n = 0;
    for (const Chat& c : chats) if (c.day == day && c.state != CS_DONE) n++;
    return n;
}

int Game::waitingChats() const {
    int n = 0;
    for (const Chat& c : chats) if (c.day == day && c.state == CS_WAITING) n++;
    return n;
}

int Game::unreadTotal() const {
    int n = 0;
    for (const Chat& c : chats) n += c.unread;
    return n;
}

string Game::fillText(const string& text, const Chat& c) const {
    string s = text;
    string name = products[c.product].name;
    int life = products[c.product].shelfLife;
    if (coldStorage) life++;
    replaceAll(s, "{상품이}", name + (hasBatchim(name) ? "이" : "가"));
    replaceAll(s, "{상품}", name);
    replaceAll(s, "{수량}", to_string(c.qty));
    replaceAll(s, "{유통}", to_string(life));
    return s;
}

const Inquiry& Game::currentInquiry(const Chat& c) const {
    int r = c.round < (int)c.inquiryOrder.size() ? c.round : (int)c.inquiryOrder.size() - 1;
    return customerTypes[c.type].inquiries[c.inquiryOrder[r]];
}

void Game::pushMsg(int idx, int who, const string& text) {
    Chat& c = chats[idx];
    c.msgs.push_back({ who, text });
    if (who != 1 && !(panel == PANEL_CHAT && selectedChat == idx))
        c.unread++;
}

void Game::say(const string& msg, int color) {
    toast = msg;
    toastColor = color;
}

void Game::startDay() {
    todayRevenue = todayStockCost = todayGiftCost = todayFine = 0;
    todayWasteQty = todayWasteCost = 0;
    adToday = false;
    inspectionPass = false;
    closingTime = false;

    rollEvent();

    phase = PHASE_PREP;
    panel = PANEL_HOME;
    say("DAY " + to_string(day) + " 영업 준비! 뉴스와 재고를 확인하고 [영업 시작]을 누르세요.", C_BRAND);
}

void Game::rollEvent() {
    if (rand() % 100 < 40)
        todayEvent = EVENT_NORMAL;
    else
        todayEvent = (Event)(1 + rand() % (EVENT_COUNT - 1));

    NewsItem n;
    n.day = day;
    switch (todayEvent) {
    case EVENT_NORMAL:
        n.title = "오늘은 평범한 하루";
        n.body = "특별한 소식이 없습니다. 꾸준함이 최고의 전략! 오늘도 힘내세요, 사장님.";
        n.effect = "특별한 변수 없음";
        break;
    case EVENT_DUBAI_TREND:
        n.title = "두바이쫀득쿠키, SNS에서 또다시 대유행";
        n.body = "유명 연예인의 먹방 이후 두바이쫀득쿠키 검색량이 폭발했습니다. 품절 대란이 예상됩니다.";
        n.effect = "두바이쫀득쿠키 주문 4배";
        break;
    case EVENT_SEASON:
        n.title = "기념일 시즌 시작! 달콤한 선물 수요 폭발";
        n.body = "연인, 친구에게 마음을 전하는 시즌입니다. 초콜릿과 사탕, 선물세트를 찾는 고객이 크게 늘었습니다.";
        n.effect = "초콜릿 / 사탕 / 선물세트 주문 3배";
        break;
    case EVENT_HEATWAVE:
        n.title = "전국 폭염 주의보 발령";
        n.body = "낮 최고 35도. 시원한 요거트모찌와 탕후루를 찾는 사람이 늘고, 녹기 쉬운 초콜릿은 덜 팔릴 것 같습니다.";
        n.effect = "요거트모찌 / 탕후루 주문 2.5배, 초콜릿 주문 절반";
        break;
    case EVENT_SUGAR_UP:
        n.title = "국제 설탕 가격 급등";
        n.body = "원재료 값이 크게 올라 오늘 도매가가 1.5배로 뛰었습니다. 재고 구매는 신중하게!";
        n.effect = "오늘 도매가 1.5배";
        break;
    case EVENT_DELIVERY_STRIKE:
        n.title = "택배 노조 파업, 배송 지연 우려";
        n.body = "배송이 늦어질까 걱정하는 고객들이 예민해졌습니다. 오늘은 답장을 평소보다 빠르게 해 주세요.";
        n.effect = "기다리는 고객의 호감도가 1.5배 빨리 떨어짐";
        break;
    case EVENT_INSPECTION:
        n.title = "식품 위생 불시 점검";
        if (rand() % 100 < 60 + (int)((rating() - 4.0) * 20)) {
            inspectionPass = true;
            n.body = "구청에서 위생 점검을 나왔습니다. -> 점검 통과! '위생 우수 판매자' 배지를 받았습니다.";
            n.effect = "오늘 모든 고객 첫 호감도 +5";
        }
        else {
            todayFine = 20000;
            money -= todayFine;
            n.body = "구청에서 위생 점검을 나왔습니다. -> 포장 공간 관리 지적! 과태료 20,000원이 부과되었습니다.";
            n.effect = "과태료 -20,000원 (적용 완료)";
        }
        break;
    case EVENT_INFLUENCER:
        n.title = "구독자 100만 먹방 유튜버, 우리 마켓 언급!";
        n.body = "'숨은 간식 맛집'으로 소개되면서 방문자가 몰려들고 있습니다. 재고를 넉넉히 준비하세요!";
        n.effect = "고객 방문 크게 증가, 첫 호감도 +5";
        break;
    case EVENT_RAIN:
        n.title = "하루 종일 비 소식";
        n.body = "궂은 날씨에 쇼핑 앱을 여는 사람이 줄었습니다. 오늘은 조금 한가할 것 같습니다.";
        n.effect = "고객 방문 감소";
        break;
    default: break;
    }
    news.push_back(n);
    newsUnread = true;
}

void Game::openShop() {
    phase = PHASE_OPEN;
    openStartMs = Console::nowMs();
    nextArrivalMs = openStartMs + 2000;
    passedMin = 0;
    lastClockMs = openStartMs;
    nextSpeedMs = openStartMs + 60000;
    minPerRealMin = 60 + rand() % 21;
    closingTime = false;
    say("영업 시작! 고객 채팅이 오면 오른쪽 아래 [채팅] 아이콘을 클릭하세요.", C_GREEN);
}

void Game::spawnCustomer() {
    unsigned long long now = Console::nowMs();
    Chat c;
    c.day = day;
    c.name = nicknames[rand() % nicknames.size()];

    int weights[5] = { 30, 22, 16, 16, 16 };
    int r = rand() % 100;
    c.type = 0;
    for (int i = 0; i < 5; i++) {
        if (r < weights[i]) { c.type = i; break; }
        r -= weights[i];
    }
    const CustomerType& t = customerTypes[c.type];

    c.product = pickProduct();
    c.qty = t.minQty + rand() % (t.maxQty - t.minQty + 1);

    int favor = t.baseFavor + rand() % 11 - 5;
    if (premiumPack) favor += 8;
    if (inspectionPass || todayEvent == EVENT_INFLUENCER) favor += 5;
    favor += (c.type == 1 || c.type == 2) ? discountRate / 2 : discountRate / 5;
    c.favor = clampInt(favor, 10, 95);

    for (int i = 0; i < t.rounds && i < (int)t.inquiries.size(); i++) {
        int pick;
        bool used;
        do {
            pick = rand() % (int)t.inquiries.size();
            used = false;
            for (int j = 0; j < (int)c.inquiryOrder.size(); j++)
                if (c.inquiryOrder[j] == pick) used = true;
        } while (used);
        c.inquiryOrder.push_back(pick);
    }

    c.state = CS_ARRIVING;
    c.stateUntil = now + 1500 + rand() % 2000;
    c.msgs.push_back({ 2, "DAY " + to_string(day) + "  " + clockText(clockMin()) + "  새 문의가 도착했습니다" });

    chats.push_back(c);
    totalCustomers++;

    if (panel != PANEL_CHAT)
        say("새 고객 채팅! [" + c.name + "] 오른쪽 아래 [채팅] 아이콘을 클릭하세요.", C_BLUE);
}

void Game::reply(int idx, int r) {
    if (idx < 0 || idx >= (int)chats.size()) return;
    Chat& c = chats[idx];
    if (c.state != CS_WAITING) return;
    const Inquiry& q = currentInquiry(c);
    if (r < 0 || r >= (int)q.replies.size()) return;
    const Reply& rp = q.replies[r];

    pushMsg(idx, 1, fillText(rp.text, c));
    c.favor = clampInt(c.favor + rp.favor + rand() % 5 - 2, 0, 100);
    if (rp.pricePercent < c.pricePercent) c.pricePercent = rp.pricePercent;
    c.giftCost += rp.cost;
    c.qty += rp.qtyDelta;
    if (c.qty < 1) c.qty = 1;

    c.pendingReply = r;
    c.state = CS_REACTING;
    c.stateUntil = Console::nowMs() + 1000 + rand() % 1200;
    convScroll = 0;
}

void Game::advanceChat(int idx, unsigned long long now) {
    Chat& c = chats[idx];
    switch (c.state) {
    case CS_ARRIVING:
        if (now >= c.stateUntil) {
            pushMsg(idx, 0, fillText(customerTypes[c.type].greetings[rand() % customerTypes[c.type].greetings.size()], c));
            pushMsg(idx, 0, fillText(currentInquiry(c).question, c));
            c.state = CS_WAITING;
            c.waitStart = now;
            c.lastDecay = now + 3000;
        }
        break;

    case CS_WAITING: {
        int interval = 45000 / customerTypes[c.type].decayPercent;
        if (fastAlert) interval *= 2;
        if (todayEvent == EVENT_DELIVERY_STRIKE) interval = interval * 2 / 3;
        if (interval < 50) interval = 50;

        if (now >= c.lastDecay + interval) {
            int steps = (int)((now - c.lastDecay) / interval);
            c.favor -= steps;
            c.lastDecay += steps * interval;
            if (c.favor <= 0) {
                c.favor = 0;
                customerLeaves(idx);
            }
        }
        break;
    }

    case CS_REACTING:
        if (now >= c.stateUntil) {
            const Inquiry& q = currentInquiry(c);
            pushMsg(idx, 0, fillText(q.replies[c.pendingReply].reaction, c));
            c.round++;
            if (c.round < (int)c.inquiryOrder.size()) {
                c.state = CS_ASKING;
                c.stateUntil = now + 1200 + rand() % 1000;
            }
            else {
                c.state = CS_DECIDING;
                c.stateUntil = now + 1800 + rand() % 1500;
            }
        }
        break;

    case CS_ASKING:
        if (now >= c.stateUntil) {
            pushMsg(idx, 0, fillText(currentInquiry(c).question, c));
            c.state = CS_WAITING;
            c.waitStart = now;
            c.lastDecay = now + 3000;
        }
        break;

    case CS_DECIDING:
        if (now >= c.stateUntil) finishChat(idx);
        break;

    default: break;
    }
}

void Game::customerLeaves(int idx) {
    Chat& c = chats[idx];
    c.left = true;
    c.stars = 1;
    c.review = "문의했는데 답장이 너무 늦어요...";
    c.state = CS_DONE;
    reviews.push_back({ day, c.name, products[c.product].name, 1, c.review });
    totalLeft++;
    pushMsg(idx, 2, c.name + "님이 답장을 기다리다 대화방을 나갔습니다.");
    say(c.name + "님이 답장을 기다리다 떠났습니다... (별점 1점 리뷰)", C_RED);
}

void Game::finishChat(int idx) {
    Chat& c = chats[idx];
    Product& p = products[c.product];
    int avail = stockOf(c.product);
    c.state = CS_DONE;

    if (c.favor < BUY_FAVOR) {
        pushMsg(idx, 0, "음... 조금 더 생각해 볼게요. 다음에 올게요!");
        pushMsg(idx, 2, "구매하지 않고 나갔습니다. (만족도 " + to_string(c.favor) + ")");
        say(c.name + "님이 구매하지 않았습니다. 호감도가 낮았어요.", C_ORANGE);
        return;
    }

    if (avail == 0) {
        c.favor = clampInt(c.favor - 15, 0, 100);
        c.stars = 2;
        c.review = "사려고 했는데 품절이었어요.";
        reviews.push_back({ day, c.name, p.name, c.stars, c.review });
        pushMsg(idx, 0, "결제하려고 했는데 " + p.name + " 품절이네요... 아쉬워요.");
        pushMsg(idx, 2, "품절로 판매 실패! 재고를 미리 채워 두세요.");
        say(p.name + " 품절로 판매에 실패했습니다! (별점 2점)", C_RED);
        return;
    }

    int n = c.qty < avail ? c.qty : avail;
    if (n < c.qty)
        pushMsg(idx, 0, "재고가 " + to_string(n) + "개뿐이네요. 그거라도 살게요!");

    c.revenue = salePrice(c.product) * n * c.pricePercent / 100;
    money += c.revenue - c.giftCost;
    todayRevenue += c.revenue;
    todayGiftCost += c.giftCost;
    consumeStock(c.product, n);
    p.soldTotal += n;
    c.soldQty = n;
    c.bought = true;
    totalBought++;

    c.stars = c.favor >= 85 ? 5 : c.favor >= 70 ? 4 : c.favor >= 55 ? 3 : 2;
    c.review = fillText(pickReview(c.stars), c);
    reviews.push_back({ day, c.name, p.name, c.stars, c.review });

    pushMsg(idx, 2, "결제 완료!  " + p.name + " x" + to_string(n) + "  " + won(c.revenue));
    pushMsg(idx, 0, "[리뷰 " + starText(c.stars) + "] " + c.review);
    say(c.name + "님 구매 완료! " + signedWon(c.revenue) + "  " + starText(c.stars), C_GREEN);
}

void Game::update() {
    if (phase != PHASE_OPEN) return;
    unsigned long long now = Console::nowMs();

    if (!closingTime && clockMin() >= CLOSE_MIN) {
        closingTime = true;
        say("21:00 영업 종료 시간! 남은 상담만 마무리하면 판매 결과를 볼 수 있어요.", C_ORANGE);
    }

    passedMin += (now - lastClockMs) * minPerRealMin / 60000.0;
    lastClockMs = now;
    if (now >= nextSpeedMs) {
        minPerRealMin = 60 + rand() % 21;
        nextSpeedMs += 60000;
    }

    if (!closingTime && now >= nextArrivalMs) {
        spawnCustomer();
        double gap = 25000 + rand() % 15000;
        gap -= (rating() - 3.0) * 4000;
        gap -= discountRate * 300;
        if (todayEvent == EVENT_SEASON) gap *= 0.8;
        if (todayEvent == EVENT_INFLUENCER) gap *= 0.65;
        if (todayEvent == EVENT_RAIN) gap *= 1.3;
        if (adToday) gap *= 0.75;
        if (gap < 9000) gap = 9000;
        nextArrivalMs = now + (unsigned long long)gap;
    }

    for (int i = 0; i < (int)chats.size(); i++)
        if (chats[i].day == day && chats[i].state != CS_DONE)
            advanceChat(i, now);

    if (closingTime && activeChats() == 0 && toast.find("판매 결과") == string::npos)
        say("모든 상담이 끝났습니다. 왼쪽 아래 [판매 결과 보기]를 누르세요.", C_BRAND);
}

void Game::buyStock(int p, int amount) {
    if (phase != PHASE_PREP && phase != PHASE_OPEN) {
        say("지금은 재고를 살 수 없습니다.", C_RED);
        return;
    }
    int m = maxBuyable(p);
    if (amount > m) amount = m;
    if (amount <= 0) {
        say("자금이 부족하거나 창고가 가득 찼습니다! (상품별 최대 " + to_string(MAX_STOCK) + "개)", C_RED);
        return;
    }

    int expire = day + products[p].shelfLife - 1 + (coldStorage ? 1 : 0);
    int unit = wholesalePrice(p);
    bool merged = false;
    for (Batch& b : products[p].batches)
        if (b.expireDay == expire && b.unitCost == unit) { b.qty += amount; merged = true; break; }
    if (!merged) products[p].batches.push_back({ amount, expire, unit });

    int cost = amount * wholesalePrice(p);
    money -= cost;
    todayStockCost += cost;
    say(products[p].name + " " + to_string(amount) + "개 입고! (-" + won(cost) + ")  재고 "
        + to_string(stockOf(p)) + "개, DAY " + to_string(expire) + "까지 판매 가능", C_GREEN);
}

void Game::setDiscount(int rate) {
    if (phase != PHASE_PREP) {
        say("할인율은 영업 준비 시간에만 바꿀 수 있습니다.", C_RED);
        return;
    }
    discountRate = rate;
    say(rate == 0 ? "할인을 해제했습니다. 정가로 판매합니다."
        : to_string(rate) + "% 할인을 등록했습니다! 손님이 더 자주 찾아옵니다.", C_GREEN);
}

void Game::upgradeShop(int choice) {
    if (phase != PHASE_PREP && phase != PHASE_OPEN) {
        say("지금은 업그레이드할 수 없습니다.", C_RED);
        return;
    }
    static const int COST[4] = { 50000, 40000, 60000, 20000 };
    bool owned[4] = { premiumPack, fastAlert, coldStorage, adToday };
    if (owned[choice]) {
        say(choice == 3 ? "SNS 광고는 하루에 한 번만 할 수 있습니다." : "이미 구매한 업그레이드입니다.", C_RED);
        return;
    }
    if (money < COST[choice]) {
        say("자금이 부족합니다!", C_RED);
        return;
    }
    money -= COST[choice];
    switch (choice) {
    case 0: premiumPack = true; say("고급 포장 패키지 도입! 모든 고객의 첫 호감도 +8", C_GREEN); break;
    case 1: fastAlert = true;   say("빠른 응대 알림 설치! 호감도가 절반 속도로 떨어집니다.", C_GREEN); break;
    case 2: coldStorage = true; say("냉장 설비 교체! 앞으로 입고되는 상품의 유통기한 +1일", C_GREEN); break;
    case 3: adToday = true;     say("SNS 광고 집행! 오늘 하루 손님이 더 많이 찾아옵니다.", C_GREEN); break;
    }
}

void Game::showResult() {
    phase = PHASE_RESULT;
    panel = PANEL_RESULT;
    listScroll = 0;
    say("오늘의 판매 결과입니다. 확인했으면 [하루 마감]을 누르세요.", C_BRAND);
}

void Game::closeDay() {
    money -= DAILY_COST;

    for (int i = 0; i < (int)products.size(); i++) {
        vector<Batch> keep;
        for (int j = 0; j < (int)products[i].batches.size(); j++) {
            Batch b = products[i].batches[j];
            if (b.expireDay <= day) {
                todayWasteQty += b.qty;
                todayWasteCost += b.qty * b.unitCost;
            }
            else {
                keep.push_back(b);
            }
        }
        products[i].batches = keep;
    }
    totalWasteCost += todayWasteCost;

    lastProfit = todayRevenue - todayStockCost - todayGiftCost - todayFine - DAILY_COST;
    if (todayRevenue > bestRevenue) bestRevenue = todayRevenue;

    if (money < 0) {
        endReason = "자금이 바닥났습니다... 마켓이 파산했습니다.";
        gameOver = true;
    }
    else if (reviews.size() >= 10 && rating() < 2.0) {
        endReason = "별점이 2점 아래로 떨어져 플랫폼에서 판매가 정지되었습니다...";
        gameOver = true;
    }
    else if (day >= MAX_DAY) {
        gameOver = true;
    }

    phase = PHASE_SETTLE;
    panel = PANEL_SETTLE;
    say("하루 마감! 수익을 정산했습니다.", C_BRAND);
}

void Game::nextDay() {
    if (gameOver) {
        phase = PHASE_ENDING;
        panel = PANEL_ENDING;
        say("게임이 끝났습니다. 수고하셨습니다, 사장님!", C_BRAND);
        return;
    }
    day++;
    startDay();
}

void Game::openChat(int idx) {
    if (idx < 0 || idx >= (int)chats.size()) return;
    selectedChat = idx;
    chats[idx].unread = 0;
    panel = PANEL_CHAT;
    convScroll = 0;
}

void Game::handleInput(const InputEvent& e) {
    if (e.type == InputEvent::MOVE) return;

    if (e.type == InputEvent::WHEEL) {
        bool inList = e.x >= listX && e.x < listX + listW && e.y >= listY && e.y < listY + listH;
        if (panel == PANEL_CHAT && !inList) {
            convScroll += e.wheel * 2;
            if (convScroll < 0) convScroll = 0;
        }
        else {
            listScroll -= e.wheel;
            if (listScroll < 0) listScroll = 0;
        }
        return;
    }

    if (e.type == InputEvent::CLICK) {
        int id = con.hitTest(e.x, e.y);
        if (id >= 0) {
            if (id != BTN_QUIT) escPressed = false;
            onButton(id);
        }
        return;
    }
    if (e.type != InputEvent::KEY) return;

    if (e.vk == 0x1B) {
        onButton(BTN_QUIT);
        return;
    }
    if (e.vk == 0x09) {
        int n = (int)chats.size();
        for (int k = 1; k <= n; k++) {
            int i = (selectedChat + k + n) % n;
            if (chats[i].day == day && chats[i].state == CS_WAITING) { openChat(i); return; }
        }
        return;
    }

    wchar_t key = e.ch;
    if ((e.vk >= 'A' && e.vk <= 'Z') || (e.vk >= '0' && e.vk <= '9')) key = (wchar_t)e.vk;
    else if (e.vk >= 0x61 && e.vk <= 0x69) key = (wchar_t)('1' + e.vk - 0x61);
    else if (e.vk == 0x0D || e.vk == 0x20) key = L' ';

    int id = con.keyTest(key);
    if (id >= 0) {
        escPressed = false;
        onButton(id);
    }
}

void Game::onButton(int id) {
    if (id == BTN_QUIT) {
        if (escPressed) running = false;
        else {
            escPressed = true;
            say("한 번 더 누르면 게임을 종료합니다. (Esc)", C_RED);
        }
        return;
    }

    if (phase == PHASE_ENDING && id != BTN_MAIN) return;

    switch (id) {
    case BTN_HOME:          panel = PANEL_HOME; return;
    case BTN_TAB_PRODUCTS:  panel = PANEL_PRODUCTS; return;
    case BTN_TAB_DISCOUNT:  panel = PANEL_DISCOUNT; return;
    case BTN_TAB_NEWS:      panel = PANEL_NEWS; newsUnread = false; return;
    case BTN_TAB_INFO:      panel = PANEL_INFO; return;
    case BTN_BACK:          panel = PANEL_PRODUCTS; return;
    case BTN_CHAT_ICON: {
        int pick = -1;
        for (int i = 0; i < (int)chats.size() && pick < 0; i++)
            if (chats[i].day == day && chats[i].state == CS_WAITING) pick = i;
        for (int i = 0; i < (int)chats.size() && pick < 0; i++)
            if (chats[i].day == day && chats[i].state != CS_DONE) pick = i;
        if (pick < 0 && selectedChat >= 0) pick = selectedChat;
        if (pick < 0 && !chats.empty()) pick = (int)chats.size() - 1;
        if (pick >= 0) openChat(pick);
        else panel = PANEL_CHAT;
        return;
    }
    case BTN_MAIN:
        switch (phase) {
        case PHASE_PREP: openShop(); break;
        case PHASE_OPEN: if (closingTime && activeChats() == 0) showResult(); break;
        case PHASE_RESULT: closeDay(); break;
        case PHASE_SETTLE: nextDay(); break;
        case PHASE_ENDING: running = false; break;
        }
        return;
    }

    if (id >= BTN_CHAT) {
        openChat(id - BTN_CHAT);
        return;
    }
    if (id >= BTN_REPLY && id < BTN_REPLY + 10) {
        reply(selectedChat, id - BTN_REPLY);
        return;
    }
    if (id >= BTN_UPGRADE && id < BTN_UPGRADE + 4) {
        upgradeShop(id - BTN_UPGRADE);
        return;
    }
    if (id >= BTN_DISCOUNT && id < BTN_DISCOUNT + 4) {
        static const int RATES[4] = { 0, 10, 20, 30 };
        setDiscount(RATES[id - BTN_DISCOUNT]);
        return;
    }
    if (id >= BTN_DETAIL_BUY && id < BTN_DETAIL_BUY + 5) {
        static const int AMOUNTS[4] = { 1, 5, 10, 20 };
        int k = id - BTN_DETAIL_BUY;
        buyStock(selectedProduct, k < 4 ? AMOUNTS[k] : maxBuyable(selectedProduct));
        return;
    }
    if (id >= BTN_CARD && id < BTN_CARD + (int)products.size() * 5) {
        int p = (id - BTN_CARD) / 5;
        int k = (id - BTN_CARD) % 5;
        if (k == 0) {
            selectedProduct = p;
            panel = PANEL_DETAIL;
        }
        else {
            static const int AMOUNTS[4] = { 0, 1, 5, 10 };
            buyStock(p, AMOUNTS[k]);
        }
        return;
    }
}

void Game::start() {
    srand((unsigned int)time(NULL));

    if (!con.init(L"달콤마켓 - 온라인 간식 마켓 운영 게임"))
        return;

    startDay();

    unsigned long long lastRender = 0;
    int lastHover = -2;
    bool dirty = true;
    while (running) {
        update();

        unsigned long long now = Console::nowMs();
        if (dirty || now - lastRender >= 200) {
            render();
            lastRender = now;
            dirty = false;
        }

        InputEvent e;
        if (con.poll(e, 30) && e.type != InputEvent::NONE) {
            if (e.type == InputEvent::MOVE || e.type == InputEvent::CLICK || e.type == InputEvent::WHEEL)
                con.setMouse(e.x, e.y);

            if (e.type == InputEvent::MOVE) {
                int h = con.hoverId();
                if (h != lastHover) { lastHover = h; dirty = true; }
            }
            else {
                handleInput(e);
                dirty = true;
            }
        }
    }

    con.shutdown();
    con.printLine("달콤마켓을 종료합니다.");
    con.printLine("최종 자금 " + won(money) + "  /  별점 " + to_string(rating()).substr(0, 3)
        + "  /  DAY " + to_string(day));
}
