#pragma once
#include <string>
#include <vector>

enum Color {
    C_KEEP = -1,
    C_BG = 0,
    C_TEXT,
    C_SUB,
    C_LINE,
    C_PANEL,
    C_HOVER,
    C_BRAND,
    C_BRAND_LIGHT,
    C_BLUE,
    C_RED,
    C_GREEN,
    C_ORANGE,
    C_STAR,
    C_ME,
    C_THEM,
    C_WHITE,
    C_SELECT,
    COLOR_COUNT
};

struct Button {
    int x, y, w, h;
    int id;
    wchar_t key;
};

struct InputEvent {
    enum Type { NONE, CLICK, MOVE, WHEEL, KEY, RESIZE } type = NONE;
    int x = 0, y = 0;
    int wheel = 0;
    wchar_t ch = 0;
    int vk = 0;
};

class Console
{
private:
    struct Cell {
        wchar_t ch;
        short fg, bg;
        bool cont;
    };

    void* hOut = NULL;
    void* hIn = NULL;
    unsigned long oldOutMode = 0;
    unsigned long oldInMode = 0;
    bool ready = false;

    int w = 0, h = 0;
    std::vector<Cell> cells;
    std::vector<Button> buttons;
    int mouseX = -1, mouseY = -1;

    Cell& at(int x, int y) { return cells[y * w + x]; }
    void setCell(int x, int y, wchar_t ch, int fg, int bg, int cw);
    void writeRaw(const std::wstring& s);

public:
    bool init(const std::wstring& title);
    void shutdown();

    void begin();
    void present();

    int width() const { return w; }
    int height() const { return h; }

    int put(int x, int y, const std::string& text, int fg = C_TEXT, int bg = C_KEEP, int maxW = -1);
    int put(int x, int y, const std::wstring& text, int fg = C_TEXT, int bg = C_KEEP, int maxW = -1);
    void putRight(int rightX, int y, const std::string& text, int fg = C_TEXT, int bg = C_KEEP);
    void putCenter(int x, int w, int y, const std::string& text, int fg = C_TEXT, int bg = C_KEEP);
    void fill(int x, int y, int w, int h, int bg);
    void hline(int x, int y, int w, wchar_t ch, int fg, int bg = C_KEEP);
    void box(int x, int y, int w, int h, int fg, int bg = C_KEEP);

    int button(int x, int y, const std::string& label, int id, wchar_t key,
               int fg = C_TEXT, int bg = C_PANEL);
    void addButton(int x, int y, int w, int h, int id, wchar_t key);
    bool isHover(int x, int y, int w, int h) const;
    bool isMouseIn(int x, int y, int w, int h) const { return isHover(x, y, w, h); }
    int hitTest(int x, int y) const;
    int keyTest(wchar_t key) const;
    int hoverId() const { return hitTest(mouseX, mouseY); }
    void setMouse(int x, int y) { mouseX = x; mouseY = y; }

    bool poll(InputEvent& e, int timeoutMs);

    void printLine(const std::string& text);

    static unsigned long long nowMs();
};

std::wstring toWide(const std::string& s);
int displayWidth(const std::string& s);
int displayWidth(const std::wstring& s);
std::vector<std::wstring> wrapText(const std::string& s, int width);
