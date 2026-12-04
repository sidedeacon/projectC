#include "Game.h"
using namespace std;

static string fmtRating(double r) {
    int x = (int)(r * 10 + 0.5);
    return to_string(x / 10) + "." + to_string(x % 10);
}

static string padRight(const string& s, int width) {
    string out = s;
    int w = displayWidth(s);
    while (w < width) { out += " "; w++; }
    return out;
}

void Game::render() {
    con.begin();
    int W = con.width(), H = con.height();

    if (W < 100 || H < 28) {
        con.put(2, 1, "창이 너무 작습니다. 터미널 창을 키워 주세요. (최대화 추천)", C_BRAND);
        con.put(2, 2, "현재 " + to_string(W) + " x " + to_string(H) + "  /  필요 100 x 28 이상", C_TEXT);
        con.put(2, 4, "(Esc 두 번 = 종료)", C_SUB);
        con.present();
        return;
    }

    drawHeader();
    drawNav();

    cx = 2;
    cy = 6;
    cw = W - 4;
    ch = H - 3 - cy;

    switch (panel) {
    case PANEL_HOME:     drawHome(); break;
    case PANEL_PRODUCTS: drawProducts(); break;
    case PANEL_DETAIL:   drawDetail(); break;
    case PANEL_DISCOUNT: drawDiscount(); break;
    case PANEL_NEWS:     drawNews(); break;
    case PANEL_INFO:     drawInfo(); break;
    case PANEL_CHAT:     drawChat(); break;
    case PANEL_RESULT:   drawResult(); break;
    case PANEL_SETTLE:   drawSettle(); break;
    case PANEL_ENDING:   drawEnding(); break;
    }

    drawBottomBar();
    con.present();
}

void Game::drawGauge(int x, int y, int w, int value) {
    int filled = value * w / 100;
    int color = value >= 60 ? C_GREEN : value >= 35 ? C_ORANGE : C_RED;
    con.fill(x, y, w, 1, C_LINE);
    con.fill(x, y, filled, 1, color);
}

void Game::drawHeader() {
    int W = con.width();

    con.fill(0, 0, W, 1, C_PANEL);
    con.put(2, 0, "달콤마켓 판매자 센터   |   수제 간식 전문 온라인 스토어", C_SUB);

    string phaseText;
    switch (phase) {
    case PHASE_PREP:   phaseText = "영업 준비"; break;
    case PHASE_OPEN:   phaseText = closingTime ? "영업 종료" : "영업 중"; break;
    case PHASE_RESULT: phaseText = "판매 결과"; break;
    case PHASE_SETTLE: phaseText = "하루 마감"; break;
    case PHASE_ENDING: phaseText = "게임 종료"; break;
    }
    string rate = fmtRating(rating()) + " (" + to_string(reviews.size()) + ")";
    string time = clockText(clockMin()) + " " + phaseText;
    string date = "DAY " + to_string(day) + " / " + to_string(MAX_DAY);

    int x = W - 2;
    x -= displayWidth(rate);  con.put(x, 0, rate, C_TEXT);
    x -= 2;                   con.put(x, 0, "★", C_STAR);
    x -= 5;                   con.put(x, 0, "  |  ", C_LINE);
    x -= displayWidth(time);  con.put(x, 0, time, phase == PHASE_OPEN && !closingTime ? C_GREEN : C_TEXT);
    x -= 5;                   con.put(x, 0, "  |  ", C_LINE);
    x -= displayWidth(date);  con.put(x, 0, date, C_BRAND);

    bool logoHover = con.isHover(2, 1, 16, 3);
    con.put(2, 1, " SWEET MARKET ", C_WHITE, logoHover ? C_HOVER : C_BRAND);
    con.put(2, 2, " 달 콤 마 켓 ", logoHover ? C_TEXT : C_BRAND);
    con.put(2, 3, " homemade snack", C_SUB);
    con.addButton(2, 1, 16, 3, BTN_HOME, L'H');

    int sx = 20, sw = W - 20 - 34;
    con.box(sx, 1, sw, 3, C_BRAND);
    con.put(sx + 2, 2, "두바이쫀득쿠키, 요거트모찌를 검색해 보세요", C_SUB, C_KEEP, sw - 12);
    con.put(sx + sw - 8, 2, " 검색 ", C_WHITE, C_BRAND);

    int ix = W - 31;
    con.put(ix, 1, "보유 자금", C_SUB);
    con.putRight(W - 2, 1, won(money), money < DAILY_COST ? C_RED : C_BLUE);
    int soon = 0;
    for (int p = 0; p < (int)products.size(); p++) {
        int e = nearestExpire(p);
        if (e >= 0 && e - day <= 0) soon++;
    }
    con.put(ix, 2, "총 재고", C_SUB);
    con.putRight(W - 2, 2, to_string(totalStock()) + "개" + (soon > 0 ? " (오늘 만료 " + to_string(soon) + "종)" : ""),
        soon > 0 ? C_ORANGE : C_TEXT);
    con.put(ix, 3, "오늘 매출", C_SUB);
    con.putRight(W - 2, 3, signedWon(todayRevenue), C_GREEN);
}

void Game::drawNav() {
    int W = con.width();
    con.fill(0, 4, W, 1, C_BRAND);

    string names[5] = { "= 전체 (H)", "상품/재고 (Q)", "할인 등록 (W)", "오늘의 뉴스 (E)", "가게 현황 (R)" };
    int ids[5] = { BTN_HOME, BTN_TAB_PRODUCTS, BTN_TAB_DISCOUNT, BTN_TAB_NEWS, BTN_TAB_INFO };
    wchar_t keys[5] = { L'H', L'Q', L'W', L'E', L'R' };
    bool on[5];
    on[0] = panel == PANEL_HOME;
    on[1] = panel == PANEL_PRODUCTS || panel == PANEL_DETAIL;
    on[2] = panel == PANEL_DISCOUNT;
    on[3] = panel == PANEL_NEWS;
    on[4] = panel == PANEL_INFO;
    if (newsUnread) names[3] += "  NEW";

    int x = 2;
    for (int i = 0; i < 5; i++) {
        string text = "  " + names[i] + "  ";
        int w = displayWidth(text);
        int fg = C_WHITE;
        int bg = C_BRAND;
        if (on[i]) {
            fg = C_BRAND;
            bg = C_BG;
        }
        if (con.isHover(x, 4, w, 1)) {
            fg = C_TEXT;
            bg = C_HOVER;
        }
        con.put(x, 4, text, fg, bg);
        con.addButton(x, 4, w, 1, ids[i], keys[i]);
        x = x + w + 1;
    }

    if (discountRate > 0)
        con.putRight(W - 2, 4, " " + to_string(discountRate) + "% 할인 중 ", C_BRAND, C_BG);
}

