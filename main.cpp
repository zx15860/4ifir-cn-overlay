// 4ifir-cn-overlay — 4IFIR 中文界面 overlay（libtesla）
// 架构：UI 客户端，连接后台 "4ifir" 服务（Horizon-OC 系）做实时控制，
//       并直读直写 /config/4IFIR/config.ini。平替原版 4IFIR.ovl 的中文界面。
//
// 编译：需 devkitPro + devkitARM + libtesla（见同目录 Makefile / README）。
// 依赖：libtesla（Tesla overlay 框架），libnx（系统调用 / IPC）。
//
// IPC 逆向结论（2026-12-18）：
//   - 服务名 "4ifir"，通过 smGetService + svcConnectToPort 建立会话
//   - IPC 命令族（命令名已从二进制字符串表确认）：
//     IpcGetConfigValues / IpcSetConfigValues / IpcGetProfiles /
//     IpcSetProfiles / IpcSetOverride / IpcSetMemTimings / IpcSetEnabled /
//     IpcGetFrequencyTable / IpcGetCurrentContext /
//     IpcSetBatteryChargingDisabledOverride / IpcGetBatteryChargingDisabledOverride /
//     IpcSourceProbeStart / IpcSourceProbeGetStatus / IpcSourceProbeCancel /
//     IpcSetTitleFpsBadass / IpcGetTitleFpsBadass
//   - 配置直读直写 /config/4IFIR/config.ini（[values] 段）+ magnum.ini（CPU 频率表）
//   - 数值请求码与请求体结构需 Ghidra/IDA 反汇编确认（非标准 NRO 格式，
//     capstone 离线搜索未果——二进制有 16 字节自定义前缀 + NRO0@0x10）
//   - 通信可能含 shared memory 通道（"shmemMap"/"ATTACH" 字符串佐证）

#include <tesla/tesla.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <map>

// ---------------- 配置项定义（键 → 中文标签） ----------------
struct Setting {
    const char* key;      // config.ini 键
    const char* label;    // 中文标签
    int min, max, step;   // 数值范围（用于滑块）
};

static const std::vector<Setting> kSettings = {
    // --- 充电与电源 ---
    {"charging_current",      "充电电流限制 (mA)", 500, 3000, 100},
    {"battery_capacity_scale","电池容量缩放 (%)", 50,  100, 5},
    {"battery_capacity_auto", "电池容量自动",     0,   1,   1},
    {"home_led_brightness",   "HOME LED 亮度",    0,   8,   1},
    // --- 频率调节器 ---
    {"governor_experimental", "实验性频率调节器",   0,   6,   1},
    {"governor_vrr_smooth",   "VRR 平滑",         0,   1,   1},
    {"alt_brightness",        "备用亮度",         0,   1,   1},
    // --- 显示 ---
    {"prism_enabled",         "PRISM 已启用",     0,   1,   1},
    {"prism_mode",            "PRISM 模式",       0,   6,   1},
    {"color_mode",            "颜色模式",         0,   4,   1},
    {"glossiness",            "光泽度",           0,   100, 5},
    {"transparency",          "透明度",           0,   100, 5},
    {"background",            "背景色",           0,   0,   0},  // hex 色值
    // --- 内存与 EMC ---
    {"emc_solver",            "EMC 求解器",       0,   2,   1},
    {"i2c_mode",              "I2C 模式",         0,   3,   1},
    // --- 系统 ---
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

// ---------------- IPC 到 "4ifir" 服务 ----------------
// 已确认：服务名 "4ifir"，IPC 命令族 13 条（见文件头注释）。
// 通信方式：smGetService("4ifir") → svcConnectToPort → IPC 请求/回复
//          可能含 shared memory 通道（shmemMap/ATTACH）。
//
// 数值请求码逆向状态：
//   命令名已从二进制字符串表确认，但每条命令的数值请求码（x0 参数）
//   与请求体结构未能从离线反汇编中取得。原因是：
//   1. 4IFIR.ovl 使用非标准 NRO 格式（16 字节自定义前缀 + NRO0@0x10）
//   2. text 段内未找到 SVC #108（svcSendRequest）——可能通过 wrapper 函数
//      或 shared memory 通知机制间接调用
//   3. ADRP+ADD / MOVZ+MOVK 字符串引用搜索均未命中
//
// 后续方案：用 Ghidra/IDA Pro 加载 4IFIR.ovl（需先修复 NRO 头为标准格式），
//          定位 IPC 分发表后填入下方数值码。
static void ApplyToService() {
    // TODO: 逆向确认后接入
    //   auto sess = smGetService("4ifir");
    //   sendRequest(sess, IPC_GET_CONFIG_VALUES, &g_values, ...);
    //   sendRequest(sess, IPC_SET_CONFIG_VALUES, &g_values, ...);
}

// ---------------- UI ----------------
class MainScreen : public tsl::Gui::OverlayFrame {
public:
    MainScreen() : tsl::Gui::OverlayFrame("4IFIR 中文", "中文补丁设置") {
        auto list = std::make_shared<tsl::Gui::List>();
        for (size_t i = 0; i < kSettings.size(); ++i) {
            const Setting& s = kSettings[i];
            int val = 0;
            auto it = g_values.find(s.key);
            if (it != g_values.end()) val = atoi(it->second.c_str());
            char buf[64];
            snprintf(buf, sizeof(buf), "%s: %d", s.label, val);
            auto item = std::make_shared<tsl::Gui::Button>(buf);
            item->set_clicked_callback([this, s, val]() {
                auto slider = std::make_shared<tsl::Gui::Slider>(s.min, s.max, s.step, val);
                slider->set_label(s.label);
                auto apply = std::make_shared<tsl::Gui::Button>("保存");
                apply->set_clicked_callback([this, s, slider]() {
                    g_values[s.key] = std::to_string(slider->value());
                    ApplyToService();
                    SaveIni();
                    this->close();
                });
                auto frame = std::make_shared<tsl::Gui::OverlayFrame>(s.label, "");
                frame->append(slider);
                frame->append(apply);
                this->push(frame);
            });
            list->append(item);
        }
        this->append(list);
    }
};
class MyOverlay : public tsl::Overlay {
public:
    MyOverlay() : tsl::Overlay("4IFIR 中文", "1.0.0") {
        this->setInitialScreen(std::make_shared<MainScreen>());
    }
};

int main(int argc, char** argv) {
    (void)argc; (void)argv;
    LoadIni();
    return tsl::loop<MyOverlay>(argc, argv);
}
