#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <switch.h>
#include <string>
#include <fstream>
#include <sys/stat.h>

// ==================== 配置结构 ====================
struct Config {
    int chargeCurrent   = 1500;
    int chargeLimit     = 100;
    int chargeMode      = 0;
    int brightnessCurve = 2;
    int colorTemp       = 50;
    bool eyeCare        = false;
    int perfMode        = 2;
    int tempLimit       = 85;
    int fanCurve        = 1;
};

static Config g_config;
static const char* CONFIG_PATH = "sdmc:/config/4ifir-cn.ini";

// ==================== 工具函数 ====================

// 无异常整数解析（编译开启了 -fno-exceptions）
static bool ParseInt(const std::string &s, int &out) {
    int val = 0;
    bool ok = false;
    bool neg = false;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '-' && !ok) { neg = true; continue; }
        if (c >= '0' && c <= '9') { val = val * 10 + (c - '0'); ok = true; }
        else break;
    }
    if (!ok) return false;
    out = neg ? -val : val;
    return true;
}

static int CycleValue(int cur, int minV, int maxV, int step) {
    int v = cur + step;
    if (v > maxV) v = minV;
    if (v < minV) v = maxV;
    return v;
}

// ==================== INI 保存 ====================
static void SaveIni() {
    mkdir("sdmc:/config", 0777);
    std::ofstream f(CONFIG_PATH);
    if (!f) return;
    f << "[charge]\n"
      << "current=" << g_config.chargeCurrent << "\n"
      << "limit="   << g_config.chargeLimit   << "\n"
      << "mode="    << g_config.chargeMode    << "\n";
    f << "[display]\n"
      << "brightness=" << g_config.brightnessCurve << "\n"
      << "colortemp="  << g_config.colorTemp       << "\n"
      << "eyecare="    << (g_config.eyeCare ? 1 : 0) << "\n";
    f << "[performance]\n"
      << "mode="      << g_config.perfMode  << "\n"
      << "templimit=" << g_config.tempLimit << "\n"
      << "fan="       << g_config.fanCurve  << "\n";
}

// ==================== INI 读取 ====================
static void LoadIni() {
    std::ifstream f(CONFIG_PATH);
    if (!f) return;
    std::string line, section;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (line[0] == '[') {
            section = line.substr(1, line.size() - 2);
            continue;
        }
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key  = line.substr(0, eq);
        std::string vstr = line.substr(eq + 1);

        int val = 0;
        if (!ParseInt(vstr, val)) continue;

        if (section == "charge") {
            if (key == "current")        g_config.chargeCurrent = val;
            else if (key == "limit")     g_config.chargeLimit   = val;
            else if (key == "mode")      g_config.chargeMode    = val;
        } else if (section == "display") {
            if (key == "brightness")     g_config.brightnessCurve = val;
            else if (key == "colortemp") g_config.colorTemp     = val;
            else if (key == "eyecare")   g_config.eyeCare = (val != 0);
        } else if (section == "performance") {
            if (key == "mode")           g_config.perfMode    = val;
            else if (key == "templimit") g_config.tempLimit   = val;
            else if (key == "fan")       g_config.fanCurve    = val;
        }
    }
}

