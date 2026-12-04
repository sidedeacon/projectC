#include "Console.h"
#include <cwctype>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

using namespace std;

// 색깔 (Console.h enum 순서랑 똑같이 해야됨!!)
struct RGB { int r, g, b; };
static const RGB PALETTE[COLOR_COUNT] = {
    { 255, 255, 255 },
    {  30,  30,  30 },
    { 130, 130, 130 },
    { 215, 215, 220 },
    { 245, 246, 248 },
    { 175, 222, 255 },
    { 255,  92, 130 },
    { 255, 232, 238 },
    {  40, 110, 230 },
    { 225,  45,  60 },
    {  20, 160,  90 },
    { 245, 140,  20 },
    { 255, 180,   0 },
    { 255, 236, 110 },
    { 236, 238, 242 },
    { 255, 255, 255 },
    { 228, 242, 255 },
};

// 한글은 2칸 차지함
static int charWidth(wchar_t c) {
    if (c < 0x20) return 0;
    if ((c >= 0x1100 && c <= 0x115F) ||
        (c >= 0x2E80 && c <= 0xA4CF) ||
        (c >= 0xAC00 && c <= 0xD7A3) ||
        (c >= 0xF900 && c <= 0xFAFF) ||
        (c >= 0xFE30 && c <= 0xFE4F) ||
        (c >= 0xFF00 && c <= 0xFF60) ||
        (c >= 0xFFE0 && c <= 0xFFE6))
        return 2;
    return 1;
}

wstring toWide(const string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0);
    wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

int displayWidth(const wstring& s) {
    int total = 0;
    for (wchar_t c : s) {
        int cw = charWidth(c);
        total += (cw == 0 ? 1 : cw);
    }
    return total;
}

int displayWidth(const string& s) {
    return displayWidth(toWide(s));
}

vector<wstring> wrapText(const string& s, int width) {
    vector<wstring> lines;
    if (width < 2) width = 2;
    wstring text = toWide(s);
    wstring cur;
    int curW = 0;

    for (wchar_t c : text) {
        if (c == L'\n') {
            lines.push_back(cur);
            cur.clear();
            curW = 0;
            continue;
        }
        int cw = charWidth(c);
        if (cw == 0) { c = L' '; cw = 1; }

        if (curW + cw > width) {
            size_t sp = cur.find_last_of(L' ');
            if (sp != wstring::npos && sp > 0) {
                lines.push_back(cur.substr(0, sp));
                cur = cur.substr(sp + 1);
            }
            else {
                lines.push_back(cur);
                cur.clear();
            }
            curW = displayWidth(cur);
            if (c == L' ' && cur.empty()) continue;
        }
        cur += c;
        curW += cw;
    }
    if (!cur.empty() || lines.empty())
        lines.push_back(cur);
    return lines;
}