void Game::drawBottomBar() {
    int W = con.width(), H = con.height();
    int y = H - 2;
    con.hline(0, H - 3, W, L'-', C_LINE);

    int x = 2;
    string mainText = "";
    if (phase == PHASE_PREP) mainText = "영업 시작 > (Space)";
    else if (phase == PHASE_OPEN) {
        if (!closingTime)
            x += con.put(x, y, "영업 중 ~21:00", C_GREEN) + 2;
        else if (activeChats() > 0)
            x += con.put(x, y, "남은 상담 " + to_string(activeChats()) + "건", C_ORANGE) + 2;
        else
            mainText = "판매 결과 보기 > (Space)";
    }
    else if (phase == PHASE_RESULT) mainText = "하루 마감 > (Space)";
    else if (phase == PHASE_SETTLE) {
        if (gameOver) mainText = "최종 결과 보기 > (Space)";
        else mainText = "다음 날 준비 > (Space)";
    }
    else if (phase == PHASE_ENDING) mainText = "게임 종료 (Space)";

    if (mainText != "")
        x += con.button(x, y, mainText, BTN_MAIN, L' ', C_WHITE, C_BRAND) + 2;

    int waiting = waitingChats();
    int unread = unreadTotal();
    string icon = " [톡] 채팅 (C) ";
    int iconW = displayWidth(icon);
    string badge = waiting > 0 ? " " + to_string(waiting) + " " : (unread > 0 ? " " + to_string(unread) + " " : "");
    int bw = displayWidth(badge);
    int ix = W - 2 - iconW - bw;
    bool blink = waiting > 0 && (Console::nowMs() / 500) % 2 == 0;
    int ibg = con.isHover(ix, y, iconW + bw, 1) ? C_HOVER : (blink ? C_BRAND : C_ME);
    con.put(ix, y, icon, blink && ibg != C_HOVER ? C_WHITE : C_TEXT, ibg);
    if (bw > 0) con.put(ix + iconW, y, badge, C_WHITE, C_RED);
    con.addButton(ix, y, iconW + bw, 1, BTN_CHAT_ICON, L'C');

    if (phase == PHASE_OPEN) {
        int limit = ix - 2;
        bool any = false;
        string dots[3] = { ".  ", ".. ", "..." };
        string dot = dots[(Console::nowMs() / 350) % 3];
        for (int i = 0; i < (int)chats.size(); i++) {
            const Chat& c = chats[i];
            if (c.day != day || c.state == CS_DONE) continue;
            if (!any) { x += con.put(x, y, "상담 중:", C_SUB) + 1; any = true; }

            string label;
            if (c.state == CS_ARRIVING) label = "(" + c.name + " " + dot + ")";
            else if (c.state == CS_WAITING) label = "(" + c.name + " " + to_string(c.favor) + ")";
            else label = "(" + c.name + " " + dot + ")";
            if (c.unread > 0) label = "*" + label;

            int lw = displayWidth(label);
            if (x + lw > limit) { con.put(x, y, "...", C_SUB); break; }
            int fg = C_TEXT;
            if (c.state == CS_WAITING) fg = c.favor >= 60 ? C_GREEN : c.favor >= 35 ? C_ORANGE : C_RED;
            int bg = con.isHover(x, y, lw, 1) ? C_HOVER : (i == selectedChat && panel == PANEL_CHAT ? C_SELECT : C_THEM);
            con.put(x, y, label, fg, bg);
            con.addButton(x, y, lw, 1, BTN_CHAT + i, 0);
            x += lw + 1;
        }
    }

    con.put(2, H - 1, toast, toastColor, C_KEEP, W - 20);
    string quit = "종료 (Esc)";
    con.button(W - displayWidth(quit) - 4, H - 1, quit, BTN_QUIT, 0, C_SUB, C_BG);
}

