// 4ifir-cn-overlay — 4IFIR 中文界面 overlay（libtesla）

#include <tesla/tesla.hpp>

#include <switch.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <memory>

#include "font_data.hpp"

// ---------------- 配置项定义 ----------------
struct Setting {
    const char* key;
    const char* label;
    int min, max, step;
};

static const std::vector<Setting> kSettings = {
    {"charging_current",      "充电电流限制 (mA)", 500, 3000, 100},
    {"battery_capacity_scale","电池容量缩放 (%)", 50,  100, 5},
    {"battery_capacity_auto", "电池容量自动",     0,   1,   1},
    {"home_led_brightness",   "HOME LED 亮度",    0,   8,   1},
    {"governor_experimental", "实验性频率调节器",   0,   6,   1},
    {"governor_vrr_smooth",   "VRR 平滑",         0,   1,   1},
    {"alt_brightness",        "备用亮度",         0,   1,   1},
    {"prism_enabled",         "PRISM 已启用",     0,   1,   1},
    {"prism_mode",            "PRISM 模式",       0,   6,   1},
    {"color_mode",            "颜色模式",         0,   4,   1},
    {"glossiness",            "光泽度",           0,   100, 5},
    {"transparency",          "透明度",           0,   100, 5},
    {"background",            "背景色",           0,   0,   0},
    {"emc_solver",            "EMC 求解器",       0,   2,   1},
    {"i2c_mode",              "I2C 模式",         0,   3,   1},
    {"watchdog",              "看门狗",           0,   3,   1},
};

// ---------------- INI 读写 ----------------
static std::map<std::string, std::string> g_values;

static void LoadIni() {
    FILE* f = fopen("sdmc:/config/4IFIR/config.ini", "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char* eq = strchr(line, '=');
        if (!eq || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
        *eq = 0;
        std::string k(line);
        std::string v(eq + 1);
        while (!v.empty() && (v.back() == '\n' || v.back() == '\r')) v.pop_back();
        g_values[k] = v;
    }
    fclose(f);
}

static void SaveIni() {
    FILE* f = fopen("sdmc:/config/4IFIR/config.ini", "w");
    if (!f) return;
    fprintf(f, "[values]\n");
    for (auto& kv : g_values)
        fprintf(f, "%s=%s\n", kv.first.c_str(), kv.second.c_str());
    fclose(f);
}

static void ApplyToService() {
    // TODO: IPC 逆向确认后接入
}

// ---------------- UI ----------------
class MainScreen : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto* frame = new tsl::elm::OverlayFrame("4IFIR", "中文配置");
        auto* list  = new tsl::elm::List();

        for (const auto& s : kSettings) {
            auto* item = new tsl::elm::ListItem(s.label);
            std::string val = g_values.count(s.key) ? g_values.at(s.key) : "0";
            item->setValue(val);

            const char* key = s.key;
            int mn = s.min, mx = s.max, st = s.step;

            item->setClickListener([key, mn, mx, st](u64 keys) -> bool {
                if (keys & HidNpadButton_A) {
                    int cur = 0;
                    if (g_values.count(key))
                        cur = std::atoi(g_values.at(key).c_str());
                    cur += st;
                    if (cur > mx) cur = mn;
                    g_values[key] = std::to_string(cur);
                    SaveIni();
                    ApplyToService();
                    tsl::changeTo<MainScreen>();
                    return true;
                }
                return false;
            });

            list->addItem(item);
        }

        frame->setContent(list);
        return frame;
    }
};

class MyOverlay : public tsl::Overlay {
public:
    virtual std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return std::make_unique<MainScreen>();
    }
};

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    // 字体加载：待确认 libtesla 真实 API 后启用
    // 参考 CI 日志中"探测 libtesla 字体 API"步骤的输出
    // tsl::gfx::Font::loadFromMemory(font_ttf, font_ttf_len);
    (void)font_ttf;
    (void)font_ttf_len;

    LoadIni();
    return tsl::loop<MyOverlay>(argc, argv);
}