bool Console::init(const wstring& title) {
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    hIn = GetStdHandle(STD_INPUT_HANDLE);

    DWORD outMode = 0, inMode = 0;
    if (!GetConsoleMode(hOut, &outMode) || !GetConsoleMode(hIn, &inMode))
        return false;
    oldOutMode = outMode;
    oldInMode = inMode;

    SetConsoleMode(hOut, outMode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    // 빠른편집모드 끄기 (이거 안하면 클릭이 안됨)
    SetConsoleMode(hIn, ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleW(title.c_str());

    writeRaw(L"\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[2J");
    ready = true;
    return true;
}

void Console::shutdown() {
    if (!ready) return;
    writeRaw(L"\x1b[0m\x1b[?7h\x1b[?25h\x1b[?1049l");
    SetConsoleMode(hOut, oldOutMode);
    SetConsoleMode(hIn, oldInMode | ENABLE_EXTENDED_FLAGS);
    ready = false;
}

void Console::writeRaw(const wstring& s) {
    DWORD written = 0;
    WriteConsoleW(hOut, s.c_str(), (DWORD)s.size(), &written, NULL);
}

void Console::printLine(const string& text) {
    writeRaw(toWide(text) + L"\r\n");
}

unsigned long long Console::nowMs() {
    return GetTickCount64();
}

void Console::begin() {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(hOut, &info)) {
        w = info.srWindow.Right - info.srWindow.Left + 1;
        h = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
    if (w < 1) w = 80;
    if (h < 1) h = 25;

    cells.assign(w * h, Cell{ L' ', C_TEXT, C_BG, false });
    buttons.clear();
}

static wstring sgr(int fg, int bg) {
    const RGB& f = PALETTE[fg];
    const RGB& b = PALETTE[bg];
    return L"\x1b[38;2;" + to_wstring(f.r) + L";" + to_wstring(f.g) + L";" + to_wstring(f.b)
        + L";48;2;" + to_wstring(b.r) + L";" + to_wstring(b.g) + L";" + to_wstring(b.b) + L"m";
}

void Console::present() {
    wstring out;
    out.reserve(w * h * 4);
    out += L"\x1b[?25l";

    int curFg = -1, curBg = -1;
    for (int y = 0; y < h; y++) {
        out += L"\x1b[" + to_wstring(y + 1) + L";1H";
        for (int x = 0; x < w; x++) {
            const Cell& c = cells[y * w + x];
            if (c.cont) continue;
            if (c.fg != curFg || c.bg != curBg) {
                out += sgr(c.fg, c.bg);
                curFg = c.fg;
                curBg = c.bg;
            }
            out += c.ch;
        }
    }
    out += L"\x1b[0m";
    writeRaw(out);
}

void Console::setCell(int x, int y, wchar_t ch, int fg, int bg, int cw) {
    if (y < 0 || y >= h || x < 0 || x + cw > w) return;

    Cell& c = at(x, y);
    if (bg == C_KEEP) bg = c.bg;

    if (c.cont && x > 0) {
        at(x - 1, y).ch = L' ';
        at(x - 1, y).cont = false;
    }
    int end = x + cw;
    if (end < w && at(end, y).cont) {
        at(end, y).ch = L' ';
        at(end, y).cont = false;
    }

    c = Cell{ ch, (short)fg, (short)bg, false };
    if (cw == 2)
        at(x + 1, y) = Cell{ 0, (short)fg, (short)bg, true };
}

int Console::put(int x, int y, const wstring& text, int fg, int bg, int maxW) {
    int drawn = 0;
    for (wchar_t c : text) {
        int cw = charWidth(c);
        if (cw == 0) { c = L' '; cw = 1; }
        if (maxW >= 0 && drawn + cw > maxW) break;
        if (x + drawn + cw > w) break;
        setCell(x + drawn, y, c, fg, bg, cw);
        drawn += cw;
    }
    return drawn;
}

int Console::put(int x, int y, const string& text, int fg, int bg, int maxW) {
    return put(x, y, toWide(text), fg, bg, maxW);
}

void Console::putRight(int rightX, int y, const string& text, int fg, int bg) {
    put(rightX - displayWidth(text), y, text, fg, bg);
}

void Console::putCenter(int x, int width, int y, const string& text, int fg, int bg) {
    int tw = displayWidth(text);
    int sx = x + (width - tw) / 2;
    if (sx < x) sx = x;
    put(sx, y, text, fg, bg, width);
}

void Console::fill(int x, int y, int fw, int fh, int bg) {
    for (int j = y; j < y + fh; j++)
        for (int i = x; i < x + fw; i++)
            setCell(i, j, L' ', C_TEXT, bg, 1);
}

void Console::hline(int x, int y, int lw, wchar_t ch, int fg, int bg) {
    for (int i = x; i < x + lw; i++)
        setCell(i, y, ch, fg, bg, 1);
}

void Console::box(int x, int y, int bw, int bh, int fg, int bg) {
    for (int i = x; i < x + bw; i++) {
        setCell(i, y, L'-', fg, bg, 1);
        setCell(i, y + bh - 1, L'-', fg, bg, 1);
    }
    for (int j = y; j < y + bh; j++) {
        setCell(x, j, L'|', fg, bg, 1);
        setCell(x + bw - 1, j, L'|', fg, bg, 1);
    }
    setCell(x, y, L'+', fg, bg, 1);
    setCell(x + bw - 1, y, L'+', fg, bg, 1);
    setCell(x, y + bh - 1, L'+', fg, bg, 1);
    setCell(x + bw - 1, y + bh - 1, L'+', fg, bg, 1);
}

int Console::button(int x, int y, const string& label, int id, wchar_t key, int fg, int bg) {
    string text = " " + label + " ";
    int bw = displayWidth(text);
    if (isHover(x, y, bw, 1)) {
        fg = C_TEXT;
        bg = C_HOVER;
    }
    bw = put(x, y, text, fg, bg);
    addButton(x, y, bw, 1, id, key);
    return bw;
}

void Console::addButton(int x, int y, int bw, int bh, int id, wchar_t key) {
    buttons.push_back({ x, y, bw, bh, id, key });
}

bool Console::isHover(int x, int y, int bw, int bh) const {
    return mouseX >= x && mouseX < x + bw && mouseY >= y && mouseY < y + bh;
}

int Console::hitTest(int x, int y) const {
    for (int i = (int)buttons.size() - 1; i >= 0; i--) {
        const Button& b = buttons[i];
        if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return b.id;
    }
    return -1;
}

int Console::keyTest(wchar_t key) const {
    key = (wchar_t)towupper(key);
    for (const Button& b : buttons)
        if (b.key != 0 && (wchar_t)towupper(b.key) == key)
            return b.id;
    return -1;
}

bool Console::poll(InputEvent& e, int timeoutMs) {
    e = InputEvent();
    if (WaitForSingleObject(hIn, timeoutMs) != WAIT_OBJECT_0)
        return false;

    INPUT_RECORD rec;
    DWORD read = 0;
    if (!ReadConsoleInputW(hIn, &rec, 1, &read) || read == 0)
        return false;

    switch (rec.EventType) {
    case MOUSE_EVENT: {
        const MOUSE_EVENT_RECORD& m = rec.Event.MouseEvent;
        CONSOLE_SCREEN_BUFFER_INFO info;
        int top = 0, left = 0;
        if (GetConsoleScreenBufferInfo(hOut, &info)) {
            top = info.srWindow.Top;
            left = info.srWindow.Left;
        }
        e.x = m.dwMousePosition.X - left;
        e.y = m.dwMousePosition.Y - top;

        if (m.dwEventFlags & MOUSE_WHEELED) {
            e.type = InputEvent::WHEEL;
            e.wheel = ((short)HIWORD(m.dwButtonState) > 0) ? 1 : -1;
            return true;
        }
        if ((m.dwEventFlags == 0 || (m.dwEventFlags & DOUBLE_CLICK)) &&
            (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)) {
            e.type = InputEvent::CLICK;
            return true;
        }
        if (m.dwEventFlags & MOUSE_MOVED) {
            e.type = InputEvent::MOVE;
            return true;
        }
        break;
    }
    case KEY_EVENT: {
        const KEY_EVENT_RECORD& k = rec.Event.KeyEvent;
        if (k.bKeyDown) {
            e.type = InputEvent::KEY;
            e.ch = k.uChar.UnicodeChar;
            e.vk = k.wVirtualKeyCode;
            return true;
        }
        break;
    }
    case WINDOW_BUFFER_SIZE_EVENT:
        e.type = InputEvent::RESIZE;
        return true;
    }
    return false;
}
