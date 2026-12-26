// 4ifir-cn-overlay — 4IFIR 中文界面 overlay (libtesla)

#define TESLA_INIT_IMPL
#include <tesla/tesla.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <algorithm>

// ------------------------- 配置项定义 -------------------------
struct Setting {
    const char* key;
    const char* label;
    int min, max, step;
};

struct EnumSetting {
    const char* key;
    const char* label;
    std::vector<const char*> options;
};

static const std::vector<Setting> kSettings = {
    {"charging_current",       "充电电流限制 (mA)", 500, 3000, 100},
    {"battery_capacity_scale", "电池容量缩放 (%)",    50,  100,   5},
    {"home_led_brightness",    "HOME LED 亮度",        0,    8,   1},
    {"alt_brightness",         "ALT 亮度",             0,  100,   1},
    {"glossiness",             "光泽度",               0,  100,   5},
    {"transparency",           "透明度",               0,  100,   5},
};

static const std::vector<Setting> kToggles = {
    {"battery_capacity_auto", "电池容量自动",         0, 1, 1},
    {"governor_experimental", "频率调节器（实验性）", 0, 1, 1},
    {"governor_vrr_smooth",   "VRR 平滑过渡",         0, 1, 1},
    {"prism_enabled",         "启用 PRISM",           0, 1, 1},
};

static const std::vector<EnumSetting> kEnums = {
    {"prism_mode", "PRISM 模式", {
        "关闭", "彩虹", "呼吸", "流光", "静态", "随机", "自定义"
    }},
    {"color_mode", "颜色模式", {
        "默认", "暖色", "冷色", "高对比", "护眼"
    }},
    {"emc_solver", "内存时序求解器", {
        "自动", "保守", "激进"
    }},
    {"i2c_mode", "I2C 模式", {
        "自动", "标准", "快速", "高速"
    }},
    {"watchdog", "系统看门狗", {
        "关闭", "低", "中", "高"
    }},
};

// ------------------------- INI 读写 -------------------------
static std::map<std::string, std::string> g_values;

static std::string getVal(const char* key, const char* def = "0") {
    auto it = g_values.find(key);
    return (it != g_values.end()) ? it->second : std::string(def);
}

static void setVal(const char* key, const std::string& v) {
    g_values[key] = v;
}

static void LoadIni() {
    FILE* f = fopen("sdmc:/config/4IFIR/config.ini", "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        char* eq = strchr(line, '=');
        if (!eq || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
        *eq = 0;
        std::string k(line);
        std::string v(eq + 1);
        while (!v.empty() && (v.back() == '\n' || v.back() == '\r')) v.pop_back();
        while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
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
    // auto sess = smGetService("4ifir");
    // sendRequest(sess, IPC_SET_CONFIG_VALUES, &g_values, ...);
}

// ------------------------- UI -------------------------

// 数值调节页
class NumericScreen : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader("充电与电源"));
        addTrackBar(list, kSettings[0]);
        addTrackBar(list, kSettings[1]);
        addTrackBar(list, kSettings[2]);

        list->addItem(new tsl::elm::CategoryHeader("显示"));
        addTrackBar(list, kSettings[3]);
        addTrackBar(list, kSettings[4]);
        addTrackBar(list, kSettings[5]);

        auto root = new tsl::elm::OverlayFrame("4IFIR 设置", "v1.0 · 数值调节");
        root->setContent(list);
        return root;
    }

private:
    void addTrackBar(tsl::elm::List* list, const Setting& s) {
        int val = std::stoi(getVal(s.key, "0"));
        auto* bar = new tsl::elm::TrackBar(s.label);
        bar->setStep(s.step);
        bar->setValue(val);
        bar->setChangeListener([this, s](int newVal) {
            setVal(s.key, std::to_string(newVal));
            SaveIni();
        });
        list->addItem(bar);
    }
};

// 开关页
class ToggleScreen : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader("功能开关"));
        for (auto& t : kToggles) {
            bool on = getVal(t.key, "0") != "0";
            auto* toggle = new tsl::elm::ToggleListItem(t.label, on);
            toggle->setStateChangedListener([this, t](bool checked) {
                setVal(t.key, checked ? "1" : "0");
                SaveIni();
            });
            list->addItem(toggle);
        }

        auto root = new tsl::elm::OverlayFrame("4IFIR 设置", "v1.0 · 功能开关");
        root->setContent(list);
        return root;
    }
};

// 枚举选择页
class EnumScreen : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader("模式选择"));
        for (size_t i = 0; i < kEnums.size(); i++) {
            const auto& e = kEnums[i];
            int cur = std::stoi(getVal(e.key, "0"));
            if (cur < 0 || cur >= (int)e.options.size()) cur = 0;

            auto* entry = new tsl::elm::ListItem(e.label, e.options[cur]);
            entry->setClickListener([this, i, cur](u64 keys) -> bool {
                if (keys & tsl::INPUT_BUTTON_A) {
                    const auto& en = kEnums[i];
                    int next = (cur + 1) % (int)en.options.size();
                    setVal(en.key, std::to_string(next));
                    SaveIni();
                    tsl::changeTo<EnumScreen>();
                    return true;
                }
                return false;
            });
            list->addItem(entry);
        }

        auto root = new tsl::elm::OverlayFrame("4IFIR 设置", "v1.0 · 模式选择");
        root->setContent(list);
        return root;
    }
};

// 主菜单
class MainScreen : public tsl::Gui {
public:
    virtual tsl::elm::Element* createUI() override {
        auto list = new tsl::elm::List();

        list->addItem(new tsl::elm::CategoryHeader("设置分类"));

        auto* m1 = new tsl::elm::ListItem("数值调节");
        m1->setClickListener([](u64 keys) -> bool {
            if (keys & tsl::INPUT_BUTTON_A) {
                tsl::changeTo<NumericScreen>();
                return true;
            }
            return false;
        });
        list->addItem(m1);

        auto* m2 = new tsl::elm::ListItem("功能开关");
        m2->setClickListener([](u64 keys) -> bool {
            if (keys & tsl::INPUT_BUTTON_A) {
                tsl::changeTo<ToggleScreen>();
                return true;
            }
            return false;
        });
        list->addItem(m2);

        auto* m3 = new tsl::elm::ListItem("模式选择");
        m3->setClickListener([](u64 keys) -> bool {
            if (keys & tsl::INPUT_BUTTON_A) {
                tsl::changeTo<EnumScreen>();
                return true;
            }
            return false;
        });
        list->addItem(m3);

        list->addItem(new tsl::elm::CategoryHeader("操作"));

        auto* save = new tsl::elm::ListItem("保存并应用");
        save->setClickListener([](u64 keys) -> bool {
            if (keys & tsl::INPUT_BUTTON_A) {
                SaveIni();
                ApplyToService();
                tsl::changeTo<MainScreen>();
                return true;
            }
            return false;
        });
        list->addItem(save);

        auto* reset = new tsl::elm::ListItem("恢复默认值");
        reset->setClickListener([](u64 keys) -> bool {
            if (keys & tsl::INPUT_BUTTON_A) {
                g_values.clear();
                SaveIni();
                tsl::changeTo<MainScreen>();
                return true;
            }
            return false;
        });
        list->addItem(reset);

        auto root = new tsl::elm::OverlayFrame("4IFIR 中文界面", "v1.0 · 主菜单");
        root->setContent(list);
        return root;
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
