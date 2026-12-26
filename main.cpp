#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <switch.h>
#include <string>
#include <fstream>
#include <sys/stat.h>

// ============ 配置结构 ============
struct Config {
    int chargeCurrent = 1500;
    int chargeLimit = 100;
    int chargeMode = 0;
    int brightnessCurve = 2;
    int colorTemp = 50;
    bool eyeCare = false;
    int colorMode = 0;
    int perfMode = 2;
    int tempLimit = 85;
    int fanCurve = 1;
    int memTiming = 1;
    int i2cMode = 0;
    int watchdog = 1;
};

Config g_config;
const char* CONFIG_PATH = "sdmc:/config/4ifir-cn.ini";

// ============ INI 读写 ============
void SaveIni() {
    mkdir("sdmc:/config", 0777);
    std::ofstream f(CONFIG_PATH);
    if (!f) return;
    f << "[charge]\ncurrent=" << g_config.chargeCurrent << "\nlimit=" << g_config.chargeLimit << "\nmode=" << g_config.chargeMode << "\n";
    f << "[display]\nbrightness=" << g_config.brightnessCurve << "\ncolortemp=" << g_config.colorTemp << "\neyecare=" << (g_config.eyeCare ? 1 : 0) << "\ncolormode=" << g_config.colorMode << "\n";
    f << "[performance]\nmode=" << g_config.perfMode << "\ntemplimit=" << g_config.tempLimit << "\nfan=" << g_config.fanCurve << "\n";
    f << "[advanced]\nmemtiming=" << g_config.memTiming << "\ni2c=" << g_config.i2cMode << "\nwatchdog=" << g_config.watchdog << "\n";
}

void LoadIni() {
    std::ifstream f(CONFIG_PATH);
    if (!f) return;
    std::string line, section;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (line[0] == '[') { section = line.substr(1, line.size() - 2); continue; }
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        int val = std::stoi(line.substr(eq + 1));
        
        if (section == "charge") {
            if (key == "current") g_config.chargeCurrent = val;
            else if (key == "limit") g_config.chargeLimit = val;
            else if (key == "mode") g_config.chargeMode = val;
        } else if (section == "display") {
            if (key == "brightness") g_config.brightnessCurve = val;
            else if (key == "colortemp") g_config.colorTemp = val;
            else if (key == "eyecare") g_config.eyeCare = (val != 0);
            else if (key == "colormode") g_config.colorMode = val;
        } else if (section == "performance") {
            if (key == "mode") g_config.perfMode = val;
            else if (key == "templimit") g_config.tempLimit = val;
            else if (key == "fan") g_config.fanCurve = val;
        } else if (section == "advanced") {
            if (key == "memtiming") g_config.memTiming = val;
            else if (key == "i2c") g_config.i2cMode = val;
            else if (key == "watchdog") g_config.watchdog = val;
        }
    }
}

int CycleValue(int cur, int min, int max, int step, bool forward) {
    int v = forward ? cur + step : cur - step;
    if (v > max) v = min;
    if (v < min) v = max;
    return v;
}