void Game::drawHome() {
    int half = cw / 2 - 1;
    int lx = cx, rx = cx + half + 2;
    int y = cy;

    if (phase == PHASE_PREP) {
        con.put(lx, y++, "DAY " + to_string(day) + " 영업 준비", C_BRAND);
        con.hline(lx, y++, half, L'-', C_LINE);

        string todo[4];
        todo[0] = "오늘의 뉴스 확인하기 (E)";
        todo[1] = "재고 확인 & 미리 구매 (Q)  - 총 " + to_string(totalStock()) + "개";
        todo[2] = "할인율 정하기 (W)  - 현재 " + to_string(discountRate) + "%";
        todo[3] = "업그레이드 확인 (R)  - 자금 " + won(money);
        bool done[4] = { !newsUnread, totalStock() >= 15, true, true };
        int todoBtn[4] = { BTN_TAB_NEWS, BTN_TAB_PRODUCTS, BTN_TAB_DISCOUNT, BTN_TAB_INFO };
        for (int i = 0; i < 4; i++) {
            if (done[i]) con.put(lx, y, "[v]", C_GREEN);
            else con.put(lx, y, "[ ]", C_RED);
            con.button(lx + 4, y, todo[i], todoBtn[i], 0, C_TEXT, C_BG);
            y++;
        }
        y++;

        if (day == 1) {
            const char* guide[] = {
                "[ 게임 방법 ]",
                "1. 영업 준비: 자금을 확인하고 팔 상품을 미리 사 둡니다.",
                "2. 영업 시작: 고객이 채팅으로 문의합니다. (... = 입력 중)",
                "3. 채팅 아이콘을 눌러 답장을 고르세요. 늦으면 호감도가 떨어져요!",
                "4. 호감도가 높으면 구매하고 좋은 별점과 리뷰를 남깁니다.",
                "5. 하루 마감: 매출과 비용을 정산하고, 유통기한 지난 재고는 폐기됩니다.",
            };
            for (const char* g : guide) {
                bool first = true;
                for (const wstring& l : wrapText(g, half - 3)) {
                    if (y >= cy + ch) break;
                    con.put(first ? lx : lx + 3, y++, l, g[0] == '[' ? C_BRAND : C_TEXT);
                    first = false;
                }
            }
        }
        else {
            con.put(lx, y++, "[ 유통기한 임박 재고 ]", C_BRAND);
            int shown = 0;
            for (int p = 0; p < (int)products.size() && y < cy + ch; p++) {
                int e = nearestExpire(p);
                if (e < 0 || e - day > 1) continue;
                string d = e - day <= 0 ? "D-DAY (오늘 못 팔면 폐기)" : "D-1";
                con.put(lx, y, products[p].name, C_TEXT);
                con.put(lx + 22, y, to_string(stockOf(p)) + "개", C_TEXT);
                con.put(lx + 28, y, d, e - day <= 0 ? C_RED : C_ORANGE, C_KEEP, half - 28);
                y++;
                shown++;
            }
            if (shown == 0) con.put(lx, y++, "임박한 재고가 없습니다.", C_SUB);
        }
    }
    else {
        con.put(lx, y++, "실시간 영업 현황", C_BRAND);
        con.hline(lx, y++, half, L'-', C_LINE);
        int visit = 0, bought = 0;
        for (const Chat& c : chats) if (c.day == day) { visit++; if (c.bought) bought++; }
        con.put(lx, y, "현재 시각", C_SUB);
        con.put(lx + 16, y, clockText(clockMin()), C_TEXT);
        y++;
        con.put(lx, y, "방문 고객", C_SUB);
        con.put(lx + 16, y, to_string(visit) + "명", C_TEXT);
        y++;
        con.put(lx, y, "상담 중", C_SUB);
        con.put(lx + 16, y, to_string(activeChats()) + "명", C_ORANGE);
        y++;
        con.put(lx, y, "구매 완료", C_SUB);
        con.put(lx + 16, y, to_string(bought) + "명", C_GREEN);
        y++;
        con.put(lx, y, "오늘 매출", C_SUB);
        con.put(lx + 16, y, won(todayRevenue), C_BLUE);
        y++;
        con.put(lx, y, "오늘 이벤트", C_SUB);
        if (news.empty()) con.put(lx + 16, y, "-", C_TEXT);
        else con.put(lx + 16, y, news.back().title, C_TEXT);
        y++;
        y++;
        con.put(lx, y++, "채팅 아이콘(C)을 눌러 고객에게 답장하세요!", C_SUB, C_KEEP, half);
    }

    y = cy;
    con.put(rx, y++, "최근 리뷰   평균 ★ " + fmtRating(rating()), C_BRAND);
    con.hline(rx, y++, half, L'-', C_LINE);
    for (int i = (int)reviews.size() - 1; i >= 0 && y + 1 < cy + ch; i--) {
        const Review& r = reviews[i];
        con.put(rx, y, starText(r.stars), C_STAR);
        con.put(rx + 7, y, r.name + "  |  " + r.product, C_SUB, C_KEEP, half - 7);
        y++;
        con.put(rx + 2, y, r.text, C_TEXT, C_KEEP, half - 2);
        y += 2;
    }
}

void Game::drawProducts() {
    int y = cy;
    con.put(cx, y, "전체 상품 " + to_string(products.size()) + "종", C_BRAND);
    string info = "도매가로 재고를 사 두세요  |  상품별 최대 " + to_string(MAX_STOCK) + "개";
    if (todayEvent == EVENT_SUGAR_UP) info += "  |  오늘 도매가 1.5배!";
    con.putRight(cx + cw, y, info, todayEvent == EVENT_SUGAR_UP ? C_RED : C_SUB);
    y++;

    int cols = 4, gap = 1;
    int cardW = (cw - gap * (cols - 1)) / cols;
    int cardH = 6;

    for (int p = 0; p < (int)products.size(); p++) {
        int row = p / cols, col = p % cols;
        int x = cx + col * (cardW + gap);
        int top = y + row * cardH;
        if (top + cardH > cy + ch) break;

        const Product& pr = products[p];
        bool hover = con.isHover(x, top, cardW, cardH);
        int bg = hover ? C_SELECT : C_BG;
        con.fill(x, top, cardW, cardH, bg);
        con.box(x, top, cardW, cardH, hover ? C_BLUE : C_LINE);
        con.addButton(x, top, cardW, cardH, BTN_CARD + p * 5, 0);

        int ix = x + 2, iw = cardW - 4;
        int stock = stockOf(p);

        con.put(ix, top + 1, pr.name, C_TEXT, C_KEEP, iw);

        int sale = salePrice(p);
        int px = ix + con.put(ix, top + 2, won(sale), C_RED);
        if (discountRate > 0) con.put(px + 1, top + 2, to_string(discountRate) + "%", C_BRAND);
        con.putRight(x + cardW - 2, top + 2, "원가 " + to_string(wholesalePrice(p)), C_SUB);

        if (stock == 0) con.put(ix, top + 3, "품절", C_RED);
        else con.put(ix, top + 3, "재고 " + to_string(stock) + "개", stock < 3 ? C_ORANGE : C_TEXT);
        int e = nearestExpire(p);
        if (e >= 0) {
            int d = e - day;
            string ds = d <= 0 ? "D-DAY" : "D-" + to_string(d);
            con.putRight(x + cardW - 2, top + 3, "유통 " + ds, d <= 0 ? C_RED : d <= 1 ? C_ORANGE : C_GREEN);
        }

        int bx = ix;
        bx += con.button(bx, top + 4, "+1", BTN_CARD + p * 5 + 1, 0) + 1;
        bx += con.button(bx, top + 4, "+5", BTN_CARD + p * 5 + 2, 0) + 1;
        bx += con.button(bx, top + 4, "+10", BTN_CARD + p * 5 + 3, 0) + 1;
        if (bx + 6 <= x + cardW - 1)
            con.putRight(x + cardW - 2, top + 4, "상세>", C_BLUE);
    }
}

