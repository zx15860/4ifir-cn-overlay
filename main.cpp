// 4ifir-cn-overlay — 4IFIR 中文界面 overlay（libtesla）
//
// UI 客户端：直读直写 /config/4IFIR/config.ini
// 中文字体由 libtesla 自动加载系统简中共享字体，无需内嵌字体文件。

#include <tesla/tesla.hpp>

#include <switch.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <memory>

// ---------------- 配置项定义 ----------------
struct Setting {
    const char* key;
    const char* label;
    int min, max, step;
};

static const std::vector<Setting> kSettings = {
    // 充电与电源
    {"charging_current",       "充电电流限制 (mA)", 500, 3000, 100},
    {"battery_capacity_scale", "电池容量缩放 (%)",  50,  100, 5},
    {"battery_capacity_auto",  "电池容量自动",      0,   1,   1},
    {"home_led_brightness",    "HOME LED 亮度",     0,   8,   1},
    // 频率调节器
    {"governor_experimental",  "实验性频率调节器",   0,   6,   1},
    {"governor_vrr_smooth",    "VRR 平滑",          0,   1,   1},
    {"alt_brightness",         "备用亮度",          0,   1,   1},
    // 显示
    {"prism_enabled",          "PRISM 已启用",      0,   1,   1},
    {"prism_mode",             "PRISM 模式",        0,   6,   1},
    {"color_mode",             "颜色模式",          0,   4,   1},
    {"glossiness",             "光泽度",            0,   100, 5},
    {"transparency",           "透明度",            0,   100, 5},
    {"background",             "背景色",            0,   0,   0},
    // 内存与 EMC
    {"emc_solver",             "EMC 求解器",        0,   2,   1},
    {"i2c_mode",               "I2C 模式",          0,   3,   1},
    // 系统
    {"watchdog",               "看门狗",            0,   3,   1},
};

// ---------------- INI 读写 ----------------
static std::map<std::string, std::string> g_values;

static void LoadIni() {
    FILE* f = fopen("sdmc:/config/4IFIR/config.ini", "r");
    if (!f) return;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == ';' || line[0] == '#' || line[0] == '[' ||
            line[0] == '\n' || line[0] == '\r')
            continue;

        char* eq = strchr(line, '=');
        if (!eq) continue;

        *eq = '\0';
        std::string k(line);
        std::string v(eq + 1);

        while (!v.empty() && (v.back() == '\n' || v.back() == '\r'))
            v.pop_back();
        while (!k.empty() && (k.back() == ' ' || k.back() == '\t'))
            k.pop_back();

        if (!k.empty())
            g_values[k] = v;
    }
    fclose(f);
}

static void SaveIni() {
    FILE* f = fopen("sdmc:/config/4IFIR/config.ini", "w");
    if (!f) return;

    fprintf(f, "[values]\n");
    for (const auto& kv : g_values)
        fprintf(f, "%s=%s\n", kv.first.c_str(), kv.second.c_str());
    fclose(f);
}

// ---------------- IPC 到 "4ifir" 服务 ----------------
// 服务名 "4ifir"，命令族含 IpcSetConfigValues / IpcGetConfigValues 等 16 条。
// 请求码与请求体结构待 Ghidra/IDA 确认，当前仅落盘 config.ini，
// 重启后由 4ifir 服务自行读取生效。
static void ApplyToService() {
    // TODO: 逆向确认后接入
}

// ---------------- UI ----------------
class MainScreen : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto* frame = new tsl::elm::OverlayFrame("4IFIR-CN", "中文配置 v2");
        auto* list  = new tsl::elm::List();

        for (const auto& s : kSettings) {
            auto* item = new tsl::elm::ListItem(s.label);

            std::string val = g_values.count(s.key) ? g_values.at(s.key) : "0";
            item->setValue(val);

            const char* key = s.key;
            const int mn = s.min;
            const int mx = s.max;
            const int st = s.step;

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

    LoadIni();
    return tsl::loop<MyOverlay>(argc, argv);
}