// ============ 子菜单：电源与充电 ============
class ChargeGui : public tsl::Gui {
public:
    tsl::elm::ListItem *itemCurrent = nullptr;
    tsl::elm::ListItem *itemLimit = nullptr;
    tsl::elm::TrackBar *barMode = nullptr;

    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "电源与充电");
        auto list = new tsl::elm::List();

        // 充电电流
        itemCurrent = new tsl::elm::ListItem("充电电流");
        itemCurrent->setRightText(std::to_string(g_config.chargeCurrent) + "mA");
        itemCurrent->setOnClickCallback([this](HidNpadButton keys) {
            if (keys & HidNpadButton_A) {
                g_config.chargeCurrent = CycleValue(g_config.chargeCurrent, 500, 3000, 100, true);
                itemCurrent->setRightText(std::to_string(g_config.chargeCurrent) + "mA");
                SaveIni();
            }
        });
        list->addItem(itemCurrent);

        // 充电上限
        itemLimit = new tsl::elm::ListItem("充电上限");
        itemLimit->setRightText(std::to_string(g_config.chargeLimit) + "%");
        itemLimit->setOnClickCallback([this](HidNpadButton keys) {
            if (keys & HidNpadButton_A) {
                g_config.chargeLimit = CycleValue(g_config.chargeLimit, 80, 100, 5, true);
                itemLimit->setRightText(std::to_string(g_config.chargeLimit) + "%");
                SaveIni();
            }
        });
        list->addItem(itemLimit);

        // 充电模式
        list->addItem(new tsl::elm::ListItem("充电模式"));
        barMode = new tsl::elm::TrackBar("模式", { "自动", "标准", "快速", "涓流" });
        barMode->setProgress(g_config.chargeMode);
        barMode->setValueChangedCallback([this](int val) {
            g_config.chargeMode = val;
            SaveIni();
        });
        list->addItem(barMode);

        frame->setContent(list);
        return frame;
    }
};

// ============ 子菜单：屏幕与显示 ============
class DisplayGui : public tsl::Gui {
public:
    tsl::elm::ListItem *itemBrightness = nullptr;
    tsl::elm::ToggleListItem *toggleEyeCare = nullptr;

    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "屏幕与显示");
        auto list = new tsl::elm::List();

        static const char* brightnessNames[] = {"柔和", "标准", "明亮", "鲜艳", "户外"};
        itemBrightness = new tsl::elm::ListItem("亮度曲线");
        itemBrightness->setRightText(brightnessNames[g_config.brightnessCurve]);
        itemBrightness->setOnClickCallback([this](HidNpadButton keys) {
            if (keys & HidNpadButton_A) {
                g_config.brightnessCurve = (g_config.brightnessCurve + 1) % 5;
                itemBrightness->setRightText(brightnessNames[g_config.brightnessCurve]);
                SaveIni();
            }
        });
        list->addItem(itemBrightness);

        toggleEyeCare = new tsl::elm::ToggleListItem("护眼模式", g_config.eyeCare);
        toggleEyeCare->setStateChangedCallback([this](bool state) {
            g_config.eyeCare = state;
            SaveIni();
        });
        list->addItem(toggleEyeCare);

        frame->setContent(list);
        return frame;
    }
};

// ============ 主菜单 ============
class MainMenu : public tsl::Gui {
public:
    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("4IFIR 中文配置", "主菜单");
        auto list = new tsl::elm::List();

        // 使用全局 tsl::changeTo 跳转菜单
        auto addMenu = [](const char* name, auto guiFactory) {
            auto item = new tsl::elm::ListItem(name);
            item->setOnClickCallback([guiFactory](HidNpadButton keys) {
                if (keys & HidNpadButton_A) {
                    tsl::changeTo<decltype(guiFactory())::element_type>(); 
                }
            });
            list->addItem(item);
        };

        addMenu("电源与充电", [] { return std::make_unique<ChargeGui>(); });
        addMenu("屏幕与显示", [] { return std::make_unique<DisplayGui>(); });

        // 保存配置
        auto saveItem = new tsl::elm::ListItem("保存配置");
        saveItem->setOnClickCallback([](HidNpadButton keys) {
            if (keys & HidNpadButton_A) {
                SaveIni();
            }
        });
        list->addItem(saveItem);

        frame->setContent(list);
        return frame;
    }
};

// ============ Overlay 入口 ============
class MyApp : public tsl::Overlay {
public:
    void initServices() override { LoadIni(); }
    void exitServices() override {}
    void onShow() override {}
    void onHide() override { SaveIni(); }

    std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return std::make_unique<MainMenu>();
    }
};

// ============ 导出 ============
int main(int argc, char** argv) {
    return tsl::loop<MyApp>(argc, argv);