void Game::drawDetail() {
    const Product& p = products[selectedProduct];
    int y = cy;
    con.button(cx, y, "< 상품 목록", BTN_BACK, L'B');
    con.put(cx + 16, y, "홈 > 상품/재고 > " + p.category + " > " + p.name, C_SUB);
    y += 2;

    int half = cw / 2 - 1;
    int lx = cx, rx = cx + half + 2;

    con.fill(lx, y, half, 3, C_BRAND_LIGHT);
    con.put(lx + 2, y + 1, p.name, C_BRAND);
    con.putRight(lx + half - 2, y + 1, "[" + p.category + "]", C_SUB);
    int ly = y + 4;
    con.put(lx, ly++, p.desc, C_TEXT, C_KEEP, half);
    ly++;

    string priceText = won(salePrice(selectedProduct));
    if (discountRate > 0) priceText += "  (정가 " + won(p.price) + ", " + to_string(discountRate) + "% 할인)";
    string lifeText = to_string(p.shelfLife) + "일";
    if (coldStorage) lifeText += " (+1일 냉장 설비)";

    string keys[6] = { "판매가", "도매가(원가)", "개당 이익", "유통기한", "현재 재고", "누적 판매" };
    string vals[6];
    vals[0] = priceText;
    vals[1] = won(wholesalePrice(selectedProduct));
    vals[2] = won(salePrice(selectedProduct) - wholesalePrice(selectedProduct));
    vals[3] = lifeText;
    vals[4] = to_string(stockOf(selectedProduct)) + " / " + to_string(MAX_STOCK) + "개";
    vals[5] = to_string(p.soldTotal) + "개";
    int colors[6] = { C_RED, C_TEXT, C_GREEN, C_TEXT, C_TEXT, C_TEXT };
    for (int i = 0; i < 6; i++) {
        con.put(lx, ly, keys[i], C_SUB);
        con.put(lx + 14, ly, vals[i], colors[i], C_KEEP, half - 14);
        ly++;
    }

    int ry = y;
    con.put(rx, ry++, "재고 및 유통기한", C_BRAND);
    con.put(rx, ry, padRight("수량", 8) + padRight("판매 가능일", 16) + "남은 기간", C_SUB);
    ry++;
    con.hline(rx, ry++, half, L'-', C_LINE);
    vector<Batch> bs = p.batches;
    for (int i = 0; i < (int)bs.size(); i++) {
        for (int j = 0; j < (int)bs.size() - 1 - i; j++) {
            if (bs[j].expireDay > bs[j + 1].expireDay) {
                Batch temp = bs[j];
                bs[j] = bs[j + 1];
                bs[j + 1] = temp;
            }
        }
    }
    if (bs.empty()) con.put(rx, ry++, "재고가 없습니다. 아래에서 구매하세요.", C_SUB);
    for (const Batch& b : bs) {
        if (ry >= cy + ch - 4) break;
        int d = b.expireDay - day;
        string ds = d <= 0 ? "D-DAY (오늘까지)" : "D-" + to_string(d);
        con.put(rx, ry, padRight(to_string(b.qty) + "개", 8) + padRight("DAY " + to_string(b.expireDay) + "까지", 16), C_TEXT);
        con.put(rx + 24, ry, ds, d <= 0 ? C_RED : d <= 1 ? C_ORANGE : C_GREEN);
        ry++;
    }

    int by = cy + ch - 2;
    if (phase == PHASE_PREP || phase == PHASE_OPEN) {
        int bx = rx;
        con.put(bx, by - 1, "재고 구매 (1개 " + won(wholesalePrice(selectedProduct)) + ")", C_SUB);
        bx += con.button(bx, by, "[1] +1", BTN_DETAIL_BUY + 0, L'1') + 1;
        bx += con.button(bx, by, "[2] +5", BTN_DETAIL_BUY + 1, L'2') + 1;
        bx += con.button(bx, by, "[3] +10", BTN_DETAIL_BUY + 2, L'3') + 1;
        bx += con.button(bx, by, "[4] +20", BTN_DETAIL_BUY + 3, L'4') + 1;
        con.button(bx, by, "[5] 최대 " + to_string(maxBuyable(selectedProduct)) + "개", BTN_DETAIL_BUY + 4, L'5', C_WHITE, C_BRAND);
    }
}

void Game::drawDiscount() {
    int y = cy;
    con.put(cx, y++, "할인 등록", C_BRAND);
    con.put(cx, y++, "할인하면 가격은 내려가지만 손님이 더 자주 오고, 가격에 민감한 고객과 네고 고객의 호감도가 올라갑니다.",
        C_TEXT, C_KEEP, cw);
    con.put(cx, y++, "할인율은 영업 준비 시간에만 바꿀 수 있습니다.", C_SUB);
    y++;

    static const int RATES[4] = { 0, 10, 20, 30 };
    static const char* DESC[4] = {
        "정가 판매",
        "손님 조금 증가  |  가격 민감/네고 고객 첫 호감도 +5",
        "손님 증가       |  가격 민감/네고 고객 첫 호감도 +10",
        "손님 크게 증가  |  가격 민감/네고 고객 첫 호감도 +15"
    };
    for (int i = 0; i < 4; i++) {
        bool sel = RATES[i] == discountRate;
        string label = "[" + to_string(i + 1) + "] " + (RATES[i] == 0 ? string("할인 없음") : to_string(RATES[i]) + "% 할인");
        if (phase == PHASE_PREP)
            con.button(cx, y, label, BTN_DISCOUNT + i, (wchar_t)('1' + i), sel ? C_WHITE : C_TEXT, sel ? C_BRAND : C_PANEL);
        else
            con.put(cx, y, " " + label + " ", sel ? C_BRAND : C_SUB);
        con.put(cx + 18, y, DESC[i], sel ? C_BRAND : C_TEXT);
        if (sel) con.put(cx + 18 + displayWidth(DESC[i]) + 2, y, "<- 적용 중", C_BRAND);
        y += 2;
    }

    y++;
    con.put(cx, y++, "현재 판매 가격표", C_BRAND);
    int colW = cw / 3;
    for (int p = 0; p < (int)products.size(); p++) {
        int col = p % 3, row = p / 3;
        int x = cx + col * colW;
        int yy = y + row;
        if (yy >= cy + ch) break;
        con.put(x, yy, products[p].name, C_TEXT);
        string price = won(salePrice(p));
        if (discountRate > 0) price += " (" + won(products[p].price) + ")";
        con.put(x + 20, yy, price, discountRate > 0 ? C_RED : C_TEXT, C_KEEP, colW - 21);
    }
}