// ==================== 子菜单：电源与充电 ====================
class ChargeGui : public tsl::Gui {
private:
    tsl::elm::ListItem *m_itemCurrent = nullptr;
    tsl::elm::ListItem *m_itemLimit   = nullptr;

public:
    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "电源与充电");
        auto list  = new tsl::elm::List();

        // 充电电流
        m_itemCurrent = new tsl::elm::ListItem("充电电流");
        m_itemCurrent->setValue(std::to_string(g_config.chargeCurrent) + " mA");
        m_itemCurrent->setClickListener([this](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.chargeCurrent = CycleValue(g_config.chargeCurrent, 500, 3000, 100);
                m_itemCurrent->setValue(std::to_string(g_config.chargeCurrent) + " mA");
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(m_itemCurrent);

        // 充电上限
        m_itemLimit = new tsl::elm::ListItem("充电上限");
        m_itemLimit->setValue(std::to_string(g_config.chargeLimit) + " %");
        m_itemLimit->setClickListener([this](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.chargeLimit = CycleValue(g_config.chargeLimit, 80, 100, 5);
                m_itemLimit->setValue(std::to_string(g_config.chargeLimit) + " %");
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(m_itemLimit);

        // 充电模式（注意：barMode 是局部变量，必须显式捕获）
        auto *barMode = new tsl::elm::TrackBar("充电模式");
        barMode->setProgress(g_config.chargeMode);
        barMode->setClickListener([this, barMode](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.chargeMode = CycleValue(g_config.chargeMode, 0, 3, 1);
                barMode->setProgress(g_config.chargeMode);
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(barMode);

        frame->setContent(list);
        return frame;
    }
};

// ==================== 子菜单：屏幕与显示 ====================
class DisplayGui : public tsl::Gui {
private:
    tsl::elm::ListItem *m_itemBrightness = nullptr;
    tsl::elm::ListItem *m_itemColorTemp  = nullptr;

    static const char* brightnessName(int i) {
        static const char* names[] = { "柔和", "标准", "明亮", "鲜艳", "户外" };
        return (i >= 0 && i < 5) ? names[i] : names[1];
    }

public:
    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "屏幕与显示");
        auto list  = new tsl::elm::List();

        // 亮度曲线
        m_itemBrightness = new tsl::elm::ListItem("亮度曲线");
        m_itemBrightness->setValue(brightnessName(g_config.brightnessCurve));
        m_itemBrightness->setClickListener([this](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.brightnessCurve = (g_config.brightnessCurve + 1) % 5;
                m_itemBrightness->setValue(brightnessName(g_config.brightnessCurve));
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(m_itemBrightness);

        // 色温
        m_itemColorTemp = new tsl::elm::ListItem("色温");
        m_itemColorTemp->setValue(std::to_string(g_config.colorTemp));
        m_itemColorTemp->setClickListener([this](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.colorTemp = CycleValue(g_config.colorTemp, 0, 100, 10);
                m_itemColorTemp->setValue(std::to_string(g_config.colorTemp));
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(m_itemColorTemp);

        // 护眼模式
        auto *toggle = new tsl::elm::ToggleListItem("护眼模式", g_config.eyeCare);
        toggle->setStateChangedListener([this](bool state) {
            g_config.eyeCare = state;
            SaveIni();
        });
        list->addItem(toggle);

        frame->setContent(list);
        return frame;
    }
};

// ==================== 子菜单：性能与散热 ====================
class PerfGui : public tsl::Gui {
private:
    tsl::elm::ListItem *m_itemTemp = nullptr;

public:
    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "性能与散热");
        auto list  = new tsl::elm::List();

        // 温度上限
        m_itemTemp = new tsl::elm::ListItem("温度上限");
        m_itemTemp->setValue(std::to_string(g_config.tempLimit) + " C");
        m_itemTemp->setClickListener([this](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.tempLimit = CycleValue(g_config.tempLimit, 60, 95, 5);
                m_itemTemp->setValue(std::to_string(g_config.tempLimit) + " C");
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(m_itemTemp);

        // 风扇曲线（注意：fanBar 是局部变量，必须显式捕获）
        auto *fanBar = new tsl::elm::TrackBar("风扇曲线");
        fanBar->setProgress(g_config.fanCurve);
        fanBar->setClickListener([this, fanBar](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                g_config.fanCurve = CycleValue(g_config.fanCurve, 0, 4, 1);
                fanBar->setProgress(g_config.fanCurve);
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(fanBar);

        frame->setContent(list);
        return frame;
    }
};

// ==================== 主菜单 ====================
class MainMenu : public tsl::Gui {
public:
    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "主菜单");
        auto list  = new tsl::elm::List();

        auto *itemCharge = new tsl::elm::ListItem("电源与充电");
        itemCharge->setClickListener([](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                tsl::changeTo<ChargeGui>();
                return true;
            }
            return false;
        });
        list->addItem(itemCharge);

        auto *itemDisplay = new tsl::elm::ListItem("屏幕与显示");
        itemDisplay->setClickListener([](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                tsl::changeTo<DisplayGui>();
                return true;
            }
            return false;
        });
        list->addItem(itemDisplay);

        auto *itemPerf = new tsl::elm::ListItem("性能与散热");
        itemPerf->setClickListener([](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                tsl::changeTo<PerfGui>();
                return true;
            }
            return false;
        });
        list->addItem(itemPerf);

        auto *itemSave = new tsl::elm::ListItem("保存配置");
        itemSave->setClickListener([](u64 keys) -> bool {
            if (keys & HidNpadButton_A) {
                SaveIni();
                return true;
            }
            return false;
        });
        list->addItem(itemSave);

        frame->setContent(list);
        return frame;
    }
};

// ==================== Overlay 入口 ====================
class MyApp : public tsl::Overlay {
public:
    void initServices() override { LoadIni(); }
    void exitServices() override { }
    void onShow() override { }
    void onHide() override { SaveIni(); }

    std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return initially<MainMenu>();
    }
};

int main(int argc, char** argv) {
    return tsl::loop<MyApp>(argc, argv);
}