void Game::drawNews() {
    if (news.empty()) return;
    int y = cy;
    const NewsItem& t = news.back();

    vector<wstring> body = wrapText(t.body, cw - 6);
    int boxH = 3 + (int)body.size() + 1;
    con.fill(cx, y, cw, boxH, C_BRAND_LIGHT);
    con.put(cx + 2, y + 1, " 속보 ", C_WHITE, C_RED);
    con.put(cx + 9, y + 1, "DAY " + to_string(t.day) + "  " + t.title, C_TEXT);
    int by = y + 2;
    for (const wstring& l : body) con.put(cx + 2, by++, l, C_TEXT);
    con.put(cx + 2, by, "오늘의 변수: " + t.effect, C_BRAND, C_KEEP, cw - 4);
    y += boxH + 1;

    con.put(cx, y, "역대 뉴스", C_BRAND);
    con.putRight(cx + cw, y, "마우스 휠로 넘겨 보기", C_SUB);
    y++;
    con.hline(cx, y++, cw, L'-', C_LINE);
    if (news.size() == 1) {
        con.put(cx, y, "아직 지난 뉴스가 없습니다.", C_SUB);
        return;
    }
    if (listScroll > (int)news.size() - 2) listScroll = (int)news.size() - 2;
    int start = (int)news.size() - 2 - listScroll;
    for (int i = start; i >= 0 && y + 1 < cy + ch; i--) {
        const NewsItem& n = news[i];
        con.put(cx, y, "DAY " + to_string(n.day), C_BRAND);
        con.put(cx + 9, y, n.title, C_TEXT, C_KEEP, cw - 9);
        y++;
        con.put(cx + 9, y, n.effect + "  -  " + n.body, C_SUB, C_KEEP, cw - 9);
        y++;
    }
}

void Game::drawInfo() {
    int half = cw / 2 - 1;
    int lx = cx, rx = cx + half + 2;
    int y = cy;

    con.put(lx, y++, "가게 변수", C_BRAND);
    con.hline(lx, y++, half, L'-', C_LINE);
    int satisfy = 0, cnt = 0;
    for (int i = 0; i < (int)chats.size(); i++) {
        if (chats[i].state == CS_DONE) {
            satisfy += chats[i].favor;
            cnt++;
        }
    }

    string keys[11] = { "보유 자금", "평균 별점", "평균 만족도", "할인율", "총 재고", "하루 운영비",
                        "오늘 이벤트", "누적 방문", "누적 구매", "최고 일 매출", "누적 폐기 손실" };
    string vals[11];
    vals[0] = won(money);
    vals[1] = "★ " + fmtRating(rating()) + "  (리뷰 " + to_string(reviews.size()) + "개)";
    if (cnt > 0) vals[2] = to_string(satisfy / cnt) + "점";
    else vals[2] = "-";
    vals[3] = to_string(discountRate) + "%";
    vals[4] = to_string(totalStock()) + "개";
    vals[5] = won(DAILY_COST);
    if (news.empty()) vals[6] = "-";
    else vals[6] = news.back().title;
    vals[7] = to_string(totalCustomers) + "명";
    vals[8] = to_string(totalBought) + "명  (나간 고객 " + to_string(totalLeft) + "명)";
    vals[9] = won(bestRevenue);
    vals[10] = won(totalWasteCost);
    int colors[11] = { C_BLUE, C_STAR, C_TEXT, C_BRAND, C_TEXT, C_TEXT, C_TEXT, C_TEXT, C_TEXT, C_TEXT, C_RED };
    for (int i = 0; i < 11; i++) {
        if (y >= cy + ch) break;
        con.put(lx, y, keys[i], C_SUB);
        con.put(lx + 16, y, vals[i], colors[i], C_KEEP, half - 16);
        y++;
    }

    y = cy;
    con.put(rx, y++, "가게 업그레이드", C_BRAND);
    con.hline(rx, y++, half, L'-', C_LINE);
    bool canUse = phase == PHASE_PREP || phase == PHASE_OPEN;
    struct Up { string name; string desc; bool owned; int cost; };
    Up ups[4] = {
        { "[1] 고급 포장 패키지  50,000원", "모든 고객의 첫 호감도 +8", premiumPack, 50000 },
        { "[2] 빠른 응대 알림  40,000원", "기다리는 고객의 호감도가 절반 속도로 떨어짐", fastAlert, 40000 },
        { "[3] 냉장 설비 교체  60,000원", "새로 입고되는 상품의 유통기한 +1일", coldStorage, 60000 },
        { "[4] SNS 광고 (오늘 하루)  20,000원", "오늘 손님이 더 자주 찾아옴 (매일 구매 가능)", adToday, 20000 }
    };
    for (int i = 0; i < 4; i++) {
        if (y + 2 > cy + ch) break;
        if (ups[i].owned)
            con.put(rx, y, " " + ups[i].name + "   적용 중 ", C_GREEN);
        else if (canUse && money >= ups[i].cost)
            con.button(rx, y, ups[i].name, BTN_UPGRADE + i, (wchar_t)('1' + i));
        else
            con.put(rx, y, " " + ups[i].name + (canUse ? "   자금 부족" : ""), C_SUB);
        con.put(rx + 4, y + 1, ups[i].desc, C_SUB, C_KEEP, half - 4);
        y += 3;
    }
}

void Game::drawChat() {
    int lw = 32;
    drawChatList(cx, cy, lw, ch);
    for (int j = cy; j < cy + ch; j++) con.put(cx + lw, j, "|", C_LINE);
    drawConversation(cx + lw + 2, cy, cw - lw - 2, ch);
}

void Game::drawChatList(int x, int y, int w, int h) {
    listX = x; listY = y; listW = w; listH = h;

    vector<int> order;
    for (int i = 0; i < (int)chats.size(); i++)
        if (chats[i].day == day && chats[i].state != CS_DONE) order.push_back(i);
    for (int i = (int)chats.size() - 1; i >= 0; i--)
        if (!(chats[i].day == day && chats[i].state != CS_DONE)) order.push_back(i);

    con.put(x, y, "채팅 " + to_string(chats.size()), C_TEXT);
    con.putRight(x + w - 1, y, "상담 중 " + to_string(activeChats()), C_BRAND);
    con.hline(x, y + 1, w, L'-', C_LINE);

    if (order.empty()) {
        con.put(x, y + 3, phase == PHASE_PREP ? "영업을 시작하면" : "아직 채팅이 없어요.", C_SUB);
        if (phase == PHASE_PREP) con.put(x, y + 4, "고객 채팅이 들어옵니다.", C_SUB);
        return;
    }

    int itemH = 3;
    int maxItems = (h - 2) / itemH;
    if (listScroll > (int)order.size() - maxItems) listScroll = (int)order.size() - maxItems;
    if (listScroll < 0) listScroll = 0;

    string dots[3] = { ".", "..", "..." };
    string dot = dots[(Console::nowMs() / 350) % 3];

    int iy = y + 2;
    for (int k = listScroll; k < (int)order.size() && iy + itemH - 1 <= y + h; k++) {
        int i = order[k];
        const Chat& c = chats[i];
        bool hover = con.isHover(x, iy, w, 2);
        int bg = hover ? C_HOVER : (i == selectedChat ? C_SELECT : C_BG);
        con.fill(x, iy, w, 2, bg);
        con.addButton(x, iy, w, 2, BTN_CHAT + i, 0);

        con.put(x + 1, iy, c.name, C_TEXT, C_KEEP, 12);
        con.put(x + 13, iy, customerTypes[c.type].name, C_SUB, C_KEEP, 10);
        if (c.unread > 0)
            con.putRight(x + w - 1, iy, " " + to_string(c.unread) + " ", C_WHITE, C_RED);
        else if (c.day != day)
            con.putRight(x + w - 1, iy, "D" + to_string(c.day), C_SUB);

        string preview;
        int pc = C_SUB;
        switch (c.state) {
        case CS_ARRIVING: preview = "상품 고르는 중 " + dot; break;
        case CS_WAITING:  preview = "답장 기다리는 중"; pc = C_RED; break;
        case CS_DONE:
            if (c.bought) { preview = "구매 " + won(c.revenue); pc = C_GREEN; }
            else if (c.left) { preview = "나감 (답장 늦음)"; pc = C_RED; }
            else preview = "구매 안 함";
            break;
        default: preview = "입력 중 " + dot; break;
        }
        con.put(x + 1, iy + 1, preview, pc, C_KEEP, w - 12);
        if (c.state == CS_DONE) {
            if (c.stars > 0) con.putRight(x + w - 1, iy + 1, starText(c.stars), C_STAR);
        }
        else {
            drawGauge(x + w - 11, iy + 1, 7, c.favor);
            con.putRight(x + w - 1, iy + 1, to_string(c.favor), C_TEXT);
        }
        iy += itemH;
    }
    if (listScroll > 0) con.putRight(x + w - 1, y + 1, " 위로 더 있음 ", C_SUB);
}

void Game::drawConversation(int x, int y, int w, int h) {
    if (selectedChat < 0 || selectedChat >= (int)chats.size()) {
        con.putCenter(x, w, y + h / 2 - 1, "왼쪽 목록에서 고객을 선택하세요.", C_SUB);
        con.putCenter(x, w, y + h / 2, "고객이 오면 아래 말풍선이나 [채팅] 아이콘이 깜빡입니다.", C_SUB);
        return;
    }
    Chat& c = chats[selectedChat];
    c.unread = 0;
    const Product& p = products[c.product];
    const CustomerType& t = customerTypes[c.type];

    con.fill(x, y, w, 2, C_PANEL);
    con.put(x + 1, y, c.name, C_BRAND);
    con.put(x + 2 + displayWidth(c.name), y, t.name + "  -  " + t.desc, C_SUB, C_KEEP, w - 40);
    con.putRight(x + w - 1, y, to_string(c.favor), C_TEXT);
    drawGauge(x + w - 24, y, 20, c.favor);
    con.put(x + w - 32, y, "호감도", C_SUB);

    int stock = stockOf(c.product);
    string order = "원하는 상품: " + p.name + " x" + to_string(c.qty) + "   |   "
        + won(salePrice(c.product) * c.qty * c.pricePercent / 100)
        + (c.pricePercent < 100 ? " (" + to_string(100 - c.pricePercent) + "% 네고)" : "");
    con.put(x + 1, y + 1, order, C_TEXT, C_KEEP, w - 18);
    if (c.state != CS_DONE)
        con.putRight(x + w - 1, y + 1, "재고 " + to_string(stock) + "개", stock < c.qty ? C_RED : C_GREEN);

    int optW = w - 6;
    vector<vector<wstring>> opts;
    int optH = 2;
    bool waiting = c.state == CS_WAITING && c.round < (int)c.inquiryOrder.size();
    if (waiting) {
        const Inquiry& q = currentInquiry(c);
        optH = 1;
        for (const Reply& r : q.replies) {
            opts.push_back(wrapText(fillText(r.text, c), optW));
            optH += (int)opts.back().size();
        }
        optH += (int)q.replies.size() - 1;
        if (stock < c.qty) optH++;
    }
    int optTop = y + h - optH;

    int msgTop = y + 3;
    int msgBottom = optTop - 2;
    con.hline(x, optTop - 1, w, L'-', C_LINE);

    struct Line { wstring text; int who; };
    vector<Line> lines;
    int bubbleMax = w * 2 / 3;
    int lastWho = -1;
    for (const ChatMsg& m : c.msgs) {
        if (!lines.empty()) lines.push_back({ L"", 3 });
        if (m.who == 0 && lastWho != 0) lines.push_back({ toWide(c.name), 4 });
        for (const wstring& l : wrapText(m.text, m.who == 2 ? w - 4 : bubbleMax))
            lines.push_back({ l, m.who });
        lastWho = m.who;
    }
    bool typing = c.state == CS_ARRIVING || c.state == CS_REACTING || c.state == CS_ASKING || c.state == CS_DECIDING;
    if (typing) {
        static const wchar_t* DOTS[3] = { L".", L". .", L". . ." };
        if (!lines.empty()) lines.push_back({ L"", 3 });
        if (lastWho != 0) lines.push_back({ toWide(c.name), 4 });
        lines.push_back({ DOTS[(Console::nowMs() / 350) % 3], 0 });
    }

    int rows = msgBottom - msgTop + 1;
    int maxScroll = (int)lines.size() - rows;
    if (maxScroll < 0) maxScroll = 0;
    if (convScroll > maxScroll) convScroll = maxScroll;
    int start = (int)lines.size() - rows - convScroll;
    if (start < 0) start = 0;
    int ly = msgTop;
    for (int i = start; i < (int)lines.size() && ly <= msgBottom; i++, ly++) {
        const Line& l = lines[i];
        int lwid = displayWidth(l.text);
        switch (l.who) {
        case 0:
            con.put(x + 1, ly, L" " + l.text + L" ", C_TEXT, C_THEM);
            break;
        case 1:
            con.put(x + w - lwid - 3, ly, L" " + l.text + L" ", C_TEXT, C_ME);
            break;
        case 2:
            con.put(x + (w - lwid) / 2, ly, l.text, C_SUB);
            break;
        case 4:
            con.put(x + 1, ly, l.text, C_SUB);
            break;
        default: break;
        }
    }
    if (convScroll > 0) con.putRight(x + w - 1, msgTop, " 휠로 내리면 최신 대화 ", C_WHITE, C_SUB);

    int oy = optTop;
    if (waiting) {
        int waited = (int)((Console::nowMs() - c.waitStart) / 1000);
        con.put(x + 1, oy, "답장을 골라 주세요 (1~3)  -  기다린 시간 " + to_string(waited) + "초", C_BRAND);
        con.putRight(x + w - 1, oy, "Tab = 다음 대기 고객", C_SUB);
        oy++;
        if (stock < c.qty) {
            con.put(x + 1, oy++, "재고가 부족해요! 상품/재고(Q)에서 지금 바로 채울 수 있어요.", C_RED);
        }
        for (int i = 0; i < (int)opts.size(); i++) {
            int bh = (int)opts[i].size();
            bool hover = con.isHover(x + 1, oy, w - 2, bh);
            int bg = hover ? C_HOVER : C_PANEL;
            con.fill(x + 1, oy, w - 2, bh, bg);
            con.put(x + 2, oy, to_string(i + 1) + ".", C_BRAND);
            for (int k = 0; k < bh; k++)
                con.put(x + 5, oy + k, opts[i][k], C_TEXT);
            con.addButton(x + 1, oy, w - 2, bh, BTN_REPLY + i, (wchar_t)('1' + i));
            oy += bh + 1;
        }
    }
    else {
        string status;
        int sc = C_SUB;
        switch (c.state) {
        case CS_ARRIVING: status = "고객이 어떤 상품을 살지 고르는 중입니다..."; break;
        case CS_REACTING:
        case CS_ASKING:   status = "고객이 메시지를 입력하고 있습니다..."; break;
        case CS_DECIDING: status = "고객이 구매를 결정하는 중입니다..."; sc = C_BRAND; break;
        case CS_DONE:
            if (c.bought) { status = "구매 완료  " + p.name + " x" + to_string(c.soldQty) + "  " + won(c.revenue) + "   " + starText(c.stars); sc = C_GREEN; }
            else if (c.left) { status = "답장이 늦어 고객이 나갔습니다.  " + starText(1); sc = C_RED; }
            else { status = "구매하지 않았습니다. (만족도 " + to_string(c.favor) + ")"; sc = C_ORANGE; }
            break;
        default: break;
        }
        con.put(x + 1, oy, status, sc, C_KEEP, w - 2);
    }
}

void Game::drawResult() {
    int y = cy;
    vector<int> today;
    for (int i = 0; i < (int)chats.size(); i++) if (chats[i].day == day) today.push_back(i);

    int bought = 0, starSum = 0, starCnt = 0, favorSum = 0;
    for (int i : today) {
        const Chat& c = chats[i];
        if (c.bought) bought++;
        if (c.stars > 0) { starSum += c.stars; starCnt++; }
        favorSum += c.favor;
    }

    con.put(cx, y++, "DAY " + to_string(day) + " 판매 결과", C_BRAND);

    int cardW = (cw - 3) / 4;
    struct Sum { string k, v; int color; };
    Sum sums[4] = {
        { "오늘 매출", won(todayRevenue), C_BLUE },
        { "평균 별점", starCnt ? "★ " + fmtRating((double)starSum / starCnt) : "-", C_STAR },
        { "고객 만족도", today.empty() ? "-" : to_string(favorSum / (int)today.size()) + "점", C_GREEN },
        { "구매 전환", to_string(bought) + " / " + to_string(today.size()) + "명", C_TEXT }
    };
    for (int i = 0; i < 4; i++) {
        int x = cx + i * (cardW + 1);
        con.fill(x, y, cardW, 3, C_PANEL);
        con.put(x + 2, y, sums[i].k, C_SUB);
        con.put(x + 2, y + 1, sums[i].v, sums[i].color);
    }
    y += 4;

    int c1 = cx, c2 = cx + 13, c3 = cx + 27, c4 = cx + 47, c5 = cx + 60, c6 = cx + 67, c7 = cx + 80;
    con.fill(cx, y, cw, 1, C_PANEL);
    con.put(c1, y, "고객", C_SUB); con.put(c2, y, "유형", C_SUB); con.put(c3, y, "상품", C_SUB);
    con.put(c4, y, "매출", C_SUB); con.put(c5, y, "별점", C_SUB); con.put(c6, y, "만족도", C_SUB);
    con.put(c7, y, "리뷰", C_SUB);
    y++;
    if (today.empty()) con.put(cx, y, "오늘은 고객이 없었습니다.", C_SUB);

    int maxRows = cy + ch - y;
    if (listScroll > (int)today.size() - maxRows) listScroll = (int)today.size() - maxRows;
    if (listScroll < 0) listScroll = 0;
    for (int k = listScroll; k < (int)today.size() && y < cy + ch; k++, y++) {
        const Chat& c = chats[today[k]];
        con.put(c1, y, c.name, C_TEXT, C_KEEP, 12);
        con.put(c2, y, customerTypes[c.type].name, C_SUB, C_KEEP, 13);
        con.put(c3, y, products[c.product].name + (c.bought ? " x" + to_string(c.soldQty) : ""), C_TEXT, C_KEEP, 19);
        if (c.bought) con.put(c4, y, won(c.revenue), C_BLUE);
        else con.put(c4, y, c.left ? "나감" : "구매 안 함", C_RED);
        if (c.stars > 0) con.put(c5, y, starText(c.stars), C_STAR);
        drawGauge(c6, y, 8, c.favor);
        con.put(c6 + 9, y, to_string(c.favor), C_TEXT);
        con.put(c7, y, c.review.empty() ? "-" : c.review, C_TEXT, C_KEEP, cx + cw - c7);
    }
}

void Game::drawSettle() {
    int half = cw / 2 - 1;
    int lx = cx, rx = cx + half + 2;
    int y = cy;

    con.put(lx, y++, "DAY " + to_string(day) + " 수익 정산", C_BRAND);
    con.hline(lx, y++, half, L'-', C_LINE);
    con.put(lx, y, "판매 매출", C_SUB);
    con.putRight(lx + half, y, signedWon(todayRevenue), C_BLUE);
    y++;
    con.put(lx, y, "재고 구입비", C_SUB);
    con.putRight(lx + half, y, "-" + won(todayStockCost), C_RED);
    y++;
    con.put(lx, y, "사은품/서비스 비용", C_SUB);
    if (todayGiftCost < 0) con.putRight(lx + half, y, "+" + won(-todayGiftCost), C_BLUE);
    else con.putRight(lx + half, y, "-" + won(todayGiftCost), C_RED);
    y++;
    if (todayFine > 0) {
        con.put(lx, y, "과태료", C_SUB);
        con.putRight(lx + half, y, "-" + won(todayFine), C_RED);
        y++;
    }
    con.put(lx, y, "운영비 (수수료+포장+택배)", C_SUB);
    con.putRight(lx + half, y, "-" + won(DAILY_COST), C_RED);
    y++;
    con.hline(lx, y++, half, L'-', C_LINE);
    con.put(lx, y, "순이익", C_SUB);
    if (lastProfit >= 0) con.putRight(lx + half, y, signedWon(lastProfit), C_GREEN);
    else con.putRight(lx + half, y, signedWon(lastProfit), C_RED);
    y++;
    con.put(lx, y, "현재 자금", C_SUB);
    if (money >= 0) con.putRight(lx + half, y, won(money), C_TEXT);
    else con.putRight(lx + half, y, won(money), C_RED);
    y++;
    y++;
    if (todayWasteQty > 0)
        con.put(lx, y++, "유통기한이 지나 " + to_string(todayWasteQty) + "개 폐기 (원가 " + won(todayWasteCost) + " 손실)", C_RED, C_KEEP, half);
    else
        con.put(lx, y++, "폐기된 재고가 없습니다. 재고 관리 완벽!", C_GREEN);
    if (!endReason.empty()) {
        y++;
        con.put(lx, y++, endReason, C_RED, C_KEEP, half);
    }

    y = cy;
    con.put(rx, y++, "내일 준비", C_BRAND);
    con.hline(rx, y++, half, L'-', C_LINE);
    con.put(rx, y++, "내일(DAY " + to_string(day + 1) + ") 유통기한이 끝나는 재고", C_SUB);
    int shown = 0;
    for (int p = 0; p < (int)products.size() && y < cy + ch - 3; p++) {
        int e = nearestExpire(p);
        if (e != day + 1) continue;
        con.put(rx + 2, y, products[p].name, C_TEXT);
        con.putRight(rx + half, y, to_string(stockOf(p)) + "개  D-DAY", C_ORANGE);
        y++;
        shown++;
    }
    if (shown == 0) con.put(rx + 2, y++, "없음", C_SUB);
    y++;
    con.put(rx, y++, "재고가 없는 상품", C_SUB);
    string empty;
    for (int p = 0; p < (int)products.size(); p++)
        if (stockOf(p) == 0) empty += (empty.empty() ? "" : ", ") + products[p].name;
    for (const wstring& l : wrapText(empty.empty() ? "없음" : empty, half - 2)) {
        if (y >= cy + ch) break;
        con.put(rx + 2, y++, l, empty.empty() ? C_SUB : C_RED);
    }
}

void Game::drawEnding() {
    int y = cy;
    int half = cw / 2 - 1;

    con.put(cx, y++, "최종 결과", C_BRAND);
    con.hline(cx, y++, half, L'-', C_LINE);
    string keys[7] = { "영업 일수", "최종 자금", "평균 별점", "누적 방문 / 구매", "답장 늦어 놓친 고객", "최고 일 매출", "누적 폐기 손실" };
    string vals[7];
    vals[0] = to_string(day) + "일";
    vals[1] = won(money);
    vals[2] = "★ " + fmtRating(rating()) + " (리뷰 " + to_string(reviews.size()) + "개)";
    vals[3] = to_string(totalCustomers) + "명 / " + to_string(totalBought) + "명";
    vals[4] = to_string(totalLeft) + "명";
    vals[5] = won(bestRevenue);
    vals[6] = won(totalWasteCost);
    for (int i = 0; i < 7; i++) {
        con.put(cx, y, keys[i], C_SUB);
        con.putRight(cx + half, y, vals[i], C_TEXT);
        y++;
    }
    y++;

    string title, desc;
    int color = C_BRAND;
    double r = rating();
    if (!endReason.empty()) {
        title = "[BAD ENDING] 문 닫은 마켓";
        desc = "장사는 쉽지 않았습니다. 다음엔 더 잘할 수 있을 거예요.";
        color = C_RED;
    }
    else if (money >= 1000000 && r >= 4.5) {
        title = "[TRUE ENDING] 전설의 간식 마켓";
        desc = "오픈하자마자 품절되는 마켓이 되었습니다! 백화점에서 팝업 스토어 제안이 옵니다.";
    }
    else if (money >= 600000) {
        title = "[GOOD ENDING] 인기 간식 마켓";
        desc = "SNS에서 모르는 사람이 없는 마켓이 되었습니다.";
        color = C_GREEN;
    }
    else if (money >= 300000) {
        title = "[NORMAL ENDING] 그럭저럭 굴러가는 마켓";
        desc = "큰돈은 못 벌었지만, 꾸준히 주문이 들어옵니다.";
        color = C_TEXT;
    }
    else {
        title = "[NORMAL ENDING] 간신히 버틴 마켓";
        desc = "30일을 버텨냈습니다. 그것만으로도 대단해요!";
        color = C_TEXT;
    }
    con.put(cx, y++, title, color);
    con.put(cx, y++, desc, C_TEXT, C_KEEP, cw);
}
