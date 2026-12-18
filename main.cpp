#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <cstdarg>
#include <vector>
#include <utility>
#include <map>

namespace mrw {

constexpr uint32_t HUD_CTRL_MAGIC   = 0x4D525748u; // 'MRWH'
constexpr uint32_t HUD_CTRL_VERSION = 1u;
constexpr const char* HUD_CTRL_MAP_NAME = "Local\\MRW_HudCtrl_v1";

struct HudControlShared {
    uint32_t magic;
    uint32_t version;
    volatile uint32_t trainerPid;
    volatile uint32_t trainerShowBars;
    volatile uint32_t trainerShowDmg;
    volatile uint32_t gamePid;
    volatile uint32_t gameHeartbeatMs;
};

} // namespace mrw

// =========================================================================
// Verified MRW_CHS.exe (x86, ImageBase 0x00400000) Memory Map
// =========================================================================
namespace addr {
    constexpr uint32_t SIG_CHECK          = 0x00419C70; // CGameSaveData ctor (unhooked): 57 6A 54 8D 7E 04
    constexpr uint32_t PTR_APP            = 0x0068FAF4; // CGameApplication*
    constexpr uint32_t PTR_SYS            = 0x0068FB3C; // Engine/System obj* (pageId at +0x1328)

    // Focus-loss auto-pause addresses
    constexpr uint32_t PATCH_ACTIVATEAPP  = 0x00414F61; // 2B: 74 57 (je 0x414fba) <-> 90 90 (nop; nop)
    constexpr uint32_t PATCH_ONLOSTFOCUS  = 0x004272C0; // 1B: 55 (push ebp)       <-> C3    (ret)
    constexpr uint32_t FLAG_APP_ACTIVE    = 0x005EB14F; // uint8 g_bAppActive (1=active)

    // Victory / settlement skip patch (CPageGame state 7: skip NextBattleState when livingEnemies == 0)
    constexpr uint32_t PATCH_NO_SETTLE    = 0x00468191; // 6B: 0F 85 9D 09 00 00 (jne) <-> E9 9E 09 00 00 90 (jmp; nop)

    // Static Active SaveData (0x0068E048, size 0x69C) — auto-saved to SaveData.dat
    constexpr uint32_t SAVE_UNLOCKED_STAGE = 0x0068E054; // int32 (1..180)
    constexpr uint32_t SAVE_STAGE_STARS    = 0x0068E058; // int32[150] (0..3)
    constexpr uint32_t SAVE_PARTS          = 0x0068E2B0; // int32 Gears/Parts (cap 999,990)
    constexpr uint32_t SAVE_CARD_SLOTS     = 0x0068E2D8; // int32 Card slots (2..10; World 2/3/4 require >= 6/7/8)
    constexpr uint32_t SAVE_ROBOTS_UNLOCK  = 0x0068E2E0; // uint8[40] (0=locked, 1=unlocked)
    constexpr uint32_t SAVE_ROBOTS_UPGRADE = 0x0068E308; // uint8[40] (0=locked, 1=available/upgraded)
    constexpr uint32_t SAVE_ROBOTS_COUNT   = 0x0068E340; // int32 total unlocked robots count (0..40)
    constexpr uint32_t SAVE_SHOP_TABLE     = 0x0068E3D0; // { int32 purchased, int32 unlocked }[20] (items 0..13)
    constexpr uint32_t SAVE_MODE_FLAGS     = 0x0068E5B0; // uint8[8] (+0=Shop@8, +1=@12, +3=@10, +5=Lab@53, +6=@160, +7=@170)

    // CGameApplication offsets
    constexpr uint32_t APP_PAGE_GAME      = 0x192A4; // CPageGame*
    constexpr uint32_t APP_CURR_STAGE     = 0x192E0; // int32 (1..180)
    constexpr uint32_t APP_WIN_WIDTH      = 0x1320;  // int32 current client width used by mouse scaling
    constexpr uint32_t APP_WIN_HEIGHT     = 0x1324;  // int32 current client height used by mouse scaling

    // Engine/System offsets
    constexpr uint32_t SYS_PAGE_ID        = 0x1328;  // int32 (3 = CPageGame / in battle)

    // CPageGame offsets
    constexpr uint32_t PG_LIVES           = 0x3028;  // int32 current base lives
    constexpr uint32_t PG_MAX_LIVES       = 0x302C;  // int32 max base lives
    constexpr uint32_t PG_ENERGY          = 0x3030;  // int32 in-battle Crystals / Energy (cap 9990)
    constexpr uint32_t PG_WAVE_TIMER      = 0x3034;  // int32 remaining wave frames (60fps)
    constexpr uint32_t PG_WAVE_TOTAL      = 0x3038;  // int32 total stage wave frames (60fps)
    constexpr uint32_t PG_WAVE_WEIGHTS    = 0x306C;  // float[8] big wave enemy spawn weights
    constexpr uint32_t PG_WAVE_WEIGHT_INC = 0x308C;  // float[8] per-wave weight increment
    constexpr uint32_t PG_NORMAL_WEIGHTS  = 0x30AC;  // float[8] normal enemy spawn weights
    constexpr uint32_t PG_NORMAL_WEIGHT_INC = 0x30CC; // float[8] normal weight increment
    constexpr uint32_t PG_NORMAL_TOT_W    = 0x30EC;  // int32 sum of normal weights
    constexpr uint32_t PG_WAVE_TOT_W      = 0x30F0;  // int32 sum of big wave weights
    constexpr uint32_t PG_NORMAL_START_S  = 0x30F4;  // int32 first normal spawn second
    constexpr uint32_t PG_WAVE_START_S    = 0x30F8;  // int32 first big wave second
    constexpr uint32_t PG_NORMAL_INTV_S   = 0x30FC;  // int32 normal spawn interval seconds
    constexpr uint32_t PG_WAVE_INTV_S     = 0x3100;  // int32 big wave interval seconds
    constexpr uint32_t PG_WAVE_COUNT      = 0x3104;  // int32 enemies spawned per big wave
    constexpr uint32_t PG_WAVE_COUNT_INC  = 0x3108;  // int32 extra enemies added per wave
    constexpr uint32_t PG_WAVE_COUNT_MAX  = 0x310C;  // int32 max enemies per wave cap
    constexpr uint32_t PG_WAVE_SIGN_TIMES = 0x3114;  // int32[20] progress bar skull timestamps (elapsed frames)
    constexpr uint32_t PG_WAVE_SIGN_COUNT = 0x3164;  // int32 number of skull markers (0..20)
    constexpr uint32_t PG_FINAL_WAVE_FLAG = 0x318C;  // uint8 whether remainingFrames==1 triggers final wave
    constexpr uint32_t PG_BATTLE_STATE    = 0x33D8;  // int32 (7=fighting, 8=settlement, 9=victory/lose)
    constexpr uint32_t PG_DECK_PAIRS      = 0x43FC;  // { int32 robotId, int32 cdProgress }[10]
    constexpr uint32_t PG_DECK_STATS      = 0x4484;  // SRobotStat[10] (stride 0x58, card_cd at +0x28)
    constexpr uint32_t PG_ENEMY_STATS     = 0x4A5C;  // SRobotStat[8] (stride 0x58, id at +0x00, maxHp at +0x14)
    constexpr uint32_t PG_DECK_SLOT_COUNT = 0x4D20;  // int32 (1..10)
    constexpr uint32_t PG_ENEMY_TYPE_CNT  = 0x4D24;  // int32 (0..8) preloaded enemy types in stage
    constexpr uint32_t PG_LIVING_ENEMIES  = 0x4D2C;  // int32 living enemy counter
    constexpr uint32_t PG_NORMAL_CURSOR   = 0x4D40;  // int32 PickNormalEnemy round-robin cursor
    constexpr uint32_t PG_WAVE_CURSOR     = 0x4D44;  // int32 PickWaveEnemy round-robin cursor
    constexpr uint32_t PG_ROBOT_LIST_HEAD = 0x845C;  // std::list<CCom_GameRobot> sentinel*

    // CCom_GameRobot offsets (embedded at std::list::_Node + 8)
    constexpr uint32_t NODE_VALUE_OFF     = 0x08;
    constexpr uint32_t ROBOT_HP           = 0x2EC;   // int32 current HP
    constexpr uint32_t ROBOT_MAX_HP       = 0x38C;   // int32 max HP
    constexpr uint32_t ROBOT_TEAM         = 0x37C;   // int32 (0=player, 1=enemy)

    constexpr int32_t MAX_ENERGY_SAFE     = 9990;    // 0x2706 native cap
    constexpr int32_t MAX_PARTS_SAFE      = 999990;  // 0xF4236 native cap
    constexpr int32_t MAX_STAGE_ID        = 180;
}

static const wchar_t* getEnemyNameZh(int32_t id) {
    switch (id) {
        case 1000: return L"粉碎机";
        case 1001: return L"侦察机";
        case 1002: return L"重型粉碎机";
        case 1003: return L"喷气机";
        case 1004: return L"独轮机";
        case 1005: return L"运输车";
        case 1006: return L"钻地机";
        case 1007: return L"弹跳机";
        case 1008: return L"骑士";
        case 1009: return L"汽油弹飞艇";
        case 1010: return L"火箭车";
        case 1011: return L"战斗潜艇";
        case 1012: return L"快速潜艇";
        case 1013: return L"魟鱼";
        case 1014: return L"鼹鼠";
        case 1015: return L"杀手鲸";
        case 1016: return L"炮艇";
        case 1017: return L"超级战机";
        case 1018: return L"水上突击艇";
        case 1019: return L"幽灵";
        case 1020: return L"收割者";
        case 1021: return L"巨型粉碎机";
        case 1022: return L"爆破坦克";
        case 1023: return L"超级独轮机";
        case 1024: return L"巨人";
        case 1025: return L"定时炸弹";
        case 1026: return L"回转器";
        case 1027: return L"冰霜杀手鲸";
        case 1028: return L"毁灭者";
        case 1029: return L"泰坦";
        case 1030: return L"胶囊舱";
        case 1031: return L"毁灭者·零";
        case 1032: return L"火箭";
        case 1033: return L"装甲剑鱼";
        default:   return L"未知敌军";
    }
}

static const wchar_t* getPlayerRobotNameZh(int32_t id) {
    switch (id) {
        case 0:  return L"聚变器";
        case 1:  return L"枪手";
        case 2:  return L"加农炮";
        case 3:  return L"拦截器";
        case 4:  return L"直升器";
        case 5:  return L"冷冻器";
        case 6:  return L"迷你地雷";
        case 7:  return L"投掷器";
        case 8:  return L"喷焰器";
        case 9:  return L"战士";
        case 10: return L"声呐";
        case 11: return L"悬浮器";
        case 12: return L"旋镖器";
        case 13: return L"气泡器";
        case 14: return L"迷你炸弹";
        case 15: return L"潜水器";
        case 16: return L"蜘蛛";
        case 17: return L"浸没器";
        case 18: return L"导弹器";
        case 19: return L"雪球器";
        case 20: return L"风暴器";
        case 21: return L"水手";
        case 22: return L"修理器";
        case 23: return L"漂浮器";
        case 24: return L"D.猎枪手";
        case 25: return L"电击器";
        case 26: return L"原子器";
        case 27: return L"阻滞器";
        case 28: return L"等离子器";
        case 29: return L"测绘器";
        case 30: return L"狙击手";
        case 31: return L"锤子";
        case 32: return L"回收器";
        case 33: return L"迷你磁铁";
        case 34: return L"制造器";
        case 35: return L"聚变老爹";
        case 36: return L"制造老妈";
        case 37: return L"机枪手";
        case 38: return L"迫击炮";
        case 39: return L"移除器";
        default: return L"未知单位";
    }
}

#pragma pack(push, 1)
struct SRobotStat {
    int32_t id;
    int32_t team;
    int32_t move_type;
    int32_t role;
    int32_t level;
    int32_t max_hp;
    int32_t action_interval;
    float   move_speed;
    int32_t special_20;
    uint8_t targetable;
    uint8_t pad_25[3];
    int32_t card_cooldown;
    int32_t energy_cost;
    int32_t reserved_30[6];
    int32_t weapon_id;
    int32_t attack_range_4c;
    int32_t flag_50;
    int32_t flag_54;
};
#pragma pack(pop)
static_assert(sizeof(SRobotStat) == 0x58, "SRobotStat must be 88 bytes");

// =========================================================================
// Control & Hotkey IDs
// =========================================================================
enum ControlId {
    IDC_STATUS_LABEL       = 1001,
    IDC_CHK_TOPMOST        = 1002,
    IDC_TAB_MAIN           = 1003,
    IDC_LOG_LABEL          = 1004,
    IDC_CHK_NO_BG_PAUSE    = 1005,

    // Tab 0: Resources & Stage Skip
    IDC_VAL_ENERGY         = 1010,
    IDC_EDIT_ENERGY        = 1011,
    IDC_BTN_SET_ENERGY     = 1012,
    IDC_BTN_ADD_ENERGY     = 1013,
    IDC_CHK_LOCK_ENERGY    = 1014,

    IDC_VAL_PARTS          = 1020,
    IDC_EDIT_PARTS         = 1021,
    IDC_BTN_SET_PARTS      = 1022,
    IDC_BTN_ADD_PARTS      = 1023,
    IDC_BTN_MAX_PARTS      = 1024,

    IDC_VAL_STAGE_INFO     = 1030,
    IDC_BTN_INSTANT_WIN    = 1031,
    IDC_EDIT_UNLOCK_STAGE  = 1032,
    IDC_BTN_UNLOCK_STAGE   = 1033,
    IDC_BTN_UNLOCK_ALL     = 1034,
    IDC_BTN_UNLOCK_ROBOTS  = 1035,
    IDC_EDIT_SLOTS         = 1036,
    IDC_BTN_SET_SLOTS      = 1037,
    IDC_BTN_REPAIR_SAVE    = 1038,

    // Tab 1: Battle Assists
    IDC_CHK_NO_COOLDOWN    = 1040,
    IDC_CHK_GOD_BASE       = 1041,
    IDC_BTN_KILL_ENEMIES   = 1042,

    // Tab 1: Wave & Enemy Spawn Controls
    IDC_VAL_WAVE_INFO      = 1050,
    IDC_BTN_NEXT_WAVE      = 1051,
    IDC_BTN_FINAL_WAVE     = 1052,
    IDC_CHK_PAUSE_SPAWN    = 1053,
    IDC_CHK_NO_SETTLE      = 1054,
    IDC_COMBO_ENEMY        = 1058,
    IDC_EDIT_SPAWN_NUM     = 1059,
    IDC_BTN_SPAWN_ENEMY    = 1060,
    IDC_BTN_SPAWN_3        = 1061,
    IDC_BTN_SPAWN_5        = 1062,

    // Tab 3: Mini-Game Helper
    IDC_VAL_MG_STATUS      = 1070,
    IDC_COMBO_MINIGAME     = 1071,
    IDC_BTN_APPLY_MINIGAME = 1072,
    IDC_BTN_RESTORE_STAGE  = 1073,

    // Tab 4: Stage Difficulty
    IDC_VAL_DIFF_INFO      = 1080,
    IDC_EDIT_STAGE_LEN     = 1081,
    IDC_EDIT_WAVE_NUM      = 1082,
    IDC_BTN_APPLY_LEN_WAVE = 1083,
    IDC_BTN_LEN_1X         = 1084,
    IDC_BTN_LEN_15X        = 1085,
    IDC_BTN_LEN_2X         = 1086,
    IDC_BTN_LEN_3X         = 1087,
    IDC_EDIT_DIFF_WCNT     = 1088,
    IDC_EDIT_DIFF_WINC     = 1089,
    IDC_EDIT_DIFF_NINTV    = 1090,
    IDC_EDIT_DIFF_WMAX     = 1106,
    IDC_BTN_APPLY_SPAWN    = 1091,
    IDC_EDIT_HP_PCT        = 1092,
    IDC_BTN_APPLY_HP       = 1093,
    IDC_BTN_HP_50          = 1094,
    IDC_BTN_HP_100         = 1095,
    IDC_BTN_HP_150         = 1096,
    IDC_BTN_HP_200         = 1097,
    IDC_BTN_HP_300         = 1098,
    IDC_CHK_AUTO_DIFF      = 1099,
    IDC_BTN_APPLY_ALL_DIFF = 1100,
    IDC_BTN_RESET_DIFF     = 1101,

    // Mini Window Controls
    IDC_CHK_GAME_MINI      = 1102,
    IDC_BTN_TRAINER_MINI   = 1103,
    IDC_MINI_STATUS        = 1104,
    IDC_BTN_MINI_RESTORE   = 1105,

    // In-Game Overlay HUD toggles
    IDC_CHK_HUD_BARS       = 1120,
    IDC_CHK_HUD_DMG        = 1121,

    // Tab 4: Enemy Spawn Weight Controls
    IDC_VAL_WT_INFO        = 1130,
    IDC_BTN_WT_APPLY       = 1131,
    IDC_BTN_WT_RESET       = 1133,
    IDC_LBL_WT_BASE        = 1140, // +0..7
    IDC_EDIT_WT_BASE       = 1150, // +0..7 (normal)
    IDC_EDIT_WT_NINC_BASE  = 1190, // +0..7 (normal inc)
    IDC_EDIT_WT_WAVE_BASE  = 1180, // +0..7 (big wave)
    IDC_EDIT_WT_WINC_BASE  = 1200, // +0..7 (big wave inc)

    // Player Unit Editor Controls
    IDC_VAL_PUNIT_INFO     = 1210,
    IDC_COMBO_PUNIT        = 1211,
    IDC_EDIT_PUNIT_HP      = 1212,
    IDC_EDIT_PUNIT_COST    = 1213,
    IDC_EDIT_PUNIT_CD      = 1214,
    IDC_EDIT_PUNIT_INTV    = 1215,
    IDC_COMBO_PUNIT_MOVE   = 1216,
    IDC_EDIT_PUNIT_WEP     = 1217,
    IDC_BTN_PUNIT_APPLY    = 1218,
    IDC_BTN_PUNIT_RESET    = 1219,
    IDC_BTN_PUNIT_RESETALL = 1220,
    IDC_CHK_PUNIT_AUTO     = 1221,

    // Enemy Unit Editor Controls
    IDC_VAL_EUNIT_INFO     = 1230,
    IDC_COMBO_EUNIT        = 1231,
    IDC_EDIT_EUNIT_HP      = 1232,
    IDC_EDIT_EUNIT_INTV    = 1233,
    IDC_EDIT_EUNIT_SPEED   = 1234,
    IDC_EDIT_EUNIT_RANGE   = 1235,
    IDC_COMBO_EUNIT_MOVE   = 1236,
    IDC_EDIT_EUNIT_WEP     = 1237,
    IDC_BTN_EUNIT_APPLY    = 1238,
    IDC_BTN_EUNIT_RESET    = 1239,
    IDC_BTN_EUNIT_RESETALL = 1240,
    IDC_CHK_EUNIT_AUTO     = 1241,
};

enum HotkeyId {
    HK_LOCK_ENERGY  = 1, // F6
    HK_INSTANT_WIN  = 2, // F7
    HK_NO_COOLDOWN  = 3, // F8
    HK_GOD_BASE     = 4, // F9
    HK_KILL_ENEMIES = 5, // F10
    HK_GAME_MINI    = 6, // F4
    HK_TRAINER_MINI = 7, // F5
};

constexpr UINT_PTR TIMER_POLL_ID = 1;
constexpr UINT_PTR TIMER_HUD_ID  = 2;

// =========================================================================
// Process Memory Helper
// =========================================================================
class GameProcess {
public:
    HANDLE hProc = nullptr;
    DWORD  pid   = 0;

    ~GameProcess() { detach(); }

    void detach() {
        if (hProc) {
            CloseHandle(hProc);
            hProc = nullptr;
        }
        pid = 0;
    }

    bool isAlive() {
        if (!hProc) return false;
        DWORD exitCode = 0;
        if (!GetExitCodeProcess(hProc, &exitCode) || exitCode != STILL_ACTIVE) {
            detach();
            return false;
        }
        return true;
    }

    bool tryAttach() {
        if (isAlive()) return true;

        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;

        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        DWORD foundPid = 0;

        if (Process32FirstW(snap, &pe)) {
            do {
                if (_wcsicmp(pe.szExeFile, L"MRW_CHS.exe") == 0) {
                    foundPid = pe.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);

        if (foundPid == 0) return false;

        HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION, FALSE, foundPid);
        if (!h) return false;

        // Verify executable signature at 0x00419C70 (CGameSaveData ctor, untouched by dsound.dll)
        uint8_t sig[6] = {};
        SIZE_T nRead = 0;
        if (!ReadProcessMemory(h, reinterpret_cast<LPCVOID>(addr::SIG_CHECK), sig, 6, &nRead) || nRead != 6) {
            CloseHandle(h);
            return false;
        }
        static const uint8_t expected[6] = { 0x57, 0x6A, 0x54, 0x8D, 0x7E, 0x04 };
        if (std::memcmp(sig, expected, 6) != 0) {
            CloseHandle(h);
            return false;
        }

        hProc = h;
        pid = foundPid;
        return true;
    }

    template <typename T>
    bool read(uint32_t va, T& out) const {
        if (!hProc || va < 0x10000) return false;
        SIZE_T nRead = 0;
        return ReadProcessMemory(hProc, reinterpret_cast<LPCVOID>(va), &out, sizeof(T), &nRead) && nRead == sizeof(T);
    }

    bool readBytes(uint32_t va, void* buf, size_t len) const {
        if (!hProc || va < 0x10000) return false;
        SIZE_T nRead = 0;
        return ReadProcessMemory(hProc, reinterpret_cast<LPCVOID>(va), buf, len, &nRead) && nRead == len;
    }

    template <typename T>
    bool write(uint32_t va, const T& val) const {
        if (!hProc || va < 0x10000) return false;
        SIZE_T nWritten = 0;
        return WriteProcessMemory(hProc, reinterpret_cast<LPVOID>(va), &val, sizeof(T), &nWritten) && nWritten == sizeof(T);
    }

    bool writeBytes(uint32_t va, const void* buf, size_t len) const {
        if (!hProc || va < 0x10000) return false;
        SIZE_T nWritten = 0;
        return WriteProcessMemory(hProc, reinterpret_cast<LPVOID>(va), buf, len, &nWritten) && nWritten == len;
    }

    bool patchCodeBytes(uint32_t va, const void* buf, size_t len) const {
        if (!hProc || va < 0x10000) return false;
        DWORD oldProt = 0;
        if (!VirtualProtectEx(hProc, reinterpret_cast<LPVOID>(va), len, PAGE_EXECUTE_READWRITE, &oldProt)) {
            return false;
        }
        SIZE_T nWritten = 0;
        bool ok = WriteProcessMemory(hProc, reinterpret_cast<LPVOID>(va), buf, len, &nWritten) && nWritten == len;
        if (ok) {
            FlushInstructionCache(hProc, reinterpret_cast<LPCVOID>(va), len);
        }
        DWORD dummy = 0;
        VirtualProtectEx(hProc, reinterpret_cast<LPVOID>(va), len, oldProt, &dummy);
        return ok;
    }
};

// =========================================================================
// Live Snapshot & Manual Spawn State
// =========================================================================
struct StageEnemyEntry {
    int     slotIdx = 0;
    int32_t id      = 0;
    int32_t maxHp   = 0;
};

struct GameSnapshot {
    bool     attached      = false;
    bool     inBattle      = false;
    uint32_t appPtr        = 0;
    uint32_t pageGamePtr   = 0;
    int32_t  pageId        = -1;
    int32_t  battleState   = -1;
    int32_t  currStage     = 0;
    int32_t  unlockedStage = 0;
    int32_t  cardSlots     = 0;
    uint8_t  shopUnlocked  = 0;
    int32_t  energy        = 0;
    int32_t  parts         = 0;
    int32_t  lives         = 0;
    int32_t  maxLives      = 0;
    int32_t  waveTimer     = 0;
    int32_t  waveTotal     = 0;
    int32_t  normalStartS  = 0;
    int32_t  waveStartS    = 0;
    int32_t  normalIntvS   = 0;
    int32_t  waveIntvS     = 0;
    int32_t  waveCount     = 0;
    int32_t  waveCountInc  = 0;
    int32_t  waveCountMax  = 0;
    uint8_t  finalWaveFlag = 1;
    int32_t  livingEnemies = 0;
    std::vector<StageEnemyEntry> stageEnemies;
    std::vector<std::pair<int, SRobotStat>> deckUnits;
    std::vector<std::pair<int, SRobotStat>> enemyUnits;
};

struct StageBaseline {
    bool     valid             = false;
    uint32_t pageGamePtr       = 0;
    int32_t  stageId           = 0;
    int32_t  waveTotal         = 0;
    int32_t  normalStartS      = 0;
    int32_t  waveStartS        = 0;
    int32_t  normalIntvS       = 0;
    int32_t  waveIntvS         = 0;
    int32_t  waveCount         = 0;
    int32_t  waveCountInc      = 0;
    int32_t  waveCountMax      = 0;
    uint8_t  finalWaveFlag     = 1;
    int32_t  enemyCount        = 0;
    int32_t  enemyMaxHp[8]     = {};
    float    normalWeights[8]  = {};
    float    normalWeightInc[8]= {};
    int32_t  normalTotW        = 0;
    float    waveWeights[8]    = {};
    float    waveWeightInc[8]  = {};
    int32_t  waveTotW          = 0;
    int32_t  waveSignTimes[20] = {};
    int32_t  waveSignCount     = 0;
    int32_t  curHpPct          = 100;
    bool     autoApplied       = false;
    int32_t  deckCount         = 0;
    SRobotStat deckStats[10]   = {};
    SRobotStat enemyStats[8]   = {};
    bool     unitsAutoApplied  = false;
};

struct ManualSpawnJob {
    bool     active           = false;
    uint32_t pageGamePtr      = 0;
    int      slotIdx          = 0;
    int32_t  enemyId          = 0;
    int      remaining        = 0;
    int      spawned          = 0;
    int32_t  triggerRemFrames = 0;
    int      waitTicks        = 0;

    float    savedWeights[8]  = {};
    int32_t  savedTotW        = 0;
    int32_t  savedCursor      = 0;
    int32_t  savedNormalStart = 0;
    int32_t  savedWaveStart   = 0;
    int32_t  savedNormalIntv  = 0;
    int32_t  savedRemFrames   = 0;
};

struct PauseSpawnState {
    bool     enabled          = false;
    uint32_t pageGamePtr      = 0;
    int32_t  savedNormalStart = 0;
    int32_t  savedWaveStart   = 0;
    int32_t  frozenRemFrames  = 0;
};

static GameProcess     g_game;
static GameSnapshot    g_snap;
static ManualSpawnJob  g_spawnJob;
static PauseSpawnState g_pauseSpawn;
static StageBaseline   g_stageBase;

static constexpr int   TAB_COUNT    = 8;
static HWND            g_hwnd       = nullptr;
static HWND            g_tabCtrl    = nullptr;
static HWND            g_tabPanels[TAB_COUNT] = {};
static HFONT           g_fontMain   = nullptr;
static HFONT           g_fontBold   = nullptr;
static HFONT           g_fontTitle  = nullptr;
static HBRUSH          g_brBg       = nullptr;
static HBRUSH          g_brTabBg    = nullptr;

static int             g_activeTab       = 0;
static bool            g_lockEnergy      = false;
static bool            g_noCooldown      = false;
static bool            g_godBase         = false;
static bool            g_autoDiff        = false;
static bool            g_noBgPauseSynced = false;
static bool            g_noSettle        = false;
static bool            g_noSettleSynced  = false;
static bool            g_initFilled      = false;
static int32_t         g_savedBeforeMg   = 0;
static uint32_t        g_lastEnemyListPg = 0;
static int32_t         g_lastEnemyStage  = -1;
static size_t          g_lastEnemyCount  = 0;
static bool            g_diffEditsFilled = false;
static uint32_t        g_lastWeightPg    = 0;
static int32_t         g_lastWeightStage = -1;
static size_t          g_lastWeightCnt   = 0;

// Unit editor state
static bool                         g_autoPlayerUnits  = true;
static bool                         g_autoEnemyUnits   = true;
static std::map<int32_t, SRobotStat> g_playerUnitOverrides;
static std::map<int32_t, SRobotStat> g_enemyUnitOverrides;
static uint32_t                     g_lastPUnitPg      = 0;
static int32_t                      g_lastPUnitStage   = -1;
static size_t                       g_lastPUnitCnt     = 0;
static uint32_t                     g_lastEUnitPg      = 0;
static int32_t                      g_lastEUnitStage   = -1;
static size_t                       g_lastEUnitCnt     = 0;

// Mini window state
static bool                g_trainerMini             = false;
static HWND                g_miniStatus              = nullptr;
static HWND                g_miniRestoreBtn          = nullptr;
static WINDOWPLACEMENT     g_trainerMainPlacement{};
static bool                g_hasTrainerMainPlacement = false;
static std::vector<std::pair<HWND, bool>> g_hiddenForMini;

static bool                g_gameMini                = false;
static HWND                g_gameHwnd                = nullptr;
static WINDOWPLACEMENT     g_gameMainPlacement{};
static bool                g_hasGameMainPlacement    = false;
static uint32_t            g_gameMiniAppPtr          = 0;
static int32_t             g_savedGameWinW           = 0;
static int32_t             g_savedGameWinH           = 0;
static bool                g_hasSavedGameWinDims     = false;

// In-game overlay HUD state (trainer-side click-through layered window)
static bool     g_hudShowBars     = true;
static bool     g_hudShowDmg      = true;
static HWND     g_overlayHwnd     = nullptr;
static bool     g_overlayVisible  = false;
static int      g_overlayX        = 0;
static int      g_overlayY        = 0;
static int      g_overlayW        = 0;
static int      g_overlayH        = 0;

struct HudOverlayUnit {
    uint32_t ptr;
    float    x, y;
    int32_t  hp, maxHp, team, rid;
};
struct HudOverlayFloat {
    float   worldX, worldY;
    int32_t dmg;
    bool    onEnemy;
    bool    killed;
    DWORD   spawnMs;
    float   jitterX, jitterY;
};
static std::vector<HudOverlayUnit> g_hudOverlayUnits;
static std::vector<HudOverlayFloat> g_hudOverlayFloats;
static std::map<uint32_t, int32_t> g_hudPrevHp;
static HANDLE g_hudCtrlMap = nullptr;
static mrw::HudControlShared* g_hudCtrlView = nullptr;
static bool g_hudWasActive = false;
static uint32_t g_hudLastStagePtr = 0;
static uint32_t g_hudFloatCounter = 0;

// Unified control lookup across main window and all tab panels
static HWND findCtrl(int id) {
    HWND h = GetDlgItem(g_hwnd, id);
    if (h) return h;
    for (int t = 0; t < TAB_COUNT; ++t) {
        if (g_tabPanels[t]) {
            h = GetDlgItem(g_tabPanels[t], id);
            if (h) return h;
        }
    }
    return nullptr;
}

static void setCtrlText(int id, const wchar_t* text) {
    HWND h = findCtrl(id);
    if (h) SetWindowTextW(h, text);
}

static void setCtrlCheck(int id, bool checked) {
    HWND h = findCtrl(id);
    if (h) SendMessageW(h, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
}

static bool getCtrlCheck(int id) {
    HWND h = findCtrl(id);
    return h && (SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED);
}

static void setLog(const wchar_t* msg) {
    setCtrlText(IDC_LOG_LABEL, msg);
}

static float readFloatFromEdit(int id, float fallback) {
    HWND h = findCtrl(id);
    if (!h) return fallback;
    wchar_t buf[64] = {};
    GetWindowTextW(h, buf, 63);
    if (buf[0] == 0) return fallback;
    wchar_t* endPtr = nullptr;
    float v = wcstof(buf, &endPtr);
    if (endPtr == buf) return fallback;
    return v;
}

static int32_t readIntFromEdit(int id, int32_t fallback) {
    HWND h = findCtrl(id);
    if (!h) return fallback;
    wchar_t buf[64] = {};
    GetWindowTextW(h, buf, 63);
    if (buf[0] == 0) return fallback;
    wchar_t* endPtr = nullptr;
    long v = wcstol(buf, &endPtr, 10);
    if (endPtr == buf) return fallback;
    return static_cast<int32_t>(v);
}

static void switchTab(int tabIdx) {
    if (tabIdx < 0 || tabIdx >= TAB_COUNT) return;
    g_activeTab = tabIdx;
    for (int t = 0; t < TAB_COUNT; ++t) {
        if (g_tabPanels[t]) {
            ShowWindow(g_tabPanels[t], (t == tabIdx) ? SW_SHOW : SW_HIDE);
        }
    }
}

static void cancelManualSpawn(bool restoreMemory) {
    if (!g_spawnJob.active) return;
    if (restoreMemory && g_game.isAlive() && g_spawnJob.pageGamePtr == g_snap.pageGamePtr && g_snap.inBattle) {
        uint32_t pg = g_spawnJob.pageGamePtr;
        g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHTS, g_spawnJob.savedWeights, sizeof(g_spawnJob.savedWeights));
        g_game.write(pg + addr::PG_NORMAL_TOT_W, g_spawnJob.savedTotW);
        g_game.write(pg + addr::PG_NORMAL_CURSOR, g_spawnJob.savedCursor);
        g_game.write(pg + addr::PG_NORMAL_INTV_S, g_spawnJob.savedNormalIntv);
        if (g_pauseSpawn.enabled && g_pauseSpawn.pageGamePtr == pg) {
            int32_t bigSec = 99999;
            g_game.write(pg + addr::PG_NORMAL_START_S, bigSec);
            g_game.write(pg + addr::PG_WAVE_START_S, bigSec);
            g_game.write(pg + addr::PG_WAVE_TIMER, g_pauseSpawn.frozenRemFrames);
        } else {
            g_game.write(pg + addr::PG_NORMAL_START_S, g_spawnJob.savedNormalStart);
            g_game.write(pg + addr::PG_WAVE_START_S, g_spawnJob.savedWaveStart);
            g_game.write(pg + addr::PG_WAVE_TIMER, g_spawnJob.savedRemFrames);
        }
    }
    g_spawnJob = ManualSpawnJob{};
}

static void refreshSnapshot() {
    g_snap = GameSnapshot{};
    if (!g_game.tryAttach()) {
        g_initFilled = false;
        g_noBgPauseSynced = false;
        g_noSettleSynced = false;
        g_noSettle = false;
        g_pauseSpawn.pageGamePtr = 0;
        g_gameMini = false;
        g_hasGameMainPlacement = false;
        g_gameHwnd = nullptr;
        g_gameMiniAppPtr = 0;
        g_hasSavedGameWinDims = false;
        if (HWND chkGame = findCtrl(IDC_CHK_GAME_MINI)) {
            setCtrlCheck(IDC_CHK_GAME_MINI, false);
        }
        cancelManualSpawn(false);
        return;
    }
    g_snap.attached = true;

    g_game.read(addr::SAVE_PARTS, g_snap.parts);
    g_game.read(addr::SAVE_UNLOCKED_STAGE, g_snap.unlockedStage);
    g_game.read(addr::SAVE_CARD_SLOTS, g_snap.cardSlots);
    g_game.read(addr::SAVE_MODE_FLAGS, g_snap.shopUnlocked);

    uint32_t sysPtr = 0;
    if (g_game.read(addr::PTR_SYS, sysPtr) && sysPtr > 0x10000) {
        g_game.read(sysPtr + addr::SYS_PAGE_ID, g_snap.pageId);
    }

    if (g_game.read(addr::PTR_APP, g_snap.appPtr) && g_snap.appPtr > 0x10000) {
        g_game.read(g_snap.appPtr + addr::APP_CURR_STAGE, g_snap.currStage);
        g_game.read(g_snap.appPtr + addr::APP_PAGE_GAME, g_snap.pageGamePtr);
    }

    if (g_snap.pageId == 3 && g_snap.pageGamePtr > 0x10000) {
        g_snap.inBattle = true;
        uint32_t pg = g_snap.pageGamePtr;
        g_game.read(pg + addr::PG_ENERGY, g_snap.energy);
        g_game.read(pg + addr::PG_LIVES, g_snap.lives);
        g_game.read(pg + addr::PG_MAX_LIVES, g_snap.maxLives);
        g_game.read(pg + addr::PG_WAVE_TIMER, g_snap.waveTimer);
        g_game.read(pg + addr::PG_WAVE_TOTAL, g_snap.waveTotal);
        g_game.read(pg + addr::PG_NORMAL_START_S, g_snap.normalStartS);
        g_game.read(pg + addr::PG_WAVE_START_S, g_snap.waveStartS);
        g_game.read(pg + addr::PG_NORMAL_INTV_S, g_snap.normalIntvS);
        g_game.read(pg + addr::PG_WAVE_INTV_S, g_snap.waveIntvS);
        g_game.read(pg + addr::PG_WAVE_COUNT, g_snap.waveCount);
        g_game.read(pg + addr::PG_WAVE_COUNT_INC, g_snap.waveCountInc);
        g_game.read(pg + addr::PG_WAVE_COUNT_MAX, g_snap.waveCountMax);
        g_game.read(pg + addr::PG_FINAL_WAVE_FLAG, g_snap.finalWaveFlag);
        g_game.read(pg + addr::PG_BATTLE_STATE, g_snap.battleState);
        g_game.read(pg + addr::PG_LIVING_ENEMIES, g_snap.livingEnemies);

        int32_t typeCnt = 0;
        if (g_game.read(pg + addr::PG_ENEMY_TYPE_CNT, typeCnt)) {
            if (typeCnt < 0) typeCnt = 0;
            if (typeCnt > 8) typeCnt = 8;
            for (int k = 0; k < typeCnt; ++k) {
                uint32_t statBase = pg + addr::PG_ENEMY_STATS + static_cast<uint32_t>(k * 0x58);
                SRobotStat st{};
                if (g_game.read(statBase, st) && st.id >= 1000 && st.id != 1032) {
                    g_snap.stageEnemies.push_back({k, st.id, st.max_hp});
                    g_snap.enemyUnits.push_back({k, st});
                }
            }
        }

        int32_t deckCnt = 0;
        if (g_game.read(pg + addr::PG_DECK_SLOT_COUNT, deckCnt)) {
            if (deckCnt < 0) deckCnt = 0;
            if (deckCnt > 10) deckCnt = 10;
            for (int k = 0; k < deckCnt; ++k) {
                uint32_t statBase = pg + addr::PG_DECK_STATS + static_cast<uint32_t>(k * 0x58);
                SRobotStat st{};
                if (g_game.read(statBase, st) && st.id >= 0 && st.id < 40) {
                    g_snap.deckUnits.push_back({k, st});
                }
            }
        }

        // Capture stage baseline once per battle load
        if (g_snap.waveTotal > 0 &&
            (!g_stageBase.valid || g_stageBase.pageGamePtr != pg || g_stageBase.stageId != g_snap.currStage)) {
            g_stageBase = StageBaseline{};
            g_stageBase.valid         = true;
            g_stageBase.pageGamePtr   = pg;
            g_stageBase.stageId       = g_snap.currStage;
            g_stageBase.waveTotal     = g_snap.waveTotal;
            g_stageBase.normalStartS  = g_snap.normalStartS;
            g_stageBase.waveStartS    = g_snap.waveStartS;
            g_stageBase.normalIntvS   = g_snap.normalIntvS;
            g_stageBase.waveIntvS     = g_snap.waveIntvS;
            g_stageBase.waveCount     = g_snap.waveCount;
            g_stageBase.waveCountInc  = g_snap.waveCountInc;
            g_stageBase.waveCountMax  = g_snap.waveCountMax;
            g_stageBase.finalWaveFlag = g_snap.finalWaveFlag;
            g_stageBase.enemyCount    = typeCnt;
            for (int k = 0; k < typeCnt && k < 8; ++k) {
                uint32_t statBase = pg + addr::PG_ENEMY_STATS + static_cast<uint32_t>(k * 0x58);
                g_game.read(statBase, g_stageBase.enemyStats[k]);
                g_stageBase.enemyMaxHp[k] = g_stageBase.enemyStats[k].max_hp;
            }
            g_stageBase.deckCount = deckCnt;
            for (int k = 0; k < deckCnt && k < 10; ++k) {
                uint32_t statBase = pg + addr::PG_DECK_STATS + static_cast<uint32_t>(k * 0x58);
                g_game.read(statBase, g_stageBase.deckStats[k]);
            }
            g_game.readBytes(pg + addr::PG_NORMAL_WEIGHTS, g_stageBase.normalWeights, sizeof(g_stageBase.normalWeights));
            g_game.readBytes(pg + addr::PG_NORMAL_WEIGHT_INC, g_stageBase.normalWeightInc, sizeof(g_stageBase.normalWeightInc));
            g_game.read(pg + addr::PG_NORMAL_TOT_W, g_stageBase.normalTotW);
            g_game.readBytes(pg + addr::PG_WAVE_WEIGHTS, g_stageBase.waveWeights, sizeof(g_stageBase.waveWeights));
            g_game.readBytes(pg + addr::PG_WAVE_WEIGHT_INC, g_stageBase.waveWeightInc, sizeof(g_stageBase.waveWeightInc));
            g_game.read(pg + addr::PG_WAVE_TOT_W, g_stageBase.waveTotW);
            g_game.readBytes(pg + addr::PG_WAVE_SIGN_TIMES, g_stageBase.waveSignTimes, sizeof(g_stageBase.waveSignTimes));
            g_game.read(pg + addr::PG_WAVE_SIGN_COUNT, g_stageBase.waveSignCount);
            g_stageBase.curHpPct    = 100;
            g_stageBase.autoApplied = false;
            g_stageBase.unitsAutoApplied = false;
            g_diffEditsFilled       = false;
        } else if (g_stageBase.valid && g_stageBase.pageGamePtr == pg &&
                   g_stageBase.deckCount == 0 && deckCnt > 0 && g_snap.battleState == 7) {
            g_stageBase.deckCount = deckCnt;
            for (int k = 0; k < deckCnt && k < 10; ++k) {
                uint32_t statBase = pg + addr::PG_DECK_STATS + static_cast<uint32_t>(k * 0x58);
                g_game.read(statBase, g_stageBase.deckStats[k]);
            }
        }
    } else {
        g_diffEditsFilled = false;
        g_stageBase.valid = false;
        g_stageBase.pageGamePtr = 0;
        if (g_spawnJob.active) cancelManualSpawn(false);
        if (g_pauseSpawn.enabled) {
            g_pauseSpawn.enabled = false;
            g_pauseSpawn.pageGamePtr = 0;
            setCtrlCheck(IDC_CHK_PAUSE_SPAWN, false);
        }
    }
}

// =========================================================================
// Trainer Actions
// =========================================================================
static int killAllEnemiesInBattle(uint32_t pageGamePtr) {
    uint32_t sentinel = 0;
    if (!g_game.read(pageGamePtr + addr::PG_ROBOT_LIST_HEAD, sentinel) || sentinel < 0x10000) {
        return 0;
    }
    uint32_t node = 0;
    if (!g_game.read(sentinel, node)) return 0;

    int killed = 0;
    int safety = 0;
    while (node != 0 && node != sentinel && safety < 512) {
        safety++;
        uint32_t nextNode = 0;
        if (!g_game.read(node, nextNode)) break;

        uint32_t robotPtr = node + addr::NODE_VALUE_OFF;
        int32_t team = -1;
        int32_t hp = 0;
        if (g_game.read(robotPtr + addr::ROBOT_TEAM, team) &&
            g_game.read(robotPtr + addr::ROBOT_HP, hp)) {
            if (team == 1 && hp > 0) {
                int32_t zero = 0;
                if (g_game.write(robotPtr + addr::ROBOT_HP, zero)) {
                    killed++;
                }
            }
        }
        node = nextNode;
    }
    return killed;
}

static void actionToggleNoBgPause(bool enableNoPause) {
    refreshSnapshot();
    if (!g_snap.attached) {
        setCtrlCheck(IDC_CHK_NO_BG_PAUSE, false);
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }

    if (enableNoPause) {
        const uint8_t retByte = 0xC3;
        const uint8_t nop2[2] = { 0x90, 0x90 };
        const uint8_t one     = 1;
        bool ok1 = g_game.patchCodeBytes(addr::PATCH_ONLOSTFOCUS, &retByte, 1);
        bool ok2 = g_game.patchCodeBytes(addr::PATCH_ACTIVATEAPP, nop2, 2);
        g_game.write(addr::FLAG_APP_ACTIVE, one);
        if (ok1 && ok2) {
            setLog(L"已开启「失焦不暂停」：点击窗口外或操作修改器时游戏将继续后台运行。");
        } else {
            setCtrlCheck(IDC_CHK_NO_BG_PAUSE, false);
            setLog(L"写入「失焦不暂停」补丁失败，请检查权限。");
        }
    } else {
        const uint8_t pushEbp = 0x55;
        const uint8_t jeOrig[2] = { 0x74, 0x57 };
        bool ok1 = g_game.patchCodeBytes(addr::PATCH_ONLOSTFOCUS, &pushEbp, 1);
        bool ok2 = g_game.patchCodeBytes(addr::PATCH_ACTIVATEAPP, jeOrig, 2);
        if (ok1 && ok2) {
            setLog(L"已关闭「失焦不暂停」：恢复默认（点击窗口外自动暂停）。");
        } else {
            setLog(L"恢复失焦暂停原字节失败。");
        }
    }
}

static void actionToggleNoSettle(bool enableNoSettle, bool silent = false) {
    refreshSnapshot();
    if (!g_snap.attached) {
        g_noSettle = false;
        setCtrlCheck(IDC_CHK_NO_SETTLE, false);
        if (!silent) setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }

    if (enableNoSettle) {
        const uint8_t jmpPatch[6] = { 0xE9, 0x9E, 0x09, 0x00, 0x00, 0x90 };
        if (g_game.patchCodeBytes(addr::PATCH_NO_SETTLE, jmpPatch, sizeof(jmpPatch))) {
            g_noSettle = true;
            if (!silent) setLog(L"已开启「保持关卡不结算」：打完最后一波后将停留在战斗中，取消勾选即结算。");
        } else {
            g_noSettle = false;
            setCtrlCheck(IDC_CHK_NO_SETTLE, false);
            if (!silent) setLog(L"写入「保持关卡不结算」补丁失败，请检查权限。");
        }
    } else {
        const uint8_t origJne[6] = { 0x0F, 0x85, 0x9D, 0x09, 0x00, 0x00 };
        if (g_game.patchCodeBytes(addr::PATCH_NO_SETTLE, origJne, sizeof(origJne))) {
            g_noSettle = false;
            if (!silent) setLog(L"已关闭「保持关卡不结算」：恢复自动结算（若最后一波已清空将立即结算）。");
        } else {
            if (!silent) setLog(L"恢复自动结算原字节失败。");
        }
    }
}

static void actionSetEnergy(int32_t val) {
    if (!g_snap.attached || !g_snap.inBattle) {
        setLog(L"提示：请先进入战斗关卡后再修改局内水晶。");
        return;
    }
    if (val < 0) val = 0;
    if (val > addr::MAX_ENERGY_SAFE) val = addr::MAX_ENERGY_SAFE;
    if (g_game.write(g_snap.pageGamePtr + addr::PG_ENERGY, val)) {
        wchar_t msg[128];
        swprintf(msg, 128, L"已将局内水晶修改为 %d。", val);
        setLog(msg);
    } else {
        setLog(L"写入水晶失败，请检查权限（若游戏以管理员运行，请也用管理员打开修改器）。");
    }
}

static void actionSetParts(int32_t val) {
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    if (val < 0) val = 0;
    if (val > addr::MAX_PARTS_SAFE) val = addr::MAX_PARTS_SAFE;
    if (g_game.write(addr::SAVE_PARTS, val)) {
        wchar_t msg[160];
        swprintf(msg, 160, L"已将齿轮数量修改为 %d（过关/消费/退出游戏后自动保存）。", val);
        setLog(msg);
    } else {
        setLog(L"写入齿轮失败，请检查进程权限。");
    }
}

static void actionInstantWin() {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle) {
        setLog(L"提示：一键跳关需在战斗关卡内使用。");
        return;
    }
    if (g_snap.battleState != 7) {
        wchar_t msg[128];
        swprintf(msg, 128, L"当前战斗状态 (%d) 非进行中（请等待开场动画结束或已在结算画面）。", g_snap.battleState);
        setLog(msg);
        return;
    }

    cancelManualSpawn(true);
    if (g_pauseSpawn.enabled) {
        g_pauseSpawn.enabled = false;
        setCtrlCheck(IDC_CHK_PAUSE_SPAWN, false);
    }
    if (g_noSettle) {
        actionToggleNoSettle(false, true);
        setCtrlCheck(IDC_CHK_NO_SETTLE, false);
    }

    int32_t targetLives = (g_snap.maxLives > 0) ? g_snap.maxLives : 3;
    g_game.write(g_snap.pageGamePtr + addr::PG_LIVES, targetLives);

    int32_t zero = 0;
    g_game.write(g_snap.pageGamePtr + addr::PG_WAVE_TIMER, zero);

    int killed = killAllEnemiesInBattle(g_snap.pageGamePtr);
    g_game.write(g_snap.pageGamePtr + addr::PG_LIVING_ENEMIES, zero);

    wchar_t msg[160];
    swprintf(msg, 160, L"已触发第 %d 关原生三星过关（清敌 %d 个）！等待结算弹出下一关。", g_snap.currStage, killed);
    setLog(msg);
}

static void actionKillEnemies() {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle) {
        setLog(L"提示：清屏秒敌需在战斗关卡内使用。");
        return;
    }
    int killed = killAllEnemiesInBattle(g_snap.pageGamePtr);
    wchar_t msg[128];
    swprintf(msg, 128, L"已清空当前屏幕 %d 个敌方单位。", killed);
    setLog(msg);
}

static void syncSaveMilestonesForStage(int32_t stageId, bool fullUnlock = false) {
    uint8_t flags[8] = {};
    g_game.readBytes(addr::SAVE_MODE_FLAGS, flags, sizeof(flags));

    if (stageId >= 9)   flags[0] = 1; // Cleared Stage 8 -> Shop unlocked
    if (stageId >= 11)  flags[3] = 1; // Cleared Stage 10 milestone
    if (stageId >= 13)  flags[1] = 1; // Cleared Stage 12 milestone
    if (stageId > 50 || fullUnlock) {
        for (int i = 0; i < 6; ++i) flags[i] = 1; // Episode 2+ / Lab / Modes
    }
    if (stageId >= 160 || fullUnlock) flags[6] = 1;
    if (stageId >= 170 || fullUnlock) flags[7] = 1;
    g_game.writeBytes(addr::SAVE_MODE_FLAGS, flags, sizeof(flags));

    // Sync exact Shop shelf unlock flags in 0x0068E3D0 (from MRW_CHS.exe 0x489160 table)
    struct ShopUnlockRule { int32_t reqStage; int itemId; };
    static const ShopUnlockRule kShopRules[] = {
        { 3,  2 },  // Clear Stage 2  -> Base Max HP (加生命上限)
        { 5,  1 },  // Clear Stage 4  -> Starting Energy (开局水晶)
        { 9,  0 },  // Clear Stage 8  -> Card Slot Upgrade (卡槽扩容)
        { 9,  3 },  // Clear Stage 8  -> Item 3
        { 15, 6 },  // Clear Stage 14 -> Item 6
        { 19, 7 },  // Clear Stage 18 -> Item 7
        { 23, 8 },  // Clear Stage 22 -> Item 8
        { 29, 9 },  // Clear Stage 28 -> Item 9
        { 33, 4 },  // Clear Stage 32 -> Item 4
        { 39, 5 },  // Clear Stage 38 -> Item 5
        { 43, 10 }, // Clear Stage 42 -> Item 10
        { 49, 11 }, // Clear Stage 48 -> Item 11
        { 62, 12 }, // Clear Stage 61 -> Item 12
        { 72, 13 }, // Clear Stage 71 -> Item 13
    };
    int32_t shopTable[40] = {}; // 20 * { purchased, unlocked }
    if (g_game.readBytes(addr::SAVE_SHOP_TABLE, shopTable, sizeof(shopTable))) {
        bool dirty = false;
        for (const auto& rule : kShopRules) {
            if (fullUnlock || stageId >= rule.reqStage) {
                int idx = rule.itemId * 2 + 1;
                if (shopTable[idx] == 0) {
                    shopTable[idx] = 1;
                    dirty = true;
                }
            }
        }
        if (dirty) {
            g_game.writeBytes(addr::SAVE_SHOP_TABLE, shopTable, sizeof(shopTable));
        }
    }

    int32_t curSlots = 0;
    g_game.read(addr::SAVE_CARD_SLOTS, curSlots);
    int32_t minSlots = curSlots;
    if (stageId >= 6  && minSlots < 5)  minSlots = 5;
    if (stageId >= 11 && minSlots < 6)  minSlots = 6;  // World 2 requires >= 6
    if (stageId >= 21 && minSlots < 7)  minSlots = 7;  // World 3 requires >= 7
    if (stageId >= 31 && minSlots < 8)  minSlots = 8;  // World 4 requires >= 8
    if ((stageId > 50 || fullUnlock) && minSlots < 10) minSlots = 10;
    if (minSlots > curSlots) {
        g_game.write(addr::SAVE_CARD_SLOTS, minSlots);
    }
}

static void actionSetUnlockedStage(int32_t stageId) {
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    if (stageId < 1) stageId = 1;
    if (stageId > addr::MAX_STAGE_ID) stageId = addr::MAX_STAGE_ID;

    if (g_game.write(addr::SAVE_UNLOCKED_STAGE, stageId)) {
        syncSaveMilestonesForStage(stageId, false);
        wchar_t msg[180];
        swprintf(msg, 180, L"已将解锁进度设为第 %d 关，并自动同步商店与卡槽上限（回选关页生效）。", stageId);
        setLog(msg);
    } else {
        setLog(L"写入解锁进度失败。");
    }
}

static void actionUnlockAllStages() {
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    int32_t maxStage = addr::MAX_STAGE_ID;
    bool ok1 = g_game.write(addr::SAVE_UNLOCKED_STAGE, maxStage);
    syncSaveMilestonesForStage(maxStage, true);

    int32_t stars[150] = {};
    if (g_game.readBytes(addr::SAVE_STAGE_STARS, stars, sizeof(stars))) {
        for (int i = 0; i < 150; ++i) {
            if (stars[i] < 3) stars[i] = 3;
        }
        g_game.writeBytes(addr::SAVE_STAGE_STARS, stars, sizeof(stars));
    }

    if (ok1) {
        setLog(L"已解锁全部 180 关、商店、10 卡槽及全模式，重新进入选关页即可任选！");
    } else {
        setLog(L"解锁全关卡写入失败。");
    }
}

static void actionApplyMiniGame() {
    refreshSnapshot();
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    HWND hCombo = findCtrl(IDC_COMBO_MINIGAME);
    int sel = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : 0;
    if (sel < 0 || sel >= 30) sel = 0;

    int32_t mgId = 151 + sel;
    int ep       = (sel / 10) + 1;
    int world    = ((sel % 10) / 2) + 1;
    int stage    = ((sel % 2) == 0) ? 5 : 10;

    // Remember previous main progress once (only if not already on a mini-game)
    if (g_snap.unlockedStage > 0 && g_snap.unlockedStage <= 150) {
        g_savedBeforeMg = g_snap.unlockedStage;
    } else if (g_savedBeforeMg == 0 && g_snap.unlockedStage > 0) {
        g_savedBeforeMg = g_snap.unlockedStage;
    }

    if (g_game.write(addr::SAVE_UNLOCKED_STAGE, mgId)) {
        if (ep > 1) {
            uint8_t flags[6] = {1, 1, 1, 1, 1, 1};
            g_game.writeBytes(addr::SAVE_MODE_FLAGS, flags, sizeof(flags));
        }
        wchar_t msg[200];
        swprintf(msg, 200, L"已设为小游戏 %d：回选关页点「第%d章 %d-%d」即可进入并拿首通奖励！",
                 mgId, ep, world, stage);
        setLog(msg);
    } else {
        setLog(L"写入小游戏进度失败。");
    }
}

static void actionRestoreBeforeMiniGame() {
    refreshSnapshot();
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    if (g_savedBeforeMg <= 0) {
        setLog(L"提示：未记录到切换前的进度，可在「存档解锁」页重新设置关卡。");
        return;
    }
    if (g_game.write(addr::SAVE_UNLOCKED_STAGE, g_savedBeforeMg)) {
        wchar_t msg[160];
        swprintf(msg, 160, L"已将解锁进度恢复为第 %d 关。", g_savedBeforeMg);
        setLog(msg);
    } else {
        setLog(L"恢复进度失败。");
    }
}

static void actionUnlockAllRobots() {
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    uint8_t robots[40];
    std::memset(robots, 1, sizeof(robots));
    bool ok1 = g_game.writeBytes(addr::SAVE_ROBOTS_UNLOCK, robots, sizeof(robots));
    bool ok2 = g_game.writeBytes(addr::SAVE_ROBOTS_UPGRADE, robots, sizeof(robots));
    int32_t count40 = 40;
    g_game.write(addr::SAVE_ROBOTS_COUNT, count40);

    // Ensure free story card slots (up to 5) are not starved by bypassing normal robot unlock triggers
    int32_t curSlots = 0;
    if (g_game.read(addr::SAVE_CARD_SLOTS, curSlots) && curSlots < 5) {
        int32_t five = 5;
        g_game.write(addr::SAVE_CARD_SLOTS, five);
    }

    if (ok1 && ok2) {
        setLog(L"已解锁全部 40 种原版我方机器人（含升级标志与基础 5 卡槽），切界面即生效！");
    } else {
        setLog(L"解锁全部机器人失败。");
    }
}

static void actionSetCardSlots(int32_t slots) {
    if (!g_snap.attached) {
        setLog(L"提示：尚未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    if (slots < 2) slots = 2;
    if (slots > 10) slots = 10;
    if (g_game.write(addr::SAVE_CARD_SLOTS, slots)) {
        wchar_t msg[160];
        swprintf(msg, 160, L"已将出战卡槽上限修改为 %d 格（切界面或过关自动保存到 SaveData.dat）。", slots);
        setLog(msg);
    } else {
        setLog(L"写入卡槽上限失败。");
    }
}

static void actionRepairShopAndSlots() {
    if (!g_snap.attached) {
        setLog(L"未检测到运行中的 MRW_CHS.exe。");
        return;
    }
    int32_t effStage = (g_snap.unlockedStage >= 9) ? g_snap.unlockedStage : 9;
    syncSaveMilestonesForStage(effStage, false);

    int32_t curSlots = 0;
    g_game.read(addr::SAVE_CARD_SLOTS, curSlots);
    wchar_t msg[180];
    swprintf(msg, 180, L"已按当前进度同步商店商品与卡槽上限（当前 %d 格），重新进入商店或选关页生效。", curSlots);
    setLog(msg);
}

// =========================================================================
// Wave & Enemy Spawn Control Actions
// =========================================================================
static void actionTogglePauseSpawn(bool wantPause) {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle) {
        g_pauseSpawn.enabled = false;
        setCtrlCheck(IDC_CHK_PAUSE_SPAWN, false);
        setLog(L"提示：暂停自动刷怪需在战斗关卡内使用。");
        return;
    }
    uint32_t pg = g_snap.pageGamePtr;
    if (wantPause) {
        cancelManualSpawn(true);
        refreshSnapshot();
        g_pauseSpawn.enabled = true;
        g_pauseSpawn.pageGamePtr = pg;
        g_pauseSpawn.savedNormalStart = g_snap.normalStartS;
        g_pauseSpawn.savedWaveStart = g_snap.waveStartS;
        g_pauseSpawn.frozenRemFrames = g_snap.waveTimer;
        int32_t bigSec = 99999;
        g_game.write(pg + addr::PG_NORMAL_START_S, bigSec);
        g_game.write(pg + addr::PG_WAVE_START_S, bigSec);
        setLog(L"已暂停自动刷怪与波次倒计时（手动生成敌人仍可正常使用）。");
    } else {
        if (g_pauseSpawn.enabled && g_pauseSpawn.pageGamePtr == pg) {
            g_game.write(pg + addr::PG_NORMAL_START_S, g_pauseSpawn.savedNormalStart);
            g_game.write(pg + addr::PG_WAVE_START_S, g_pauseSpawn.savedWaveStart);
        }
        g_pauseSpawn.enabled = false;
        g_pauseSpawn.pageGamePtr = 0;
        setLog(L"已恢复自动刷怪与波次倒计时。");
    }
}

static void actionTriggerNextWave(bool forceFinal) {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle || g_snap.battleState != 7) {
        setLog(L"提示：触发波次需在战斗进行中使用。");
        return;
    }
    cancelManualSpawn(true);
    if (g_pauseSpawn.enabled) {
        actionTogglePauseSpawn(false);
        setCtrlCheck(IDC_CHK_PAUSE_SPAWN, false);
    }
    refreshSnapshot();

    uint32_t pg = g_snap.pageGamePtr;
    int32_t T  = g_snap.waveTotal;
    int32_t R  = g_snap.waveTimer;
    int32_t W0 = g_snap.waveStartS * 60;
    int32_t Wi = g_snap.waveIntvS * 60;

    if (T <= 0 || R <= 1) {
        setLog(L"当前关卡已处于波次尾声，无法继续推进下一波。");
        return;
    }

    if (forceFinal || Wi <= 0) {
        uint8_t one = 1;
        int32_t rem = 2;
        g_game.write(pg + addr::PG_FINAL_WAVE_FLAG, one);
        g_game.write(pg + addr::PG_WAVE_TIMER, rem);
        setLog(L"已立即启动「最终大波」！");
        return;
    }

    int32_t E = T - R;
    int32_t E_next = (E < W0) ? W0 : (W0 + ((E - W0) / Wi + 1) * Wi);
    int32_t R_next = T - E_next;
    int32_t minRemForMidWave = static_cast<int32_t>(Wi * 0.35) + 4;

    if (R_next > minRemForMidWave && R_next < R) {
        int32_t target = R_next + 2;
        g_game.write(pg + addr::PG_WAVE_TIMER, target);
        wchar_t msg[160];
        swprintf(msg, 160, L"已立即启动下一大波（预计生成 %d 个敌军）！", g_snap.waveCount);
        setLog(msg);
    } else {
        uint8_t one = 1;
        int32_t rem = 2;
        g_game.write(pg + addr::PG_FINAL_WAVE_FLAG, one);
        g_game.write(pg + addr::PG_WAVE_TIMER, rem);
        setLog(L"本关剩余时间已接近尾声，已直接启动「最终大波」！");
    }
}

static void armNextSingleSpawn() {
    uint32_t pg = g_spawnJob.pageGamePtr;
    float w[8] = {};
    w[g_spawnJob.slotIdx] = 100.0f;
    int32_t totW = 100;
    int32_t cursor = 0;
    int32_t zeroSec = 0;
    int32_t oneSec = 1;
    int32_t bigSec = 99999;

    g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHTS, w, sizeof(w));
    g_game.write(pg + addr::PG_NORMAL_TOT_W, totW);
    g_game.write(pg + addr::PG_NORMAL_CURSOR, cursor);
    g_game.write(pg + addr::PG_NORMAL_START_S, zeroSec);
    g_game.write(pg + addr::PG_NORMAL_INTV_S, oneSec);
    g_game.write(pg + addr::PG_WAVE_START_S, bigSec);

    int32_t armedRem = g_spawnJob.triggerRemFrames + 2;
    g_game.write(pg + addr::PG_WAVE_TIMER, armedRem);
    g_spawnJob.waitTicks = 0;
}

static void actionStartManualSpawn(int count) {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle || g_snap.battleState != 7) {
        setLog(L"提示：手动生成敌人需在战斗进行中使用。");
        return;
    }
    if (g_snap.stageEnemies.empty()) {
        setLog(L"当前关卡未检测到可生成的敌方单位列表。");
        return;
    }
    if (g_spawnJob.active) {
        setLog(L"上一次手动生成尚未结束，请稍候片刻。");
        return;
    }

    HWND hCombo = findCtrl(IDC_COMBO_ENEMY);
    int sel = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : 0;
    if (sel < 0 || sel >= static_cast<int>(g_snap.stageEnemies.size())) sel = 0;

    if (count < 1) count = 1;
    if (count > 20) count = 20;

    uint32_t pg = g_snap.pageGamePtr;
    if (g_snap.waveTotal < 180) {
        setLog(L"当前特殊关卡不支持常规波次刷怪通道。");
        return;
    }

    g_spawnJob = ManualSpawnJob{};
    g_spawnJob.active      = true;
    g_spawnJob.pageGamePtr = pg;
    g_spawnJob.slotIdx     = g_snap.stageEnemies[sel].slotIdx;
    g_spawnJob.enemyId     = g_snap.stageEnemies[sel].id;
    g_spawnJob.remaining   = count;
    g_spawnJob.spawned     = 0;

    g_game.readBytes(pg + addr::PG_NORMAL_WEIGHTS, g_spawnJob.savedWeights, sizeof(g_spawnJob.savedWeights));
    g_game.read(pg + addr::PG_NORMAL_TOT_W, g_spawnJob.savedTotW);
    g_game.read(pg + addr::PG_NORMAL_CURSOR, g_spawnJob.savedCursor);
    g_game.read(pg + addr::PG_NORMAL_START_S, g_spawnJob.savedNormalStart);
    g_game.read(pg + addr::PG_WAVE_START_S, g_spawnJob.savedWaveStart);
    g_game.read(pg + addr::PG_NORMAL_INTV_S, g_spawnJob.savedNormalIntv);
    g_game.read(pg + addr::PG_WAVE_TIMER, g_spawnJob.savedRemFrames);

    int32_t T = g_snap.waveTotal;
    int32_t E = T - g_spawnJob.savedRemFrames;
    int32_t targetSec = (E / 60) + 1;
    if (T - targetSec * 60 < 60) {
        targetSec = (T - 120) / 60;
        if (targetSec < 1) targetSec = 1;
    }
    g_spawnJob.triggerRemFrames = T - targetSec * 60;

    armNextSingleSpawn();

    wchar_t msg[160];
    swprintf(msg, 160, L"正在主线程安全生成 %d 只 [%d %ls] ...",
             count, g_spawnJob.enemyId, getEnemyNameZh(g_spawnJob.enemyId));
    setLog(msg);
}

static void tickManualSpawn() {
    if (!g_spawnJob.active) return;
    if (!g_snap.attached || !g_snap.inBattle || g_snap.pageGamePtr != g_spawnJob.pageGamePtr || g_snap.battleState != 7) {
        cancelManualSpawn(false);
        return;
    }

    g_spawnJob.waitTicks++;
    if (g_snap.waveTimer <= g_spawnJob.triggerRemFrames) {
        g_spawnJob.spawned++;
        g_spawnJob.remaining--;
        if (g_spawnJob.remaining > 0) {
            armNextSingleSpawn();
        } else {
            int32_t eid = g_spawnJob.enemyId;
            int totalSpawned = g_spawnJob.spawned;
            cancelManualSpawn(true);
            wchar_t msg[160];
            swprintf(msg, 160, L"已成功生成 %d 只 [%d %ls]！", totalSpawned, eid, getEnemyNameZh(eid));
            setLog(msg);
        }
    } else if (g_spawnJob.waitTicks > 25) {
        cancelManualSpawn(true);
        setLog(L"提示：游戏似乎处于暂停状态，已自动取消本次生成并恢复波次参数。");
    }
}

// =========================================================================
// Periodic Lock Tick (50ms)
// =========================================================================
// =========================================================================
// Stage Difficulty Actions (Length, Waves, Spawn Amount, Enemy HP)
// =========================================================================
static int estimateWaveCount(int32_t totalFrames, int32_t waveStartS, int32_t waveIntvS, uint8_t finalWaveFlag) {
    int totalSec = totalFrames / 60;
    if (totalSec <= 0) return 0;
    int waves = 0;
    if (waveIntvS > 0 && waveStartS >= 0 && waveStartS < totalSec) {
        for (int t = waveStartS; t < totalSec; t += waveIntvS) {
            int rem = totalSec - t;
            if (rem * 2 > waveIntvS) waves++;
        }
    }
    if (finalWaveFlag) waves++;
    return (waves > 0) ? waves : 1;
}

static bool applyStageLengthAndWaves(int32_t newTotalSec, int32_t targetWaves, bool silent = false) {
    if (!g_snap.attached || !g_snap.inBattle) {
        if (!silent) setLog(L"进入战斗关卡后才能调整关卡长度与波数。");
        return false;
    }
    if (newTotalSec < 30) newTotalSec = 30;
    if (newTotalSec > 3600) newTotalSec = 3600;
    if (targetWaves < 1) targetWaves = 1;
    if (targetWaves > 60) targetWaves = 60;

    uint32_t pg = g_snap.pageGamePtr;
    int32_t elapsedFrames = g_snap.waveTotal - g_snap.waveTimer;
    if (elapsedFrames < 0) elapsedFrames = 0;

    int32_t newTotalFrames = newTotalSec * 60;
    int32_t newRemFrames   = newTotalFrames - elapsedFrames;
    if (newRemFrames < 60) newRemFrames = 60;

    int32_t waveStartS = 0;
    int32_t waveIntvS  = 0;
    uint8_t finalFlag  = 1;
    if (targetWaves <= 1) {
        waveStartS = newTotalSec + 10;
        waveIntvS  = newTotalSec + 10;
    } else {
        waveIntvS = newTotalSec / targetWaves;
        if (waveIntvS < 5) waveIntvS = 5;
        waveStartS = waveIntvS;
    }

    bool ok1 = g_game.write(pg + addr::PG_WAVE_TOTAL, newTotalFrames);
    bool ok2 = g_game.write(pg + addr::PG_WAVE_TIMER, newRemFrames);
    bool ok3 = g_game.write(pg + addr::PG_WAVE_START_S, waveStartS);
    bool ok4 = g_game.write(pg + addr::PG_WAVE_INTV_S, waveIntvS);
    bool ok5 = g_game.write(pg + addr::PG_FINAL_WAVE_FLAG, finalFlag);

    // Sync progress bar skull markers (PG_WAVE_SIGN_TIMES in SECONDS / PG_WAVE_SIGN_COUNT, max 20)
    int32_t signTimes[20] = {};
    int32_t signCount = 0;
    if (targetWaves <= 1) {
        signCount = 1;
        signTimes[0] = newTotalSec;
    } else {
        std::vector<int32_t> waveSecs;
        for (int t = waveStartS; t < newTotalSec - 2; t += waveIntvS) {
            waveSecs.push_back(t);
        }
        waveSecs.push_back(newTotalSec);
        if (waveSecs.size() <= 20) {
            signCount = static_cast<int32_t>(waveSecs.size());
            for (int i = 0; i < signCount; ++i) signTimes[i] = waveSecs[i];
        } else {
            signCount = 20;
            for (int i = 0; i < 19; ++i) {
                size_t idx = static_cast<size_t>(i) * (waveSecs.size() - 1) / 19;
                signTimes[i] = waveSecs[idx];
            }
            signTimes[19] = newTotalSec;
        }
    }
    g_game.writeBytes(pg + addr::PG_WAVE_SIGN_TIMES, signTimes, sizeof(signTimes));
    g_game.write(pg + addr::PG_WAVE_SIGN_COUNT, signCount);

    if (g_pauseSpawn.enabled && g_pauseSpawn.pageGamePtr == pg) {
        g_pauseSpawn.frozenRemFrames = newRemFrames;
        g_pauseSpawn.savedWaveStart  = waveStartS;
    }

    if (!silent) {
        if (ok1 && ok2 && ok3 && ok4 && ok5) {
            wchar_t msg[160];
            swprintf(msg, 160, L"已设置关卡时长 %d 秒，约 %d 波（间隔 %d 秒）。", newTotalSec, targetWaves, waveIntvS);
            setLog(msg);
        } else {
            setLog(L"写入关卡长度与波数失败。");
        }
    }
    return ok1 && ok2 && ok3 && ok4 && ok5;
}

static bool applySpawnAmounts(int32_t waveCnt, int32_t waveInc, int32_t waveMax, int32_t normIntvS, bool silent = false) {
    if (!g_snap.attached || !g_snap.inBattle) {
        if (!silent) setLog(L"进入战斗关卡后才能调整出怪量。");
        return false;
    }
    if (waveCnt < 1) waveCnt = 1;
    if (waveCnt > 120) waveCnt = 120;
    if (waveInc < 0) waveInc = 0;
    if (waveInc > 40) waveInc = 40;
    if (waveMax < waveCnt) waveMax = waveCnt;
    if (waveMax > 200) waveMax = 200;
    if (normIntvS < 1) normIntvS = 1;
    if (normIntvS > 60) normIntvS = 60;

    uint32_t pg = g_snap.pageGamePtr;
    bool ok1 = g_game.write(pg + addr::PG_WAVE_COUNT, waveCnt);
    bool ok2 = g_game.write(pg + addr::PG_WAVE_COUNT_INC, waveInc);
    bool ok3 = g_game.write(pg + addr::PG_WAVE_COUNT_MAX, waveMax);
    bool ok4 = g_game.write(pg + addr::PG_NORMAL_INTV_S, normIntvS);

    if (!silent) {
        if (ok1 && ok2 && ok3 && ok4) {
            wchar_t msg[160];
            swprintf(msg, 160, L"已设置出怪量：每波 %d 只（+%d/波，上限 %d），常规间隔 %d 秒。",
                     waveCnt, waveInc, waveMax, normIntvS);
            setLog(msg);
        } else {
            setLog(L"写入出怪量失败。");
        }
    }
    return ok1 && ok2 && ok3 && ok4;
}

static bool applyEnemyHpPercent(int32_t pct, bool silent = false) {
    if (!g_snap.attached || !g_snap.inBattle || !g_stageBase.valid) {
        if (!silent) setLog(L"进入战斗关卡后才能调整怪物血量。");
        return false;
    }
    if (pct < 10) pct = 10;
    if (pct > 2000) pct = 2000;

    uint32_t pg = g_snap.pageGamePtr;
    // Update enemy template stats for all future spawns from exact baseline
    for (int k = 0; k < g_stageBase.enemyCount && k < 8; ++k) {
        if (g_stageBase.enemyMaxHp[k] > 0) {
            int32_t scaled = static_cast<int32_t>((static_cast<int64_t>(g_stageBase.enemyMaxHp[k]) * pct + 50) / 100);
            if (scaled < 1) scaled = 1;
            uint32_t statBase = pg + addr::PG_ENEMY_STATS + static_cast<uint32_t>(k * 0x58);
            g_game.write(statBase + 0x14, scaled);
        }
    }

    // Proportionally scale living enemies already on the field
    int32_t oldPct = (g_stageBase.curHpPct > 0) ? g_stageBase.curHpPct : 100;
    int scaledLiving = 0;
    if (pct != oldPct) {
        uint32_t sentinel = 0;
        if (g_game.read(pg + addr::PG_ROBOT_LIST_HEAD, sentinel) && sentinel > 0x10000) {
            uint32_t node = 0;
            if (g_game.read(sentinel, node)) {
                int safety = 0;
                while (node != 0 && node != sentinel && safety < 512) {
                    safety++;
                    uint32_t nextNode = 0;
                    if (!g_game.read(node, nextNode)) break;

                    uint32_t robotPtr = node + addr::NODE_VALUE_OFF;
                    int32_t team = -1, hp = 0, maxHp = 0;
                    if (g_game.read(robotPtr + addr::ROBOT_TEAM, team) && team == 1 &&
                        g_game.read(robotPtr + addr::ROBOT_HP, hp) && hp > 0 &&
                        g_game.read(robotPtr + addr::ROBOT_MAX_HP, maxHp) && maxHp > 0) {
                        int32_t newMax = static_cast<int32_t>((static_cast<int64_t>(maxHp) * pct + oldPct / 2) / oldPct);
                        int32_t newHp  = static_cast<int32_t>((static_cast<int64_t>(hp) * pct + oldPct / 2) / oldPct);
                        if (newMax < 1) newMax = 1;
                        if (newHp < 1) newHp = 1;
                        if (newHp > newMax) newHp = newMax;
                        g_game.write(robotPtr + addr::ROBOT_MAX_HP, newMax);
                        g_game.write(robotPtr + addr::ROBOT_HP, newHp);
                        scaledLiving++;
                    }
                    node = nextNode;
                }
            }
        }
    }
    g_stageBase.curHpPct = pct;

    if (!silent) {
        wchar_t msg[160];
        swprintf(msg, 160, L"已将怪物血量设为 %d%%（同步更新场上 %d 个敌军）。", pct, scaledLiving);
        setLog(msg);
    }
    return true;
}

static void actionApplyAllDifficulty(bool isAuto = false) {
    if (!g_snap.attached || !g_snap.inBattle) {
        if (!isAuto) setLog(L"进入战斗关卡后才能应用难度设置。");
        return;
    }
    int32_t lenSec  = readIntFromEdit(IDC_EDIT_STAGE_LEN, g_snap.waveTotal / 60);
    int32_t waveNum = readIntFromEdit(IDC_EDIT_WAVE_NUM, 6);
    int32_t wCnt    = readIntFromEdit(IDC_EDIT_DIFF_WCNT, g_snap.waveCount > 0 ? g_snap.waveCount : 8);
    int32_t wInc    = readIntFromEdit(IDC_EDIT_DIFF_WINC, g_snap.waveCountInc);
    int32_t wMax    = readIntFromEdit(IDC_EDIT_DIFF_WMAX, g_snap.waveCountMax > 0 ? g_snap.waveCountMax : 30);
    int32_t nIntv   = readIntFromEdit(IDC_EDIT_DIFF_NINTV, g_snap.normalIntvS > 0 ? g_snap.normalIntvS : 5);
    int32_t hpPct   = readIntFromEdit(IDC_EDIT_HP_PCT, 100);

    applyStageLengthAndWaves(lenSec, waveNum, true);
    applySpawnAmounts(wCnt, wInc, wMax, nIntv, true);
    applyEnemyHpPercent(hpPct, true);

    wchar_t msg[180];
    swprintf(msg, 180, L"%ls已应用难度：时长 %ds / %d 波，每波 %d (+%d，上限 %d)，间隔 %ds，血量 %d%%。",
             isAuto ? L"[自动] " : L"", lenSec, waveNum, wCnt, wInc, wMax, nIntv, hpPct);
    setLog(msg);
}

static void actionResetStageDifficulty() {
    if (!g_snap.attached || !g_snap.inBattle || !g_stageBase.valid) {
        setLog(L"当前不在战斗中，无法恢复本关默认难度。");
        return;
    }
    uint32_t pg = g_snap.pageGamePtr;
    int32_t elapsedFrames = g_snap.waveTotal - g_snap.waveTimer;
    if (elapsedFrames < 0) elapsedFrames = 0;
    int32_t remFrames = g_stageBase.waveTotal - elapsedFrames;
    if (remFrames < 60) remFrames = 60;

    g_game.write(pg + addr::PG_WAVE_TOTAL, g_stageBase.waveTotal);
    g_game.write(pg + addr::PG_WAVE_TIMER, remFrames);
    g_game.write(pg + addr::PG_NORMAL_START_S, g_stageBase.normalStartS);
    g_game.write(pg + addr::PG_WAVE_START_S, g_stageBase.waveStartS);
    g_game.write(pg + addr::PG_NORMAL_INTV_S, g_stageBase.normalIntvS);
    g_game.write(pg + addr::PG_WAVE_INTV_S, g_stageBase.waveIntvS);
    g_game.write(pg + addr::PG_WAVE_COUNT, g_stageBase.waveCount);
    g_game.write(pg + addr::PG_WAVE_COUNT_INC, g_stageBase.waveCountInc);
    g_game.write(pg + addr::PG_WAVE_COUNT_MAX, g_stageBase.waveCountMax);
    g_game.write(pg + addr::PG_FINAL_WAVE_FLAG, g_stageBase.finalWaveFlag);
    g_game.writeBytes(pg + addr::PG_WAVE_SIGN_TIMES, g_stageBase.waveSignTimes, sizeof(g_stageBase.waveSignTimes));
    g_game.write(pg + addr::PG_WAVE_SIGN_COUNT, g_stageBase.waveSignCount);
    g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHTS, g_stageBase.normalWeights, sizeof(g_stageBase.normalWeights));
    g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHT_INC, g_stageBase.normalWeightInc, sizeof(g_stageBase.normalWeightInc));
    g_game.write(pg + addr::PG_NORMAL_TOT_W, g_stageBase.normalTotW);
    g_game.writeBytes(pg + addr::PG_WAVE_WEIGHTS, g_stageBase.waveWeights, sizeof(g_stageBase.waveWeights));
    g_game.writeBytes(pg + addr::PG_WAVE_WEIGHT_INC, g_stageBase.waveWeightInc, sizeof(g_stageBase.waveWeightInc));
    g_game.write(pg + addr::PG_WAVE_TOT_W, g_stageBase.waveTotW);
    applyEnemyHpPercent(100, true);
    g_diffEditsFilled = false;
    g_lastWeightPg = 0;
    setLog(L"已恢复当前关卡的默认时长、波数、骷髅标记、出怪量与权重。");
}

static void actionApplyEnemyWeights() {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle) {
        setLog(L"进入战斗关卡后才能调整各敌军出怪权重。");
        return;
    }
    if (g_snap.stageEnemies.empty()) {
        setLog(L"当前关卡无可调整的敌军列表。");
        return;
    }

    auto readGroup = [&](int baseId, float outW[8], int32_t& outTot, bool allowZero) -> bool {
        double raw[8] = {};
        bool hasFrac = false;
        double rawTot = 0.0;
        for (const auto& e : g_snap.stageEnemies) {
            if (e.slotIdx < 0 || e.slotIdx >= 8) continue;
            HWND hEd = findCtrl(baseId + e.slotIdx);
            wchar_t buf[64] = {};
            if (hEd) GetWindowTextW(hEd, buf, 63);
            wchar_t* endPtr = nullptr;
            double v = wcstod(buf, &endPtr);
            if (endPtr == buf || v < 0.0) v = 0.0;
            if (v > 9999.0) v = 9999.0;
            raw[e.slotIdx] = v;
            rawTot += v;
            if (v > 0.0 && std::fabs(v - static_cast<double>(static_cast<int32_t>(v + 0.5))) > 0.001) {
                hasFrac = true;
            }
        }
        if (!allowZero && rawTot <= 0.0001) return false;
        double scale = (hasFrac && !allowZero) ? 10.0 : 1.0;
        outTot = 0;
        for (const auto& e : g_snap.stageEnemies) {
            if (e.slotIdx < 0 || e.slotIdx >= 8) continue;
            if (allowZero) {
                outW[e.slotIdx] = static_cast<float>(raw[e.slotIdx]);
            } else {
                int32_t iv = static_cast<int32_t>(raw[e.slotIdx] * scale + 0.5);
                if (raw[e.slotIdx] > 0.0 && iv <= 0) iv = 1;
                outW[e.slotIdx] = static_cast<float>(iv);
                outTot += iv;
            }
        }
        return allowZero || outTot > 0;
    };

    float normW[8] = {}, normInc[8] = {}, waveW[8] = {}, waveInc[8] = {};
    int32_t normTot = 0, waveTot = 0, dummy = 0;
    readGroup(IDC_EDIT_WT_NINC_BASE, normInc, dummy, true);
    readGroup(IDC_EDIT_WT_WINC_BASE, waveInc, dummy, true);
    if (!readGroup(IDC_EDIT_WT_BASE, normW, normTot, false)) {
        setLog(L"「常规」权重总和不能为 0，请至少保留一种敌军大于 0。");
        return;
    }
    if (!readGroup(IDC_EDIT_WT_WAVE_BASE, waveW, waveTot, false)) {
        setLog(L"「大波」权重总和不能为 0，请至少保留一种敌军大于 0。");
        return;
    }

    uint32_t pg = g_snap.pageGamePtr;
    int32_t zeroCursor = 0;
    bool ok1 = g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHTS, normW, sizeof(normW));
    bool ok2 = g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHT_INC, normInc, sizeof(normInc));
    bool ok3 = g_game.write(pg + addr::PG_NORMAL_TOT_W, normTot);
    bool ok4 = g_game.write(pg + addr::PG_NORMAL_CURSOR, zeroCursor);
    bool ok5 = g_game.writeBytes(pg + addr::PG_WAVE_WEIGHTS, waveW, sizeof(waveW));
    bool ok6 = g_game.writeBytes(pg + addr::PG_WAVE_WEIGHT_INC, waveInc, sizeof(waveInc));
    bool ok7 = g_game.write(pg + addr::PG_WAVE_TOT_W, waveTot);
    bool ok8 = g_game.write(pg + addr::PG_WAVE_CURSOR, zeroCursor);

    if (ok1 && ok2 && ok3 && ok4 && ok5 && ok6 && ok7 && ok8) {
        setLog(L"已应用全部 4 组出怪权重与增量（并重置轮询游标）。");
    } else {
        setLog(L"写入敌军权重失败。");
    }
}

static void actionResetEnemyWeights() {
    refreshSnapshot();
    if (!g_snap.attached || !g_snap.inBattle || !g_stageBase.valid) {
        setLog(L"进入战斗关卡后才能恢复本关默认权重。");
        return;
    }
    uint32_t pg = g_snap.pageGamePtr;
    g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHTS, g_stageBase.normalWeights, sizeof(g_stageBase.normalWeights));
    g_game.writeBytes(pg + addr::PG_NORMAL_WEIGHT_INC, g_stageBase.normalWeightInc, sizeof(g_stageBase.normalWeightInc));
    g_game.write(pg + addr::PG_NORMAL_TOT_W, g_stageBase.normalTotW);
    g_game.writeBytes(pg + addr::PG_WAVE_WEIGHTS, g_stageBase.waveWeights, sizeof(g_stageBase.waveWeights));
    g_game.writeBytes(pg + addr::PG_WAVE_WEIGHT_INC, g_stageBase.waveWeightInc, sizeof(g_stageBase.waveWeightInc));
    g_game.write(pg + addr::PG_WAVE_TOT_W, g_stageBase.waveTotW);
    int32_t zeroCursor = 0;
    g_game.write(pg + addr::PG_NORMAL_CURSOR, zeroCursor);
    g_game.write(pg + addr::PG_WAVE_CURSOR, zeroCursor);
    g_lastWeightPg = 0;
    setLog(L"已恢复当前关卡各敌军的原始出怪权重。");
}

static void applyContinuousCheats() {
    if (!g_snap.attached || !g_snap.inBattle) return;

    tickManualSpawn();

    if (g_pauseSpawn.enabled && !g_spawnJob.active) {
        if (g_pauseSpawn.pageGamePtr != g_snap.pageGamePtr) {
            g_pauseSpawn.enabled = false;
            g_pauseSpawn.pageGamePtr = 0;
            setCtrlCheck(IDC_CHK_PAUSE_SPAWN, false);
        } else if (g_snap.battleState == 7) {
            g_game.write(g_snap.pageGamePtr + addr::PG_WAVE_TIMER, g_pauseSpawn.frozenRemFrames);
            g_snap.waveTimer = g_pauseSpawn.frozenRemFrames;
        }
    }

    if (g_lockEnergy) {
        int32_t target = readIntFromEdit(IDC_EDIT_ENERGY, addr::MAX_ENERGY_SAFE);
        if (target < 0) target = 0;
        if (target > addr::MAX_ENERGY_SAFE) target = addr::MAX_ENERGY_SAFE;
        if (g_snap.energy < target) {
            g_game.write(g_snap.pageGamePtr + addr::PG_ENERGY, target);
            g_snap.energy = target;
        }
    }

    if (g_godBase) {
        int32_t targetLives = (g_snap.maxLives > 0) ? g_snap.maxLives : 3;
        if (g_snap.lives < targetLives) {
            g_game.write(g_snap.pageGamePtr + addr::PG_LIVES, targetLives);
            g_snap.lives = targetLives;
        }
    }

    if (g_noCooldown) {
        int32_t slotCount = 0;
        if (g_game.read(g_snap.pageGamePtr + addr::PG_DECK_SLOT_COUNT, slotCount)) {
            if (slotCount < 0) slotCount = 0;
            if (slotCount > 10) slotCount = 10;
            for (int i = 0; i < slotCount; ++i) {
                int32_t maxCd = 0;
                uint32_t cdStatAddr = g_snap.pageGamePtr + addr::PG_DECK_STATS + static_cast<uint32_t>(i * 0x58) + 0x28;
                uint32_t cdCurAddr  = g_snap.pageGamePtr + addr::PG_DECK_PAIRS + static_cast<uint32_t>(i * 8) + 4;
                if (g_game.read(cdStatAddr, maxCd) && maxCd > 0) {
                    int32_t curCd = 0;
                    if (g_game.read(cdCurAddr, curCd) && curCd < maxCd) {
                        g_game.write(cdCurAddr, maxCd);
                    }
                }
            }
        }
    }

    if (g_autoDiff && g_stageBase.valid && !g_stageBase.autoApplied && g_snap.battleState == 7) {
        g_stageBase.autoApplied = true;
        actionApplyAllDifficulty(true);
    }

    if (g_stageBase.valid && !g_stageBase.unitsAutoApplied && g_snap.battleState == 7 &&
        (!g_snap.deckUnits.empty() || !g_snap.enemyUnits.empty())) {
        g_stageBase.unitsAutoApplied = true;
        int appliedP = 0, appliedE = 0;
        if (g_autoPlayerUnits && !g_playerUnitOverrides.empty()) {
            for (const auto& pair : g_snap.deckUnits) {
                auto it = g_playerUnitOverrides.find(pair.second.id);
                if (it != g_playerUnitOverrides.end()) {
                    uint32_t statBase = g_snap.pageGamePtr + addr::PG_DECK_STATS + static_cast<uint32_t>(pair.first * 0x58);
                    SRobotStat st = pair.second;
                    st.max_hp          = it->second.max_hp;
                    st.energy_cost     = it->second.energy_cost;
                    st.card_cooldown   = it->second.card_cooldown;
                    st.action_interval = it->second.action_interval;
                    st.move_type       = it->second.move_type;
                    st.weapon_id       = it->second.weapon_id;
                    g_game.write(statBase, st);
                    appliedP++;
                }
            }
        }
        if (g_autoEnemyUnits && !g_enemyUnitOverrides.empty()) {
            for (const auto& pair : g_snap.enemyUnits) {
                auto it = g_enemyUnitOverrides.find(pair.second.id);
                if (it != g_enemyUnitOverrides.end()) {
                    uint32_t statBase = g_snap.pageGamePtr + addr::PG_ENEMY_STATS + static_cast<uint32_t>(pair.first * 0x58);
                    SRobotStat st = pair.second;
                    st.max_hp          = it->second.max_hp;
                    st.action_interval = it->second.action_interval;
                    st.move_speed      = it->second.move_speed;
                    st.attack_range_4c = it->second.attack_range_4c;
                    st.move_type       = it->second.move_type;
                    st.weapon_id       = it->second.weapon_id;
                    g_game.write(statBase, st);
                    appliedE++;
                }
            }
        }
        if (appliedP > 0 || appliedE > 0) {
            g_lastPUnitPg = 0;
            g_lastEUnitPg = 0;
            refreshSnapshot();
        }
    }
}

static void syncEnemyComboIfNeeded() {
    HWND hCombo = findCtrl(IDC_COMBO_ENEMY);
    if (!hCombo) return;

    if (!g_snap.attached || !g_snap.inBattle) {
        if (g_lastEnemyListPg != 0 || g_lastEnemyStage != -1) {
            SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"（进入战斗关卡后自动读取本关敌军）"));
            SendMessageW(hCombo, CB_SETCURSEL, 0, 0);
            g_lastEnemyListPg = 0;
            g_lastEnemyStage = -1;
            g_lastEnemyCount = 0;
        }
        return;
    }

    if (g_lastEnemyListPg != g_snap.pageGamePtr ||
        g_lastEnemyStage != g_snap.currStage ||
        g_lastEnemyCount != g_snap.stageEnemies.size()) {
        SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
        if (g_snap.stageEnemies.empty()) {
            SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"（本关无可生成的常规敌军）"));
        } else {
            for (const auto& e : g_snap.stageEnemies) {
                wchar_t item[128];
                swprintf(item, 128, L"%04d - %ls  (HP %d)", e.id, getEnemyNameZh(e.id), e.maxHp);
                SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
            }
        }
        SendMessageW(hCombo, CB_SETCURSEL, 0, 0);
        g_lastEnemyListPg = g_snap.pageGamePtr;
        g_lastEnemyStage = g_snap.currStage;
        g_lastEnemyCount = g_snap.stageEnemies.size();
    }
}

static void syncWeightTabIfNeeded() {
    HWND lblInfo = findCtrl(IDC_VAL_WT_INFO);
    if (!lblInfo) return;

    auto formatFloatStr = [](float fv, wchar_t* out, size_t n) {
        if (fv < 0.0f) fv = 0.0f;
        int32_t iv = static_cast<int32_t>(fv + 0.5f);
        if (std::fabs(fv - static_cast<float>(iv)) < 0.05f) {
            swprintf(out, n, L"%d", iv);
        } else {
            swprintf(out, n, L"%.1f", fv);
        }
    };

    if (!g_snap.attached || !g_snap.inBattle) {
        if (g_lastWeightPg != 0 || g_lastWeightStage != -1) {
            setCtrlText(IDC_VAL_WT_INFO, L"状态：进入战斗关卡后自动读取本关敌军权重。");
            for (int k = 0; k < 8; ++k) {
                wchar_t txt[32];
                swprintf(txt, 32, L"槽位 %d：--", k + 1);
                setCtrlText(IDC_LBL_WT_BASE + k, txt);
                setCtrlText(IDC_EDIT_WT_BASE + k, L"0");
                setCtrlText(IDC_EDIT_WT_NINC_BASE + k, L"0");
                setCtrlText(IDC_EDIT_WT_WAVE_BASE + k, L"0");
                setCtrlText(IDC_EDIT_WT_WINC_BASE + k, L"0");
                if (HWND e = findCtrl(IDC_EDIT_WT_BASE + k)) EnableWindow(e, FALSE);
                if (HWND ni = findCtrl(IDC_EDIT_WT_NINC_BASE + k)) EnableWindow(ni, FALSE);
                if (HWND w = findCtrl(IDC_EDIT_WT_WAVE_BASE + k)) EnableWindow(w, FALSE);
                if (HWND wi = findCtrl(IDC_EDIT_WT_WINC_BASE + k)) EnableWindow(wi, FALSE);
            }
            g_lastWeightPg = 0;
            g_lastWeightStage = -1;
            g_lastWeightCnt = 0;
        }
        return;
    }

    if (g_lastWeightPg != g_snap.pageGamePtr ||
        g_lastWeightStage != g_snap.currStage ||
        g_lastWeightCnt != g_snap.stageEnemies.size()) {
        float normW[8] = {}, normInc[8] = {}, waveW[8] = {}, waveInc[8] = {};
        g_game.readBytes(g_snap.pageGamePtr + addr::PG_NORMAL_WEIGHTS, normW, sizeof(normW));
        g_game.readBytes(g_snap.pageGamePtr + addr::PG_NORMAL_WEIGHT_INC, normInc, sizeof(normInc));
        g_game.readBytes(g_snap.pageGamePtr + addr::PG_WAVE_WEIGHTS, waveW, sizeof(waveW));
        g_game.readBytes(g_snap.pageGamePtr + addr::PG_WAVE_WEIGHT_INC, waveInc, sizeof(waveInc));

        wchar_t info[160];
        swprintf(info, 160, L"第 %d 关（共 %d 种敌军）— 常规/大波权重及每轮增量（全为 0 不出）：",
                 g_snap.currStage, static_cast<int>(g_snap.stageEnemies.size()));
        setCtrlText(IDC_VAL_WT_INFO, info);

        bool used[8] = {};
        for (const auto& e : g_snap.stageEnemies) {
            if (e.slotIdx < 0 || e.slotIdx >= 8) continue;
            used[e.slotIdx] = true;
            wchar_t lbl[96];
            swprintf(lbl, 96, L"%04d - %ls (%d)", e.id, getEnemyNameZh(e.id), e.maxHp);
            setCtrlText(IDC_LBL_WT_BASE + e.slotIdx, lbl);
            wchar_t nbuf[32], nibuf[32], wbuf[32], wibuf[32];
            formatFloatStr(normW[e.slotIdx], nbuf, 32);
            formatFloatStr(normInc[e.slotIdx], nibuf, 32);
            formatFloatStr(waveW[e.slotIdx], wbuf, 32);
            formatFloatStr(waveInc[e.slotIdx], wibuf, 32);
            setCtrlText(IDC_EDIT_WT_BASE + e.slotIdx, nbuf);
            setCtrlText(IDC_EDIT_WT_NINC_BASE + e.slotIdx, nibuf);
            setCtrlText(IDC_EDIT_WT_WAVE_BASE + e.slotIdx, wbuf);
            setCtrlText(IDC_EDIT_WT_WINC_BASE + e.slotIdx, wibuf);
            if (HWND ed = findCtrl(IDC_EDIT_WT_BASE + e.slotIdx)) EnableWindow(ed, TRUE);
            if (HWND ni = findCtrl(IDC_EDIT_WT_NINC_BASE + e.slotIdx)) EnableWindow(ni, TRUE);
            if (HWND ew = findCtrl(IDC_EDIT_WT_WAVE_BASE + e.slotIdx)) EnableWindow(ew, TRUE);
            if (HWND wi = findCtrl(IDC_EDIT_WT_WINC_BASE + e.slotIdx)) EnableWindow(wi, TRUE);
        }
        for (int k = 0; k < 8; ++k) {
            if (!used[k]) {
                wchar_t txt[32];
                swprintf(txt, 32, L"槽位 %d：（未使用）", k + 1);
                setCtrlText(IDC_LBL_WT_BASE + k, txt);
                setCtrlText(IDC_EDIT_WT_BASE + k, L"0");
                setCtrlText(IDC_EDIT_WT_NINC_BASE + k, L"0");
                setCtrlText(IDC_EDIT_WT_WAVE_BASE + k, L"0");
                setCtrlText(IDC_EDIT_WT_WINC_BASE + k, L"0");
                if (HWND ed = findCtrl(IDC_EDIT_WT_BASE + k)) EnableWindow(ed, FALSE);
                if (HWND ni = findCtrl(IDC_EDIT_WT_NINC_BASE + k)) EnableWindow(ni, FALSE);
                if (HWND ew = findCtrl(IDC_EDIT_WT_WAVE_BASE + k)) EnableWindow(ew, FALSE);
                if (HWND wi = findCtrl(IDC_EDIT_WT_WINC_BASE + k)) EnableWindow(wi, FALSE);
            }
        }
        g_lastWeightPg = g_snap.pageGamePtr;
        g_lastWeightStage = g_snap.currStage;
        g_lastWeightCnt = g_snap.stageEnemies.size();
    }
}

static void loadSelectedPlayerUnitToEdits() {
    HWND hCombo = findCtrl(IDC_COMBO_PUNIT);
    if (!hCombo) return;
    int sel = static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0));
    if (sel < 0 || sel >= static_cast<int>(g_snap.deckUnits.size())) return;

    const SRobotStat& st = g_snap.deckUnits[sel].second;
    wchar_t buf[64];
    swprintf(buf, 64, L"%d", st.max_hp);
    setCtrlText(IDC_EDIT_PUNIT_HP, buf);
    swprintf(buf, 64, L"%d", st.energy_cost);
    setCtrlText(IDC_EDIT_PUNIT_COST, buf);
    swprintf(buf, 64, L"%d", st.card_cooldown);
    setCtrlText(IDC_EDIT_PUNIT_CD, buf);
    swprintf(buf, 64, L"%d", st.action_interval);
    setCtrlText(IDC_EDIT_PUNIT_INTV, buf);
    swprintf(buf, 64, L"%d", st.weapon_id);
    setCtrlText(IDC_EDIT_PUNIT_WEP, buf);

    HWND hMove = findCtrl(IDC_COMBO_PUNIT_MOVE);
    if (hMove) {
        int mv = st.move_type;
        if (mv < 1) mv = 2;
        if (mv > 5) mv = 5;
        SendMessageW(hMove, CB_SETCURSEL, mv - 1, 0);
    }
}

static void loadSelectedEnemyUnitToEdits() {
    HWND hCombo = findCtrl(IDC_COMBO_EUNIT);
    if (!hCombo) return;
    int sel = static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0));
    if (sel < 0 || sel >= static_cast<int>(g_snap.enemyUnits.size())) return;

    const SRobotStat& st = g_snap.enemyUnits[sel].second;
    wchar_t buf[64];
    swprintf(buf, 64, L"%d", st.max_hp);
    setCtrlText(IDC_EDIT_EUNIT_HP, buf);
    swprintf(buf, 64, L"%d", st.action_interval);
    setCtrlText(IDC_EDIT_EUNIT_INTV, buf);
    swprintf(buf, 64, L"%.2f", st.move_speed);
    setCtrlText(IDC_EDIT_EUNIT_SPEED, buf);
    swprintf(buf, 64, L"%d", st.attack_range_4c);
    setCtrlText(IDC_EDIT_EUNIT_RANGE, buf);
    swprintf(buf, 64, L"%d", st.weapon_id);
    setCtrlText(IDC_EDIT_EUNIT_WEP, buf);

    HWND hMove = findCtrl(IDC_COMBO_EUNIT_MOVE);
    if (hMove) {
        int mv = st.move_type;
        if (mv < 1) mv = 2;
        if (mv > 5) mv = 5;
        SendMessageW(hMove, CB_SETCURSEL, mv - 1, 0);
    }
}

static void setPlayerUnitEditsEnabled(bool enabled) {
    int ids[] = {
        IDC_COMBO_PUNIT, IDC_EDIT_PUNIT_HP, IDC_EDIT_PUNIT_COST, IDC_EDIT_PUNIT_CD,
        IDC_EDIT_PUNIT_INTV, IDC_COMBO_PUNIT_MOVE, IDC_EDIT_PUNIT_WEP,
        IDC_BTN_PUNIT_APPLY, IDC_BTN_PUNIT_RESET
    };
    for (int id : ids) {
        if (HWND h = findCtrl(id)) EnableWindow(h, enabled ? TRUE : FALSE);
    }
}

static void setEnemyUnitEditsEnabled(bool enabled) {
    int ids[] = {
        IDC_COMBO_EUNIT, IDC_EDIT_EUNIT_HP, IDC_EDIT_EUNIT_INTV, IDC_EDIT_EUNIT_SPEED,
        IDC_EDIT_EUNIT_RANGE, IDC_COMBO_EUNIT_MOVE, IDC_EDIT_EUNIT_WEP,
        IDC_BTN_EUNIT_APPLY, IDC_BTN_EUNIT_RESET
    };
    for (int id : ids) {
        if (HWND h = findCtrl(id)) EnableWindow(h, enabled ? TRUE : FALSE);
    }
}

static void syncUnitModTabsIfNeeded() {
    // Player deck units
    HWND hPCombo = findCtrl(IDC_COMBO_PUNIT);
    if (hPCombo) {
        if (!g_snap.attached || !g_snap.inBattle || g_snap.deckUnits.empty()) {
            if (g_lastPUnitPg != 0 || g_lastPUnitStage != -1) {
                SendMessageW(hPCombo, CB_RESETCONTENT, 0, 0);
                SendMessageW(hPCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"进入关卡后读取出战单位"));
                SendMessageW(hPCombo, CB_SETCURSEL, 0, 0);
                setCtrlText(IDC_VAL_PUNIT_INFO, L"状态：未进入战斗关卡");
                setPlayerUnitEditsEnabled(false);
                g_lastPUnitPg = 0;
                g_lastPUnitStage = -1;
                g_lastPUnitCnt = 0;
            }
        } else if (g_lastPUnitPg != g_snap.pageGamePtr ||
                   g_lastPUnitStage != g_snap.currStage ||
                   g_lastPUnitCnt != g_snap.deckUnits.size()) {
            int prevSel = static_cast<int>(SendMessageW(hPCombo, CB_GETCURSEL, 0, 0));
            SendMessageW(hPCombo, CB_RESETCONTENT, 0, 0);
            for (const auto& pair : g_snap.deckUnits) {
                const SRobotStat& st = pair.second;
                bool modded = (g_playerUnitOverrides.find(st.id) != g_playerUnitOverrides.end());
                wchar_t item[128];
                swprintf(item, 128, L"%02d - %ls%ls", st.id, getPlayerRobotNameZh(st.id),
                         modded ? L" [已改]" : L"");
                SendMessageW(hPCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
            }
            if (prevSel < 0 || prevSel >= static_cast<int>(g_snap.deckUnits.size())) prevSel = 0;
            SendMessageW(hPCombo, CB_SETCURSEL, prevSel, 0);
            setPlayerUnitEditsEnabled(true);
            wchar_t info[128];
            swprintf(info, 128, L"第 %d 关  |  已读取 %zu 个出战单位", g_snap.currStage, g_snap.deckUnits.size());
            setCtrlText(IDC_VAL_PUNIT_INFO, info);
            g_lastPUnitPg = g_snap.pageGamePtr;
            g_lastPUnitStage = g_snap.currStage;
            g_lastPUnitCnt = g_snap.deckUnits.size();
            loadSelectedPlayerUnitToEdits();
        }
    }

    // Enemy stage units
    HWND hECombo = findCtrl(IDC_COMBO_EUNIT);
    if (hECombo) {
        if (!g_snap.attached || !g_snap.inBattle || g_snap.enemyUnits.empty()) {
            if (g_lastEUnitPg != 0 || g_lastEUnitStage != -1) {
                SendMessageW(hECombo, CB_RESETCONTENT, 0, 0);
                SendMessageW(hECombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"进入关卡后读取本关敌军"));
                SendMessageW(hECombo, CB_SETCURSEL, 0, 0);
                setCtrlText(IDC_VAL_EUNIT_INFO, L"状态：未进入战斗关卡");
                setEnemyUnitEditsEnabled(false);
                g_lastEUnitPg = 0;
                g_lastEUnitStage = -1;
                g_lastEUnitCnt = 0;
            }
        } else if (g_lastEUnitPg != g_snap.pageGamePtr ||
                   g_lastEUnitStage != g_snap.currStage ||
                   g_lastEUnitCnt != g_snap.enemyUnits.size()) {
            int prevSel = static_cast<int>(SendMessageW(hECombo, CB_GETCURSEL, 0, 0));
            SendMessageW(hECombo, CB_RESETCONTENT, 0, 0);
            for (const auto& pair : g_snap.enemyUnits) {
                const SRobotStat& st = pair.second;
                bool modded = (g_enemyUnitOverrides.find(st.id) != g_enemyUnitOverrides.end());
                wchar_t item[128];
                swprintf(item, 128, L"%04d - %ls%ls", st.id, getEnemyNameZh(st.id),
                         modded ? L" [已改]" : L"");
                SendMessageW(hECombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
            }
            if (prevSel < 0 || prevSel >= static_cast<int>(g_snap.enemyUnits.size())) prevSel = 0;
            SendMessageW(hECombo, CB_SETCURSEL, prevSel, 0);
            setEnemyUnitEditsEnabled(true);
            wchar_t info[128];
            swprintf(info, 128, L"第 %d 关  |  已读取 %zu 种敌方单位", g_snap.currStage, g_snap.enemyUnits.size());
            setCtrlText(IDC_VAL_EUNIT_INFO, info);
            g_lastEUnitPg = g_snap.pageGamePtr;
            g_lastEUnitStage = g_snap.currStage;
            g_lastEUnitCnt = g_snap.enemyUnits.size();
            loadSelectedEnemyUnitToEdits();
        }
    }
}

static void actionApplyPlayerUnit() {
    if (!g_snap.attached || !g_snap.inBattle) {
        setLog(L"请先进入战斗关卡后再修改我方单位。");
        return;
    }
    HWND hCombo = findCtrl(IDC_COMBO_PUNIT);
    int sel = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : -1;
    if (sel < 0 || sel >= static_cast<int>(g_snap.deckUnits.size())) return;

    int slotIdx = g_snap.deckUnits[sel].first;
    SRobotStat st = g_snap.deckUnits[sel].second;

    int32_t hp   = readIntFromEdit(IDC_EDIT_PUNIT_HP, st.max_hp);
    int32_t cost = readIntFromEdit(IDC_EDIT_PUNIT_COST, st.energy_cost);
    int32_t cd   = readIntFromEdit(IDC_EDIT_PUNIT_CD, st.card_cooldown);
    int32_t intv = readIntFromEdit(IDC_EDIT_PUNIT_INTV, st.action_interval);
    int32_t wep  = readIntFromEdit(IDC_EDIT_PUNIT_WEP, st.weapon_id);
    if (hp < 1) hp = 1;
    if (cost < 0) cost = 0;
    if (cd < 0) cd = 0;
    if (intv < 1) intv = 1;

    HWND hMove = findCtrl(IDC_COMBO_PUNIT_MOVE);
    int mvSel = hMove ? static_cast<int>(SendMessageW(hMove, CB_GETCURSEL, 0, 0)) : (st.move_type - 1);
    if (mvSel < 0) mvSel = 1;
    if (mvSel > 4) mvSel = 4;

    st.max_hp          = hp;
    st.energy_cost     = cost;
    st.card_cooldown   = cd;
    st.action_interval = intv;
    st.move_type       = mvSel + 1;
    st.weapon_id       = wep;

    uint32_t statBase = g_snap.pageGamePtr + addr::PG_DECK_STATS + static_cast<uint32_t>(slotIdx * 0x58);
    if (g_game.write(statBase, st)) {
        g_playerUnitOverrides[st.id] = st;
        g_lastPUnitPg = 0;
        refreshSnapshot();
        syncUnitModTabsIfNeeded();
        wchar_t msg[128];
        swprintf(msg, 128, L"已修改我方单位「%ls」：血量 %d，造价 %d，冷却 %d，间隔 %d，武器 %d。",
                 getPlayerRobotNameZh(st.id), st.max_hp, st.energy_cost, st.card_cooldown, st.action_interval, st.weapon_id);
        setLog(msg);
    } else {
        setLog(L"写入我方单位属性失败。");
    }
}

static void actionResetPlayerUnit(bool resetAll) {
    if (resetAll) {
        g_playerUnitOverrides.clear();
        if (g_snap.attached && g_snap.inBattle && g_stageBase.valid && g_stageBase.deckCount > 0) {
            for (int k = 0; k < g_stageBase.deckCount && k < 10; ++k) {
                if (g_stageBase.deckStats[k].id >= 0 && g_stageBase.deckStats[k].id < 40) {
                    uint32_t statBase = g_snap.pageGamePtr + addr::PG_DECK_STATS + static_cast<uint32_t>(k * 0x58);
                    g_game.write(statBase, g_stageBase.deckStats[k]);
                }
            }
        }
        g_lastPUnitPg = 0;
        refreshSnapshot();
        syncUnitModTabsIfNeeded();
        setLog(L"已重置全部我方单位属性为本关默认。");
        return;
    }

    if (!g_snap.attached || !g_snap.inBattle) return;
    HWND hCombo = findCtrl(IDC_COMBO_PUNIT);
    int sel = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : -1;
    if (sel < 0 || sel >= static_cast<int>(g_snap.deckUnits.size())) return;

    int slotIdx = g_snap.deckUnits[sel].first;
    int32_t rid = g_snap.deckUnits[sel].second.id;
    g_playerUnitOverrides.erase(rid);
    if (g_stageBase.valid && slotIdx >= 0 && slotIdx < g_stageBase.deckCount) {
        uint32_t statBase = g_snap.pageGamePtr + addr::PG_DECK_STATS + static_cast<uint32_t>(slotIdx * 0x58);
        g_game.write(statBase, g_stageBase.deckStats[slotIdx]);
    }
    g_lastPUnitPg = 0;
    refreshSnapshot();
    syncUnitModTabsIfNeeded();
    wchar_t msg[96];
    swprintf(msg, 96, L"已恢复我方单位「%ls」的默认属性。", getPlayerRobotNameZh(rid));
    setLog(msg);
}

static void actionApplyEnemyUnit() {
    if (!g_snap.attached || !g_snap.inBattle) {
        setLog(L"请先进入战斗关卡后再修改敌方单位。");
        return;
    }
    HWND hCombo = findCtrl(IDC_COMBO_EUNIT);
    int sel = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : -1;
    if (sel < 0 || sel >= static_cast<int>(g_snap.enemyUnits.size())) return;

    int slotIdx = g_snap.enemyUnits[sel].first;
    SRobotStat st = g_snap.enemyUnits[sel].second;

    int32_t hp   = readIntFromEdit(IDC_EDIT_EUNIT_HP, st.max_hp);
    int32_t intv = readIntFromEdit(IDC_EDIT_EUNIT_INTV, st.action_interval);
    float   spd  = readFloatFromEdit(IDC_EDIT_EUNIT_SPEED, st.move_speed);
    int32_t rng  = readIntFromEdit(IDC_EDIT_EUNIT_RANGE, st.attack_range_4c);
    int32_t wep  = readIntFromEdit(IDC_EDIT_EUNIT_WEP, st.weapon_id);
    if (hp < 1) hp = 1;
    if (intv < 1) intv = 1;
    if (spd < 0.0f) spd = 0.0f;
    if (rng < 0) rng = 0;

    HWND hMove = findCtrl(IDC_COMBO_EUNIT_MOVE);
    int mvSel = hMove ? static_cast<int>(SendMessageW(hMove, CB_GETCURSEL, 0, 0)) : (st.move_type - 1);
    if (mvSel < 0) mvSel = 1;
    if (mvSel > 4) mvSel = 4;

    st.max_hp          = hp;
    st.action_interval = intv;
    st.move_speed      = spd;
    st.attack_range_4c = rng;
    st.move_type       = mvSel + 1;
    st.weapon_id       = wep;

    uint32_t statBase = g_snap.pageGamePtr + addr::PG_ENEMY_STATS + static_cast<uint32_t>(slotIdx * 0x58);
    if (g_game.write(statBase, st)) {
        g_enemyUnitOverrides[st.id] = st;
        g_lastEUnitPg = 0;
        refreshSnapshot();
        syncUnitModTabsIfNeeded();
        wchar_t msg[128];
        swprintf(msg, 128, L"已修改敌方单位「%ls」：血量 %d，间隔 %d，移速 %.2f，距离 %d，武器 %d。",
                 getEnemyNameZh(st.id), st.max_hp, st.action_interval, st.move_speed, st.attack_range_4c, st.weapon_id);
        setLog(msg);
    } else {
        setLog(L"写入敌方单位属性失败。");
    }
}

static void actionResetEnemyUnit(bool resetAll) {
    if (resetAll) {
        g_enemyUnitOverrides.clear();
        if (g_snap.attached && g_snap.inBattle && g_stageBase.valid) {
            for (int k = 0; k < g_stageBase.enemyCount && k < 8; ++k) {
                if (g_stageBase.enemyStats[k].id >= 1000) {
                    uint32_t statBase = g_snap.pageGamePtr + addr::PG_ENEMY_STATS + static_cast<uint32_t>(k * 0x58);
                    g_game.write(statBase, g_stageBase.enemyStats[k]);
                }
            }
        }
        g_lastEUnitPg = 0;
        refreshSnapshot();
        syncUnitModTabsIfNeeded();
        setLog(L"已重置全部敌方单位属性为本关默认。");
        return;
    }

    if (!g_snap.attached || !g_snap.inBattle) return;
    HWND hCombo = findCtrl(IDC_COMBO_EUNIT);
    int sel = hCombo ? static_cast<int>(SendMessageW(hCombo, CB_GETCURSEL, 0, 0)) : -1;
    if (sel < 0 || sel >= static_cast<int>(g_snap.enemyUnits.size())) return;

    int slotIdx = g_snap.enemyUnits[sel].first;
    int32_t rid = g_snap.enemyUnits[sel].second.id;
    g_enemyUnitOverrides.erase(rid);
    if (g_stageBase.valid && slotIdx >= 0 && slotIdx < g_stageBase.enemyCount) {
        uint32_t statBase = g_snap.pageGamePtr + addr::PG_ENEMY_STATS + static_cast<uint32_t>(slotIdx * 0x58);
        g_game.write(statBase, g_stageBase.enemyStats[slotIdx]);
    }
    g_lastEUnitPg = 0;
    refreshSnapshot();
    syncUnitModTabsIfNeeded();
    wchar_t msg[96];
    swprintf(msg, 96, L"已恢复敌方单位「%ls」的默认属性。", getEnemyNameZh(rid));
    setLog(msg);
}

static void applyMiniStatusText() {
    if (!g_miniStatus) return;
    if (!g_snap.attached) {
        SetWindowTextW(g_miniStatus, L"● 未连接游戏");
    } else if (g_snap.inBattle) {
        wchar_t buf[160];
        swprintf(buf, 160, L"● 第%d关  水晶%d  血%d/%d  敌%d",
                 g_snap.currStage, g_snap.energy, g_snap.lives, g_snap.maxLives, g_snap.livingEnemies);
        SetWindowTextW(g_miniStatus, buf);
    } else {
        SetWindowTextW(g_miniStatus, L"● 已连接  选关/菜单");
    }
}

static void updateUI() {
    wchar_t buf[256];
    if (g_trainerMini) applyMiniStatusText();
    if (!g_snap.attached) {
        setCtrlText(IDC_STATUS_LABEL, L"● 未连接 — 请先启动游戏");
        setCtrlText(IDC_VAL_ENERGY, L"当前：--");
        setCtrlText(IDC_VAL_PARTS, L"当前：--");
        setCtrlText(IDC_VAL_STAGE_INFO, L"当前关：--  |  最高解锁：--");
        setCtrlText(IDC_VAL_WAVE_INFO, L"状态：未进入战斗关卡");
        setCtrlText(IDC_VAL_DIFF_INFO, L"状态：未进入战斗关卡");
        setCtrlText(IDC_VAL_MG_STATUS, L"当前进度：--");
        syncEnemyComboIfNeeded();
        syncUnitModTabsIfNeeded();
        return;
    }

    if (g_snap.inBattle) {
        int secLeft = (g_snap.waveTimer > 0) ? (g_snap.waveTimer / 60) : 0;
        swprintf(buf, 256, L"● 已连接  |  战斗中 · 第 %d 关  |  剩余 %ds  |  场上敌军 %d",
                 g_snap.currStage, secLeft, g_snap.livingEnemies);
    } else {
        swprintf(buf, 256, L"● 已连接  |  主菜单 / 选关界面");
    }
    setCtrlText(IDC_STATUS_LABEL, buf);

    if (g_snap.inBattle) {
        swprintf(buf, 256, L"当前：%d", g_snap.energy);
    } else {
        wcscpy(buf, L"当前：-- (未进关)");
    }
    setCtrlText(IDC_VAL_ENERGY, buf);

    swprintf(buf, 256, L"当前：%d", g_snap.parts);
    setCtrlText(IDC_VAL_PARTS, buf);

    if (g_snap.inBattle) {
        swprintf(buf, 256, L"当前：第 %d 关 (血 %d/%d) | 最高：第 %d 关 | 卡槽：%d 格 | 商店：%ls",
                 g_snap.currStage, g_snap.lives, g_snap.maxLives, g_snap.unlockedStage,
                 g_snap.cardSlots, g_snap.shopUnlocked ? L"已开" : L"未开");
    } else {
        swprintf(buf, 256, L"未进关 | 最高解锁：第 %d 关 | 卡槽：%d 格 | 商店：%ls",
                 g_snap.unlockedStage, g_snap.cardSlots, g_snap.shopUnlocked ? L"已解锁" : L"未解锁");
    }
    setCtrlText(IDC_VAL_STAGE_INFO, buf);

    if (g_snap.inBattle) {
        int secLeft = (g_snap.waveTimer > 0) ? (g_snap.waveTimer / 60) : 0;
        int secTot  = (g_snap.waveTotal > 0) ? (g_snap.waveTotal / 60) : 0;
        int intvShow = g_spawnJob.active ? g_spawnJob.savedNormalIntv : g_snap.normalIntvS;
        swprintf(buf, 256, L"波次剩余：%ds / %ds  |  常规间隔：%ds  |  大波怪数：%d  |  场上敌军：%d%ls",
                 secLeft, secTot, intvShow, g_snap.waveCount, g_snap.livingEnemies,
                 g_pauseSpawn.enabled ? L" [已暂停]" : L"");
    } else {
        wcscpy(buf, L"波次状态：未进入战斗关卡");
    }
    setCtrlText(IDC_VAL_WAVE_INFO, buf);

    if (!g_initFilled) {
        swprintf(buf, 64, L"%d", g_snap.unlockedStage > 0 ? g_snap.unlockedStage : 1);
        setCtrlText(IDC_EDIT_UNLOCK_STAGE, buf);
        swprintf(buf, 64, L"%d", g_snap.cardSlots >= 2 ? g_snap.cardSlots : 6);
        setCtrlText(IDC_EDIT_SLOTS, buf);
        g_initFilled = true;
    }

    if (!g_noBgPauseSynced) {
        uint8_t op = 0;
        if (g_game.read(addr::PATCH_ONLOSTFOCUS, op)) {
            setCtrlCheck(IDC_CHK_NO_BG_PAUSE, op == 0xC3);
            g_noBgPauseSynced = true;
        }
    }

    if (!g_noSettleSynced) {
        uint8_t op = 0;
        if (g_game.read(addr::PATCH_NO_SETTLE, op)) {
            g_noSettle = (op == 0xE9);
            setCtrlCheck(IDC_CHK_NO_SETTLE, g_noSettle);
            g_noSettleSynced = true;
        }
    }

    if (g_snap.unlockedStage > 150 && g_snap.unlockedStage <= 180) {
        int m = g_snap.unlockedStage - 151;
        int ep = (m / 10) + 1;
        int world = ((m % 10) / 2) + 1;
        int st = ((m % 2) == 0) ? 5 : 10;
        swprintf(buf, 256, L"当前存档进度：小游戏 %d（回选关页点「第%d章 %d-%d」即可进入）",
                 g_snap.unlockedStage, ep, world, st);
    } else {
        swprintf(buf, 256, L"当前存档进度：主线第 %d 关（切换前记录：%ls）",
                 g_snap.unlockedStage,
                 g_savedBeforeMg > 0 ? L"已保存，可一键恢复" : L"无");
    }
    setCtrlText(IDC_VAL_MG_STATUS, buf);

    if (g_snap.inBattle) {
        int secTot  = (g_snap.waveTotal > 0) ? (g_snap.waveTotal / 60) : 0;
        int origTot = (g_stageBase.valid && g_stageBase.waveTotal > 0) ? (g_stageBase.waveTotal / 60) : secTot;
        int estW    = estimateWaveCount(g_snap.waveTotal, g_snap.waveStartS, g_snap.waveIntvS, g_snap.finalWaveFlag);
        int hpPct   = g_stageBase.valid ? g_stageBase.curHpPct : 100;
        swprintf(buf, 256, L"时长：%ds (原 %ds) | 约 %d 波 | 每波：%d (+%d, 上限 %d) | 血量：%d%%",
                 secTot, origTot, estW, g_snap.waveCount, g_snap.waveCountInc, g_snap.waveCountMax, hpPct);
        if (!g_diffEditsFilled && !g_autoDiff && secTot > 0) {
            wchar_t tmp[32];
            swprintf(tmp, 32, L"%d", secTot);
            setCtrlText(IDC_EDIT_STAGE_LEN, tmp);
            swprintf(tmp, 32, L"%d", estW > 0 ? estW : 4);
            setCtrlText(IDC_EDIT_WAVE_NUM, tmp);
            swprintf(tmp, 32, L"%d", g_snap.waveCount > 0 ? g_snap.waveCount : 8);
            setCtrlText(IDC_EDIT_DIFF_WCNT, tmp);
            swprintf(tmp, 32, L"%d", g_snap.waveCountInc >= 0 ? g_snap.waveCountInc : 2);
            setCtrlText(IDC_EDIT_DIFF_WINC, tmp);
            swprintf(tmp, 32, L"%d", g_snap.waveCountMax > 0 ? g_snap.waveCountMax : 30);
            setCtrlText(IDC_EDIT_DIFF_WMAX, tmp);
            swprintf(tmp, 32, L"%d", g_snap.normalIntvS > 0 ? g_snap.normalIntvS : 5);
            setCtrlText(IDC_EDIT_DIFF_NINTV, tmp);
            swprintf(tmp, 32, L"%d", hpPct);
            setCtrlText(IDC_EDIT_HP_PCT, tmp);
            g_diffEditsFilled = true;
        }
    } else {
        wcscpy(buf, L"难度状态：未进入战斗关卡");
    }
    setCtrlText(IDC_VAL_DIFF_INFO, buf);

    syncEnemyComboIfNeeded();
    syncWeightTabIfNeeded();
    syncUnitModTabsIfNeeded();
}

struct FindGameWndCtx {
    DWORD pid;
    HWND  best;
    LONG  bestArea;
};

static BOOL CALLBACK enumGameWindowProc(HWND hWnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<FindGameWndCtx*>(lParam);
    DWORD pid = 0;
    GetWindowThreadProcessId(hWnd, &pid);
    if (pid != ctx->pid || !IsWindowVisible(hWnd) || GetWindow(hWnd, GW_OWNER) != nullptr) {
        return TRUE;
    }
    RECT rc{};
    if (!GetClientRect(hWnd, &rc)) return TRUE;
    LONG area = (rc.right - rc.left) * (rc.bottom - rc.top);
    if (area > ctx->bestArea) {
        ctx->bestArea = area;
        ctx->best = hWnd;
    }
    return TRUE;
}

static HWND findGameMainWindow() {
    if (!g_snap.attached || g_game.pid == 0) return nullptr;
    if (g_gameHwnd && IsWindow(g_gameHwnd)) {
        DWORD pid = 0;
        GetWindowThreadProcessId(g_gameHwnd, &pid);
        if (pid == g_game.pid) return g_gameHwnd;
    }
    g_gameHwnd = nullptr;
    FindGameWndCtx ctx{ g_game.pid, nullptr, 0 };
    EnumWindows(enumGameWindowProc, reinterpret_cast<LPARAM>(&ctx));
    g_gameHwnd = ctx.best;
    return g_gameHwnd;
}

// =========================================================================
// In-Game Overlay HUD Control & Unmodded-Game Fallback
// =========================================================================
static void syncHudControlShared() {
    if (!g_hudCtrlMap) {
        g_hudCtrlMap = CreateFileMappingA(
            INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
            sizeof(mrw::HudControlShared), mrw::HUD_CTRL_MAP_NAME);
    }
    if (g_hudCtrlMap && !g_hudCtrlView) {
        bool created = (GetLastError() != ERROR_ALREADY_EXISTS);
        g_hudCtrlView = static_cast<mrw::HudControlShared*>(
            MapViewOfFile(g_hudCtrlMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(mrw::HudControlShared)));
        if (g_hudCtrlView) {
            if (created || g_hudCtrlView->magic != mrw::HUD_CTRL_MAGIC || g_hudCtrlView->version != mrw::HUD_CTRL_VERSION) {
                std::memset(g_hudCtrlView, 0, sizeof(mrw::HudControlShared));
                g_hudCtrlView->magic   = mrw::HUD_CTRL_MAGIC;
                g_hudCtrlView->version = mrw::HUD_CTRL_VERSION;
            }
        }
    }
    if (g_hudCtrlView) {
        g_hudCtrlView->trainerPid      = GetCurrentProcessId();
        g_hudCtrlView->trainerShowBars = g_hudShowBars ? 1u : 0u;
        g_hudCtrlView->trainerShowDmg  = g_hudShowDmg  ? 1u : 0u;
    }
}

static void releaseHudControlShared() {
    if (g_hudCtrlView) {
        if (g_hudCtrlView->trainerPid == GetCurrentProcessId()) {
            g_hudCtrlView->trainerPid = 0;
        }
        UnmapViewOfFile(g_hudCtrlView);
        g_hudCtrlView = nullptr;
    }
    if (g_hudCtrlMap) {
        CloseHandle(g_hudCtrlMap);
        g_hudCtrlMap = nullptr;
    }
}

static bool isInGameD3D9HudActive() {
    if (!g_hudCtrlView || !g_snap.attached || g_game.pid == 0) return false;
    if (g_hudCtrlView->magic != mrw::HUD_CTRL_MAGIC || g_hudCtrlView->version != mrw::HUD_CTRL_VERSION) return false;
    if (g_hudCtrlView->gamePid != g_game.pid) return false;
    uint32_t hb = g_hudCtrlView->gameHeartbeatMs;
    return (GetTickCount() - hb) < 2000u;
}

static void spawnHudFloat(float wx, float wy, int32_t dmg, bool onEnemy, bool killed) {
    HudOverlayFloat fd{};
    fd.worldX = wx;
    fd.worldY = wy;
    fd.dmg = dmg;
    fd.onEnemy = onEnemy;
    fd.killed = killed;
    fd.spawnMs = GetTickCount();
    uint32_t c = g_hudFloatCounter++;
    fd.jitterX = (static_cast<float>(c % 5) - 2.0f) * 7.0f;
    fd.jitterY = static_cast<float>(c % 3) * 5.0f;
    g_hudOverlayFloats.push_back(fd);
    if (g_hudOverlayFloats.size() > 128) g_hudOverlayFloats.erase(g_hudOverlayFloats.begin());
}

static void updateHudOverlay() {
    syncHudControlShared();
    if (!g_overlayHwnd) return;

    // When dsound.dll is loaded in the target game process, all HUD bars, damage floats
    // and unit buff VFX are rendered directly inside D3D9; keep external GDI overlay hidden.
    if (isInGameD3D9HudActive()) {
        if (g_hudWasActive) {
            g_hudWasActive = false;
            g_hudOverlayFloats.clear();
            g_hudPrevHp.clear();
            g_hudOverlayUnits.clear();
            g_hudLastStagePtr = 0;
        }
        if (g_overlayVisible) {
            ShowWindow(g_overlayHwnd, SW_HIDE);
            g_overlayVisible = false;
        }
        return;
    }

    // Fallback path for unmodded game executables without dsound.dll
    bool want = g_hudShowBars || g_hudShowDmg;
    bool inActiveBattle = g_snap.attached && g_snap.inBattle && want;
    if (!inActiveBattle) {
        if (g_hudWasActive) {
            g_hudWasActive = false;
            g_hudOverlayFloats.clear();
            g_hudPrevHp.clear();
            g_hudLastStagePtr = 0;
            g_hudOverlayUnits.clear();
        }
        if (g_overlayVisible) {
            ShowWindow(g_overlayHwnd, SW_HIDE);
            g_overlayVisible = false;
        }
        return;
    }

    HWND gameHwnd = findGameMainWindow();
    if (!gameHwnd || !IsWindowVisible(gameHwnd) || IsIconic(gameHwnd)) {
        if (g_overlayVisible) {
            ShowWindow(g_overlayHwnd, SW_HIDE);
            g_overlayVisible = false;
        }
        return;
    }
    HWND fg = GetForegroundWindow();
    DWORD fgPid = 0;
    if (fg) GetWindowThreadProcessId(fg, &fgPid);
    DWORD myPid = GetCurrentProcessId();
    if (fg && fgPid != g_game.pid && fgPid != myPid) {
        if (g_overlayVisible) {
            ShowWindow(g_overlayHwnd, SW_HIDE);
            g_overlayVisible = false;
        }
        return;
    }

    if (!g_hudWasActive || g_hudLastStagePtr != g_snap.pageGamePtr) {
        g_hudWasActive = true;
        g_hudLastStagePtr = g_snap.pageGamePtr;
        g_hudOverlayFloats.clear();
        g_hudPrevHp.clear();
    }

    g_hudOverlayUnits.clear();
    uint32_t pg = g_snap.pageGamePtr;
    uint32_t sentinel = 0;
    if (pg > 0x10000 && g_game.read(pg + addr::PG_ROBOT_LIST_HEAD, sentinel) && sentinel > 0x10000) {
        uint32_t node = 0;
        if (g_game.read(sentinel, node)) {
            int safety = 0;
            while (node != 0 && node != sentinel && safety < 512) {
                safety++;
                uint32_t nextNode = 0;
                if (!g_game.read(node, nextNode)) break;
                uint32_t robotPtr = node + addr::NODE_VALUE_OFF;
                int32_t team = -1, hp = 0, maxHp = 0, rid = 0;
                float x = 0.0f, y = 0.0f;
                if (g_game.read(robotPtr + addr::ROBOT_TEAM, team) &&
                    g_game.read(robotPtr + addr::ROBOT_HP, hp) &&
                    g_game.read(robotPtr + addr::ROBOT_MAX_HP, maxHp) &&
                    g_game.read(robotPtr + 0x378, rid) &&
                    g_game.read(robotPtr + 0x1C, x) &&
                    g_game.read(robotPtr + 0x20, y)) {
                    if (hp >= 0 && maxHp > 0 && rid != 0x408 && (team == 0 || team == 1)) {
                        HudOverlayUnit u{ robotPtr, x, y, hp, maxHp, team, rid };
                        g_hudOverlayUnits.push_back(u);
                    }
                }
                node = nextNode;
            }
        }
    }

    std::map<uint32_t, int32_t> newPrev;
    for (const auto& u : g_hudOverlayUnits) {
        auto it = g_hudPrevHp.find(u.ptr);
        if (it != g_hudPrevHp.end()) {
            int32_t oldHp = it->second;
            if (oldHp > 0 && u.hp < oldHp) {
                int32_t dmg = oldHp - u.hp;
                if (dmg > 0) spawnHudFloat(u.x, u.y, dmg, u.team == 1, u.hp <= 0);
            }
        }
        newPrev[u.ptr] = u.hp;
    }
    g_hudPrevHp.swap(newPrev);

    DWORD now = GetTickCount();
    for (size_t i = 0; i < g_hudOverlayFloats.size(); ) {
        if (now - g_hudOverlayFloats[i].spawnMs >= 850) {
            g_hudOverlayFloats.erase(g_hudOverlayFloats.begin() + i);
        } else {
            i++;
        }
    }

    RECT cr{};
    if (!GetClientRect(gameHwnd, &cr) || cr.right <= 0 || cr.bottom <= 0) return;
    POINT origin{0, 0};
    ClientToScreen(gameHwnd, &origin);
    if (!g_overlayVisible || g_overlayX != origin.x || g_overlayY != origin.y ||
        g_overlayW != cr.right || g_overlayH != cr.bottom) {
        g_overlayX = origin.x;
        g_overlayY = origin.y;
        g_overlayW = cr.right;
        g_overlayH = cr.bottom;
        SetWindowPos(g_overlayHwnd, HWND_TOPMOST, origin.x, origin.y, cr.right, cr.bottom,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        ShowWindow(g_overlayHwnd, SW_SHOWNOACTIVATE);
        g_overlayVisible = true;
    }
    InvalidateRect(g_overlayHwnd, nullptr, FALSE);
}

static void paintOverlay(HDC hdc, HWND hWnd) {
    RECT rc{};
    GetClientRect(hWnd, &rc);
    int W = rc.right, H = rc.bottom;
    if (W <= 0 || H <= 0) return;

    HDC scrDc = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(scrDc);
    HBITMAP bmp = CreateCompatibleBitmap(scrDc, W, H);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    RECT full = { 0, 0, W, H };
    HBRUSH brBlack = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(mem, &full, brBlack);
    DeleteObject(brBlack);
    SetBkMode(mem, TRANSPARENT);

    float sxScale = static_cast<float>(W) / 880.0f;
    float syScale = static_cast<float>(H) / 640.0f;
    float uiScale = syScale;
    auto toScreen = [&](float wx, float wy, float& sx, float& sy) {
        sx = (wx + 440.0f) * sxScale;
        sy = (320.0f - wy) * syScale;
    };

    if (g_hudShowBars) {
        float baseBarW = 36.0f * sxScale;
        if (baseBarW < 22.0f) baseBarW = 22.0f;
        float barH = 4.5f * syScale;
        if (barH < 3.0f) barH = 3.0f;
        int pad = static_cast<int>(1.5f * uiScale + 0.5f);
        if (pad < 1) pad = 1;
        for (const auto& u : g_hudOverlayUnits) {
            if (u.hp <= 0) continue;
            float widthMult = 1.0f;
            if (u.maxHp >= 800) widthMult = 1.35f;
            else if (u.maxHp >= 500) widthMult = 1.25f;
            else if (u.maxHp >= 300) widthMult = 1.15f;
            float barW = baseBarW * widthMult;
            float sx, sy;
            toScreen(u.x, u.y, sx, sy);
            int bx = static_cast<int>(sx - barW * 0.5f + 0.5f);
            int by = static_cast<int>(sy - 54.0f * syScale + 0.5f);
            int bw = static_cast<int>(barW + 0.5f);
            int bh = static_cast<int>(barH + 0.5f);
            if (bx + bw < 0 || bx > W || by + bh < 0 || by > H) continue;
            RECT border = { bx - pad, by - pad, bx + bw + pad, by + bh + pad };
            HBRUSH brBorder = CreateSolidBrush(RGB(22, 22, 26));
            FillRect(mem, &border, brBorder);
            DeleteObject(brBorder);
            RECT bg = { bx, by, bx + bw, by + bh };
            HBRUSH brBg = CreateSolidBrush(RGB(52, 56, 64));
            FillRect(mem, &bg, brBg);
            DeleteObject(brBg);
            float ratio = static_cast<float>(u.hp) / static_cast<float>(u.maxHp);
            if (ratio < 0.0f) ratio = 0.0f;
            if (ratio > 1.0f) ratio = 1.0f;
            int fw = static_cast<int>(bw * ratio + 0.5f);
            if (fw > 0) {
                COLORREF col;
                if (u.team == 0) {
                    if (ratio <= 0.30f) col = RGB(235, 70, 62);
                    else if (ratio <= 0.60f) col = RGB(238, 188, 48);
                    else col = RGB(64, 205, 112);
                } else {
                    if (ratio <= 0.30f) col = RGB(235, 70, 62);
                    else col = RGB(242, 128, 52);
                }
                RECT fr = { bx, by, bx + fw, by + bh };
                HBRUSH brFill = CreateSolidBrush(col);
                FillRect(mem, &fr, brFill);
                DeleteObject(brFill);
            }
        }
    }

    if (g_hudShowDmg && !g_hudOverlayFloats.empty()) {
        DWORD now = GetTickCount();
        int fontH = static_cast<int>(14.0f * uiScale + 0.5f);
        if (fontH < 12) fontH = 12;
        HFONT hFont = CreateFontW(-fontH, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        HFONT hKillFont = CreateFontW(-static_cast<int>(fontH * 1.2f + 0.5f), 0, 0, 0, FW_HEAVY, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        HGDIOBJ oldFont = SelectObject(mem, hFont);
        for (const auto& fd : g_hudOverlayFloats) {
            DWORD age = now - fd.spawnMs;
            if (age >= 850) continue;
            float t = static_cast<float>(age) / 850.0f;
            float fade = (t < 0.65f) ? 1.0f : (1.0f - (t - 0.65f) / 0.35f);
            if (fade < 0.0f) fade = 0.0f;
            float rise = t * 34.0f;
            float sx, sy;
            toScreen(fd.worldX + fd.jitterX, fd.worldY, sx, sy);
            float px = sx;
            float py = sy - (48.0f + rise + fd.jitterY) * syScale;
            wchar_t buf[32];
            swprintf(buf, 32, L"-%d", fd.dmg);
            SelectObject(mem, fd.killed ? hKillFont : hFont);
            COLORREF baseCol = fd.onEnemy
                ? (fd.killed ? RGB(255, 150, 40) : RGB(255, 214, 64))
                : RGB(255, 82, 82);
            float f = 0.35f + 0.65f * fade;
            COLORREF col = RGB(static_cast<int>(GetRValue(baseCol) * f),
                               static_cast<int>(GetGValue(baseCol) * f),
                               static_cast<int>(GetBValue(baseCol) * f));
            int len = static_cast<int>(wcslen(buf));
            SIZE sz{};
            GetTextExtentPoint32W(mem, buf, len, &sz);
            int tx = static_cast<int>(px - sz.cx * 0.5f);
            int ty = static_cast<int>(py - sz.cy * 0.5f);
            int sh = static_cast<int>(1.5f * uiScale + 0.5f);
            if (sh < 1) sh = 1;
            SetTextColor(mem, RGB(24, 24, 24));
            TextOutW(mem, tx + sh, ty + sh, buf, len);
            SetTextColor(mem, col);
            TextOutW(mem, tx, ty, buf, len);
        }
        SelectObject(mem, oldFont);
        DeleteObject(hFont);
        DeleteObject(hKillFont);
    }

    BitBlt(hdc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, scrDc);
}

static LRESULT CALLBACK OverlayProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            RECT rc{};
            GetClientRect(hWnd, &rc);
            HBRUSH br = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(dc, &rc, br);
            DeleteObject(br);
            return 1;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hWnd, &ps);
            paintOverlay(dc, hWnd);
            EndPaint(hWnd, &ps);
            return 0;
        }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static void toggleTrainerMini(bool enable) {
    if (!g_hwnd || enable == g_trainerMini) return;

    if (enable) {
        g_trainerMainPlacement = WINDOWPLACEMENT{};
        g_trainerMainPlacement.length = sizeof(WINDOWPLACEMENT);
        GetWindowPlacement(g_hwnd, &g_trainerMainPlacement);
        if (g_trainerMainPlacement.showCmd == SW_SHOWMAXIMIZED) {
            g_trainerMainPlacement.showCmd = SW_SHOWNORMAL;
        }
        g_hasTrainerMainPlacement = true;

        g_hiddenForMini.clear();
        for (HWND ch = GetWindow(g_hwnd, GW_CHILD); ch; ch = GetWindow(ch, GW_HWNDNEXT)) {
            if (ch == g_miniStatus || ch == g_miniRestoreBtn) continue;
            bool vis = IsWindowVisible(ch) != FALSE;
            g_hiddenForMini.push_back({ch, vis});
            if (vis) ShowWindow(ch, SW_HIDE);
        }

        g_trainerMini = true;
        if (g_miniStatus) {
            ShowWindow(g_miniStatus, SW_SHOW);
            applyMiniStatusText();
        }
        if (g_miniRestoreBtn) ShowWindow(g_miniRestoreBtn, SW_SHOW);
        SetWindowTextW(g_hwnd, L"迷你机器人战争修改器 [迷你]");

        RECT rc = {0, 0, 396, 42};
        DWORD style = static_cast<DWORD>(GetWindowLongPtrW(g_hwnd, GWL_STYLE));
        DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(g_hwnd, GWL_EXSTYLE));
        AdjustWindowRectEx(&rc, style, FALSE, exStyle);
        int winW = rc.right - rc.left;
        int winH = rc.bottom - rc.top;
        RECT cur{};
        GetWindowRect(g_hwnd, &cur);

        HMONITOR mon = MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{}; mi.cbSize = sizeof(mi);
        if (mon && GetMonitorInfoW(mon, &mi)) {
            if (cur.left < mi.rcWork.left) cur.left = mi.rcWork.left;
            if (cur.top < mi.rcWork.top) cur.top = mi.rcWork.top;
            if (cur.left + winW > mi.rcWork.right) cur.left = mi.rcWork.right - winW;
            if (cur.top + winH > mi.rcWork.bottom) cur.top = mi.rcWork.bottom - winH;
        }
        SetWindowPos(g_hwnd, nullptr, cur.left, cur.top, winW, winH,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    } else {
        if (g_miniStatus) ShowWindow(g_miniStatus, SW_HIDE);
        if (g_miniRestoreBtn) ShowWindow(g_miniRestoreBtn, SW_HIDE);

        for (auto& item : g_hiddenForMini) {
            if (item.second && IsWindow(item.first)) {
                ShowWindow(item.first, SW_SHOW);
            }
        }
        g_hiddenForMini.clear();
        g_trainerMini = false;
        SetWindowTextW(g_hwnd, L"迷你机器人战争修改器 (MRW Trainer)");

        if (g_hasTrainerMainPlacement) {
            g_trainerMainPlacement.showCmd = SW_SHOWNORMAL;
            SetWindowPlacement(g_hwnd, &g_trainerMainPlacement);
        }
        switchTab(g_activeTab);
        RedrawWindow(g_hwnd, nullptr, nullptr,
                     RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_ERASE);
    }

    setLog(g_trainerMini ? L"已切换为迷你窗口（按 F5 或点「展开」恢复原窗口）。" : L"已切换回原窗口。");
    updateUI();
}

static void toggleGameMiniWindow(bool enable) {
    if (enable == g_gameMini) {
        if (HWND chk = findCtrl(IDC_CHK_GAME_MINI)) setCtrlCheck(IDC_CHK_GAME_MINI, g_gameMini);
        return;
    }
    if (!g_snap.attached) {
        setLog(L"未检测到运行中的游戏进程。");
        if (HWND chk = findCtrl(IDC_CHK_GAME_MINI)) setCtrlCheck(IDC_CHK_GAME_MINI, false);
        return;
    }
    HWND hwnd = findGameMainWindow();
    if (!hwnd) {
        setLog(L"未找到游戏窗口。");
        if (HWND chk = findCtrl(IDC_CHK_GAME_MINI)) setCtrlCheck(IDC_CHK_GAME_MINI, g_gameMini);
        return;
    }

    if (enable) {
        RECT cr{};
        GetClientRect(hwnd, &cr);
        int origW = cr.right - cr.left;
        int origH = cr.bottom - cr.top;

        g_gameMainPlacement = WINDOWPLACEMENT{};
        g_gameMainPlacement.length = sizeof(WINDOWPLACEMENT);
        GetWindowPlacement(hwnd, &g_gameMainPlacement);
        g_hasGameMainPlacement = true;

        if (IsIconic(hwnd) || IsZoomed(hwnd)) {
            ShowWindow(hwnd, SW_RESTORE);
        }

        if (origW < 160 || origH < 120) {
            origW = 800;
            origH = 600;
        }
        int targetH = 720;
        if (targetH > origH) targetH = origH;
        int targetW = origW * targetH / origH;
        if (targetW < 180) targetW = 180;

        RECT wr = {0, 0, targetW, targetH};
        DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
        DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
        AdjustWindowRectEx(&wr, style, FALSE, exStyle);
        int winW = wr.right - wr.left;
        int winH = wr.bottom - wr.top;

        RECT cur{};
        GetWindowRect(hwnd, &cur);
        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{}; mi.cbSize = sizeof(mi);
        if (mon && GetMonitorInfoW(mon, &mi)) {
            if (cur.left < mi.rcWork.left) cur.left = mi.rcWork.left;
            if (cur.top < mi.rcWork.top) cur.top = mi.rcWork.top;
            if (cur.left + winW > mi.rcWork.right) cur.left = mi.rcWork.right - winW;
            if (cur.top + winH > mi.rcWork.bottom) cur.top = mi.rcWork.bottom - winH;
            if (cur.left < mi.rcWork.left) cur.left = mi.rcWork.left;
            if (cur.top < mi.rcWork.top) cur.top = mi.rcWork.top;
        }
        SetWindowPos(hwnd, nullptr, cur.left, cur.top, winW, winH,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        g_gameMini = true;

        // Sync the game's internal client-size fields so its mouse coordinate scaling matches the mini window
        if (g_snap.appPtr > 0x10000) {
            g_savedGameWinW = 0;
            g_savedGameWinH = 0;
            if (g_game.read(g_snap.appPtr + addr::APP_WIN_WIDTH, g_savedGameWinW) &&
                g_game.read(g_snap.appPtr + addr::APP_WIN_HEIGHT, g_savedGameWinH)) {
                g_hasSavedGameWinDims = true;
                g_gameMiniAppPtr = g_snap.appPtr;
            }
            RECT actualCr{};
            if (GetClientRect(hwnd, &actualCr) && actualCr.right > 0 && actualCr.bottom > 0) {
                g_game.write(g_snap.appPtr + addr::APP_WIN_WIDTH, static_cast<int32_t>(actualCr.right));
                g_game.write(g_snap.appPtr + addr::APP_WIN_HEIGHT, static_cast<int32_t>(actualCr.bottom));
            }
        }

        g_gameMini = true;
        wchar_t msg[160];
        swprintf(msg, 160, L"游戏窗口已缩为迷你窗口（%dx%d，按 F4 恢复原窗口）。", targetW, targetH);
        setLog(msg);
    } else {
        if (g_hasGameMainPlacement) {
            SetWindowPlacement(hwnd, &g_gameMainPlacement);
        } else {
            ShowWindow(hwnd, SW_RESTORE);
        }
        if (g_hasSavedGameWinDims && g_gameMiniAppPtr > 0x10000) {
            g_game.write(g_gameMiniAppPtr + addr::APP_WIN_WIDTH, g_savedGameWinW);
            g_game.write(g_gameMiniAppPtr + addr::APP_WIN_HEIGHT, g_savedGameWinH);
        }
        g_hasSavedGameWinDims = false;
        g_gameMiniAppPtr = 0;
        g_gameMini = false;
        setLog(L"游戏窗口已恢复原窗口大小（按 F4 可再次缩为迷你窗）。");
    }

    if (HWND chk = findCtrl(IDC_CHK_GAME_MINI)) {
        setCtrlCheck(IDC_CHK_GAME_MINI, g_gameMini);
    }
}

// =========================================================================
// Command Dispatcher (Shared by Main Window & Tab Panels)
// =========================================================================
static void handleCommand(int id, int notifyCode = 0) {
    switch (id) {
        case IDC_CHK_GAME_MINI:
            toggleGameMiniWindow(getCtrlCheck(IDC_CHK_GAME_MINI) != 0);
            break;
        case IDC_BTN_TRAINER_MINI:
            toggleTrainerMini(!g_trainerMini);
            break;
        case IDC_BTN_MINI_RESTORE:
            toggleTrainerMini(false);
            break;
        case IDC_CHK_TOPMOST: {
            bool top = getCtrlCheck(IDC_CHK_TOPMOST);
            SetWindowPos(g_hwnd, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE);
            break;
        }
        case IDC_CHK_NO_BG_PAUSE:
            actionToggleNoBgPause(getCtrlCheck(IDC_CHK_NO_BG_PAUSE));
            break;
        // Tab 0
        case IDC_BTN_SET_ENERGY:
            refreshSnapshot();
            actionSetEnergy(readIntFromEdit(IDC_EDIT_ENERGY, addr::MAX_ENERGY_SAFE));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_ADD_ENERGY:
            refreshSnapshot();
            actionSetEnergy(g_snap.energy + 500);
            refreshSnapshot();
            updateUI();
            break;
        case IDC_CHK_LOCK_ENERGY:
            g_lockEnergy = getCtrlCheck(IDC_CHK_LOCK_ENERGY);
            setLog(g_lockEnergy ? L"已开启：锁定局内水晶" : L"已关闭：锁定局内水晶");
            break;

        case IDC_BTN_SET_PARTS:
            refreshSnapshot();
            actionSetParts(readIntFromEdit(IDC_EDIT_PARTS, 99999));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_ADD_PARTS:
            refreshSnapshot();
            actionSetParts(g_snap.parts + 10000);
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_MAX_PARTS:
            refreshSnapshot();
            actionSetParts(addr::MAX_PARTS_SAFE);
            refreshSnapshot();
            updateUI();
            break;

        case IDC_BTN_INSTANT_WIN:
            actionInstantWin();
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_UNLOCK_STAGE:
            refreshSnapshot();
            actionSetUnlockedStage(readIntFromEdit(IDC_EDIT_UNLOCK_STAGE, addr::MAX_STAGE_ID));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_UNLOCK_ALL:
            refreshSnapshot();
            actionUnlockAllStages();
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_UNLOCK_ROBOTS:
            refreshSnapshot();
            actionUnlockAllRobots();
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_SET_SLOTS:
            refreshSnapshot();
            actionSetCardSlots(readIntFromEdit(IDC_EDIT_SLOTS, 6));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_REPAIR_SAVE:
            refreshSnapshot();
            actionRepairShopAndSlots();
            refreshSnapshot();
            updateUI();
            break;

        // Tab 1
        case IDC_CHK_NO_COOLDOWN:
            g_noCooldown = getCtrlCheck(IDC_CHK_NO_COOLDOWN);
            setLog(g_noCooldown ? L"已开启：卡牌零冷却" : L"已关闭：卡牌零冷却");
            break;
        case IDC_CHK_GOD_BASE:
            g_godBase = getCtrlCheck(IDC_CHK_GOD_BASE);
            setLog(g_godBase ? L"已开启：基地满血无敌" : L"已关闭：基地满血无敌");
            break;
        case IDC_CHK_HUD_BARS:
            g_hudShowBars = getCtrlCheck(IDC_CHK_HUD_BARS);
            syncHudControlShared();
            setLog(g_hudShowBars ? L"已开启：游戏内血条显示" : L"已关闭：游戏内血条显示");
            break;
        case IDC_CHK_HUD_DMG:
            g_hudShowDmg = getCtrlCheck(IDC_CHK_HUD_DMG);
            syncHudControlShared();
            setLog(g_hudShowDmg ? L"已开启：游戏内伤害数字显示" : L"已关闭：游戏内伤害数字显示");
            break;
        case IDC_BTN_KILL_ENEMIES:
            actionKillEnemies();
            refreshSnapshot();
            updateUI();
            break;

        // Tab 2
        case IDC_BTN_NEXT_WAVE:
            actionTriggerNextWave(false);
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_FINAL_WAVE:
            actionTriggerNextWave(true);
            refreshSnapshot();
            updateUI();
            break;
        case IDC_CHK_PAUSE_SPAWN:
            actionTogglePauseSpawn(getCtrlCheck(IDC_CHK_PAUSE_SPAWN));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_CHK_NO_SETTLE:
            actionToggleNoSettle(getCtrlCheck(IDC_CHK_NO_SETTLE));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_SPAWN_ENEMY:
            actionStartManualSpawn(readIntFromEdit(IDC_EDIT_SPAWN_NUM, 1));
            break;
        case IDC_BTN_SPAWN_3:
            actionStartManualSpawn(3);
            break;
        case IDC_BTN_SPAWN_5:
            actionStartManualSpawn(5);
            break;

        // Tab 3: Mini-Game
        case IDC_BTN_APPLY_MINIGAME:
            actionApplyMiniGame();
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_RESTORE_STAGE:
            actionRestoreBeforeMiniGame();
            refreshSnapshot();
            updateUI();
            break;

        // Tab 4: Stage Difficulty
        case IDC_BTN_APPLY_LEN_WAVE:
            refreshSnapshot();
            applyStageLengthAndWaves(
                readIntFromEdit(IDC_EDIT_STAGE_LEN, 180),
                readIntFromEdit(IDC_EDIT_WAVE_NUM, 6));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_LEN_1X:
        case IDC_BTN_LEN_15X:
        case IDC_BTN_LEN_2X:
        case IDC_BTN_LEN_3X: {
            refreshSnapshot();
            if (!g_snap.attached || !g_snap.inBattle || !g_stageBase.valid) {
                setLog(L"进入战斗关卡后才能快捷调整时长。");
                break;
            }
            int origSec = g_stageBase.waveTotal / 60;
            int origW   = estimateWaveCount(g_stageBase.waveTotal, g_stageBase.waveStartS,
                                            g_stageBase.waveIntvS, g_stageBase.finalWaveFlag);
            double mul = (id == IDC_BTN_LEN_1X) ? 1.0 : (id == IDC_BTN_LEN_15X) ? 1.5 : (id == IDC_BTN_LEN_2X) ? 2.0 : 3.0;
            int newSec = static_cast<int>(origSec * mul + 0.5);
            int newW   = static_cast<int>(origW * mul + 0.5);
            if (newW < 1) newW = 1;
            wchar_t tmp[32];
            swprintf(tmp, 32, L"%d", newSec);
            setCtrlText(IDC_EDIT_STAGE_LEN, tmp);
            swprintf(tmp, 32, L"%d", newW);
            setCtrlText(IDC_EDIT_WAVE_NUM, tmp);
            applyStageLengthAndWaves(newSec, newW);
            refreshSnapshot();
            updateUI();
            break;
        }
        case IDC_BTN_APPLY_SPAWN:
            refreshSnapshot();
            applySpawnAmounts(
                readIntFromEdit(IDC_EDIT_DIFF_WCNT, 10),
                readIntFromEdit(IDC_EDIT_DIFF_WINC, 2),
                readIntFromEdit(IDC_EDIT_DIFF_WMAX, 30),
                readIntFromEdit(IDC_EDIT_DIFF_NINTV, 4));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_APPLY_HP:
            refreshSnapshot();
            applyEnemyHpPercent(readIntFromEdit(IDC_EDIT_HP_PCT, 100));
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_HP_50:
        case IDC_BTN_HP_100:
        case IDC_BTN_HP_150:
        case IDC_BTN_HP_200:
        case IDC_BTN_HP_300: {
            refreshSnapshot();
            int pct = (id == IDC_BTN_HP_50) ? 50 : (id == IDC_BTN_HP_100) ? 100 :
                      (id == IDC_BTN_HP_150) ? 150 : (id == IDC_BTN_HP_200) ? 200 : 300;
            wchar_t tmp[32];
            swprintf(tmp, 32, L"%d", pct);
            setCtrlText(IDC_EDIT_HP_PCT, tmp);
            applyEnemyHpPercent(pct);
            refreshSnapshot();
            updateUI();
            break;
        }
        case IDC_CHK_AUTO_DIFF:
            g_autoDiff = getCtrlCheck(IDC_CHK_AUTO_DIFF);
            setLog(g_autoDiff ? L"已开启：进入新关卡时自动应用当前难度参数。" : L"已关闭：新关卡自动应用难度。");
            break;
        case IDC_BTN_APPLY_ALL_DIFF:
            refreshSnapshot();
            actionApplyAllDifficulty(false);
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_RESET_DIFF:
            refreshSnapshot();
            actionResetStageDifficulty();
            refreshSnapshot();
            updateUI();
            break;

        // Enemy Weights
        case IDC_BTN_WT_APPLY:
            actionApplyEnemyWeights();
            refreshSnapshot();
            updateUI();
            break;
        case IDC_BTN_WT_RESET:
            actionResetEnemyWeights();
            refreshSnapshot();
            updateUI();
            break;

        // Player Unit Editor
        case IDC_COMBO_PUNIT:
            if (notifyCode == CBN_SELCHANGE) {
                loadSelectedPlayerUnitToEdits();
            }
            break;
        case IDC_BTN_PUNIT_APPLY:
            actionApplyPlayerUnit();
            break;
        case IDC_BTN_PUNIT_RESET:
            actionResetPlayerUnit(false);
            break;
        case IDC_BTN_PUNIT_RESETALL:
            actionResetPlayerUnit(true);
            break;
        case IDC_CHK_PUNIT_AUTO:
            g_autoPlayerUnits = getCtrlCheck(IDC_CHK_PUNIT_AUTO);
            setLog(g_autoPlayerUnits ? L"已开启：进新关自动应用已改我方单位" : L"已关闭：进新关自动应用已改我方单位");
            break;

        // Enemy Unit Editor
        case IDC_COMBO_EUNIT:
            if (notifyCode == CBN_SELCHANGE) {
                loadSelectedEnemyUnitToEdits();
            }
            break;
        case IDC_BTN_EUNIT_APPLY:
            actionApplyEnemyUnit();
            break;
        case IDC_BTN_EUNIT_RESET:
            actionResetEnemyUnit(false);
            break;
        case IDC_BTN_EUNIT_RESETALL:
            actionResetEnemyUnit(true);
            break;
        case IDC_CHK_EUNIT_AUTO:
            g_autoEnemyUnits = getCtrlCheck(IDC_CHK_EUNIT_AUTO);
            setLog(g_autoEnemyUnits ? L"已开启：进新关自动应用已改敌方单位" : L"已关闭：进新关自动应用已改敌方单位");
            break;
    }
}

static WNDPROC g_origWeightEditProc = nullptr;

static bool isWeightEditId(int id) {
    return (id >= IDC_EDIT_WT_BASE && id < IDC_EDIT_WT_BASE + 8) ||
           (id >= IDC_EDIT_WT_NINC_BASE && id < IDC_EDIT_WT_NINC_BASE + 8) ||
           (id >= IDC_EDIT_WT_WAVE_BASE && id < IDC_EDIT_WT_WAVE_BASE + 8) ||
           (id >= IDC_EDIT_WT_WINC_BASE && id < IDC_EDIT_WT_WINC_BASE + 8);
}

static bool handleWeightMouseWheel(WPARAM wParam) {
    if (g_activeTab != 3) return false;
    int wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
    if (wheelDelta == 0) return false;

    POINT pt{};
    GetCursorPos(&pt);
    HWND hTarget = WindowFromPoint(pt);
    int id = hTarget ? GetDlgCtrlID(hTarget) : 0;
    if (!isWeightEditId(id)) {
        HWND hFocus = GetFocus();
        int fid = hFocus ? GetDlgCtrlID(hFocus) : 0;
        if (isWeightEditId(fid)) {
            hTarget = hFocus;
            id = fid;
        } else {
            return false;
        }
    }
    if (!IsWindowEnabled(hTarget)) return false;

    int step = (GET_KEYSTATE_WPARAM(wParam) & MK_SHIFT) ? 5 : 1;
    int delta = (wheelDelta > 0) ? step : -step;

    wchar_t buf[64] = {};
    GetWindowTextW(hTarget, buf, 63);
    wchar_t* endPtr = nullptr;
    double v = wcstod(buf, &endPtr);
    if (endPtr == buf) v = 0.0;
    v += static_cast<double>(delta);
    if (v < 0.0) v = 0.0;
    if (v > 9999.0) v = 9999.0;

    int32_t iv = static_cast<int32_t>(v + 0.5);
    wchar_t out[32];
    if (std::fabs(v - static_cast<double>(iv)) < 0.05) {
        swprintf(out, 32, L"%d", iv);
    } else {
        swprintf(out, 32, L"%.1f", v);
    }
    SetWindowTextW(hTarget, out);
    SendMessageW(hTarget, EM_SETSEL, 0, -1);
    return true;
}

static LRESULT CALLBACK WeightEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_MOUSEWHEEL && handleWeightMouseWheel(wParam)) {
        return 0;
    }
    return CallWindowProcW(g_origWeightEditProc, hWnd, msg, wParam, lParam);
}

// =========================================================================
// Tab Panel Window Procedure (Dedicated clean white container per tab)
// =========================================================================
static LRESULT CALLBACK TabPanelProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_MOUSEWHEEL:
            if (handleWeightMouseWheel(wParam)) return 0;
            break;
        case WM_COMMAND:
            handleCommand(LOWORD(wParam), HIWORD(wParam));
            return 0;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(32, 36, 42));
            return reinterpret_cast<INT_PTR>(g_brTabBg);
        }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

// =========================================================================
// UI Layout Helper (Dedicated Tab Panels, Zero GroupBox Clipping!)
// =========================================================================
static HWND makeCtrl(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style,
                     int x, int y, int w, int h, int id, HFONT font = nullptr) {
    DWORD exStyle = (wcscmp(cls, L"EDIT") == 0) ? WS_EX_CLIENTEDGE : 0;
    HWND hCtrl = CreateWindowExW(
        exStyle, cls, text, WS_CHILD | WS_VISIBLE | style,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<intptr_t>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(hCtrl, WM_SETFONT, reinterpret_cast<WPARAM>(font ? font : g_fontMain), TRUE);
    return hCtrl;
}

static HWND makeGroupBox(HWND parent, const wchar_t* title, int x, int y, int w, int h) {
    HWND hGb = makeCtrl(parent, L"BUTTON", title, BS_GROUPBOX, x, y, w, h, 0, g_fontBold);
    // Always place GroupBox at the bottom of Z-order so interior controls paint & click cleanly!
    SetWindowPos(hGb, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    return hGb;
}

static void createControls() {
    const int M = 16;
    const int W = 708; // Client width = 740

    // Header / Always-visible status bar
    makeCtrl(g_hwnd, L"STATIC", L"迷你机器人战争修改器", SS_LEFT, M, 10, 224, 28, 0, g_fontTitle);
    makeCtrl(g_hwnd, L"BUTTON", L"失焦不暂停", BS_AUTOCHECKBOX, 256, 13, 108, 24, IDC_CHK_NO_BG_PAUSE);
    makeCtrl(g_hwnd, L"BUTTON", L"窗口置顶", BS_AUTOCHECKBOX, 372, 13, 94, 24, IDC_CHK_TOPMOST);
    makeCtrl(g_hwnd, L"BUTTON", L"游戏迷你 [F4]", BS_AUTOCHECKBOX, 474, 13, 122, 24, IDC_CHK_GAME_MINI);
    makeCtrl(g_hwnd, L"BUTTON", L"收起 [F5]", BS_PUSHBUTTON, 604, 10, 120, 28, IDC_BTN_TRAINER_MINI);
    makeCtrl(g_hwnd, L"STATIC", L"● 正在搜索游戏进程...", SS_LEFT, M, 44, W, 24, IDC_STATUS_LABEL, g_fontBold);

    // Tab Control (2-row multiline, 4 + 4 tabs)
    g_tabCtrl = CreateWindowExW(
        0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TCS_MULTILINE | TCS_FIXEDWIDTH,
        M, 74, W, 466, g_hwnd, reinterpret_cast<HMENU>(static_cast<intptr_t>(IDC_TAB_MAIN)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(g_tabCtrl, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontBold), TRUE);
    TabCtrl_SetItemSize(g_tabCtrl, (W - 16) / 4, 28);

    const wchar_t* tabTitles[TAB_COUNT] = {
        L"战斗辅助",
        L"波次刷怪",
        L"关卡难度",
        L"敌军比重",
        L"我方单位",
        L"敌方单位",
        L"存档解锁",
        L"小游戏",
    };
    TCITEMW tie{};
    tie.mask = TCIF_TEXT;
    for (int t = 0; t < TAB_COUNT; ++t) {
        tie.pszText = const_cast<LPWSTR>(tabTitles[t]);
        TabCtrl_InsertItem(g_tabCtrl, t, &tie);
    }

    // Compute exact interior client rect of TabControl
    RECT tabRc = { M, 74, M + W, 74 + 466 };
    TabCtrl_AdjustRect(g_tabCtrl, FALSE, &tabRc);
    int px = tabRc.left + 2;
    int py = tabRc.top + 2;
    int pw = (tabRc.right - tabRc.left) - 4;
    int ph = (tabRc.bottom - tabRc.top) - 4;

    HINSTANCE hInst = GetModuleHandleW(nullptr);
    for (int t = 0; t < TAB_COUNT; ++t) {
        g_tabPanels[t] = CreateWindowExW(
            0, L"MRWTabPanelClass", L"",
            WS_CHILD | WS_CLIPSIBLINGS | (t == 0 ? WS_VISIBLE : 0),
            px, py, pw, ph, g_hwnd, nullptr, hInst, nullptr);
        SetWindowPos(g_tabPanels[t], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    SetWindowPos(g_tabCtrl, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    const int TX = 12;
    const int TW = pw - 24;
    const int R  = TX + TW - 14;

    // =====================================================================
    // Tab 0: Battle Assists
    // =====================================================================
    {
        HWND p0 = g_tabPanels[0];
        int y1 = 10;
        int r1 = y1 + 32;
        makeCtrl(p0, L"STATIC", L"局内水晶:", SS_LEFT, TX + 14, r1 + 4, 78, 22, 0);
        makeCtrl(p0, L"STATIC", L"当前：--", SS_LEFT, TX + 96, r1 + 4, 150, 22, IDC_VAL_ENERGY);
        makeCtrl(p0, L"EDIT", L"9990", ES_NUMBER | ES_AUTOHSCROLL, TX + 252, r1, 96, 26, IDC_EDIT_ENERGY);
        makeCtrl(p0, L"BUTTON", L"修改", BS_PUSHBUTTON, TX + 356, r1 - 1, 74, 28, IDC_BTN_SET_ENERGY);
        makeCtrl(p0, L"BUTTON", L"+500", BS_PUSHBUTTON, TX + 438, r1 - 1, 74, 28, IDC_BTN_ADD_ENERGY);
        makeCtrl(p0, L"BUTTON", L"锁定 [F6]", BS_AUTOCHECKBOX, TX + 524, r1 + 2, R - (TX + 524), 24, IDC_CHK_LOCK_ENERGY);

        int r2 = y1 + 78;
        makeCtrl(p0, L"BUTTON", L"卡牌零冷却 [F8]", BS_AUTOCHECKBOX, TX + 14, r2 + 4, 148, 24, IDC_CHK_NO_COOLDOWN);
        makeCtrl(p0, L"BUTTON", L"基地无敌 [F9]", BS_AUTOCHECKBOX, TX + 172, r2 + 4, 134, 24, IDC_CHK_GOD_BASE);
        makeCtrl(p0, L"BUTTON", L"清屏秒杀 [F10]", BS_PUSHBUTTON, TX + 318, r2, 156, 32, IDC_BTN_KILL_ENEMIES);
        makeCtrl(p0, L"BUTTON", L"三星过关 [F7]", BS_PUSHBUTTON, TX + 486, r2, R - (TX + 486), 32, IDC_BTN_INSTANT_WIN, g_fontBold);
        makeGroupBox(p0, L" 局内战斗", TX, y1, TW, 128);

        int y2 = y1 + 140;
        int hRow = y2 + 32;
        makeCtrl(p0, L"BUTTON", L"显示单位血条", BS_AUTOCHECKBOX, TX + 14, hRow, 170, 26, IDC_CHK_HUD_BARS);
        makeCtrl(p0, L"BUTTON", L"显示命中伤害数字", BS_AUTOCHECKBOX, TX + 204, hRow, 198, 26, IDC_CHK_HUD_DMG);
        makeGroupBox(p0, L" 画面叠加显示", TX, y2, TW, 78);

        int y3 = y2 + 90;
        int k1 = y3 + 30;
        int colW = (TW - 44) / 2;
        int col2X = TX + 16 + colW + 14;
        makeCtrl(p0, L"STATIC", L"F4  —  游戏迷你窗口", SS_LEFT, TX + 16, k1,      colW, 22, 0);
        makeCtrl(p0, L"STATIC", L"F5  —  收起 / 展开修改器", SS_LEFT, col2X, k1,      colW, 22, 0);
        makeCtrl(p0, L"STATIC", L"F6  —  锁定局内水晶", SS_LEFT, TX + 16, k1 + 28, colW, 22, 0);
        makeCtrl(p0, L"STATIC", L"F7  —  当前关三星过关", SS_LEFT, col2X, k1 + 28, colW, 22, 0);
        makeCtrl(p0, L"STATIC", L"F8  —  出战卡牌零冷却", SS_LEFT, TX + 16, k1 + 56, colW, 22, 0);
        makeCtrl(p0, L"STATIC", L"F9  —  基地满血无敌", SS_LEFT, col2X, k1 + 56, colW, 22, 0);
        makeCtrl(p0, L"STATIC", L"F10 —  清屏秒杀敌军", SS_LEFT, TX + 16, k1 + 84, colW, 22, 0);
        makeGroupBox(p0, L" 快捷键", TX, y3, TW, 146);
    }

    // =====================================================================
    // Tab 1: Wave & Enemy Spawn Controls
    // =====================================================================
    {
        HWND p1 = g_tabPanels[1];
        int y1 = 12;
        makeCtrl(p1, L"STATIC", L"状态：未进入战斗关卡", SS_LEFT, TX + 14, y1 + 30, TW - 28, 22, IDC_VAL_WAVE_INFO);

        int w1 = y1 + 64;
        makeCtrl(p1, L"BUTTON", L"立即下一波", BS_PUSHBUTTON, TX + 14, w1, 186, 32, IDC_BTN_NEXT_WAVE, g_fontBold);
        makeCtrl(p1, L"BUTTON", L"直接最终波", BS_PUSHBUTTON, TX + 214, w1, 180, 32, IDC_BTN_FINAL_WAVE);
        makeCtrl(p1, L"BUTTON", L"暂停刷怪与倒计时", BS_AUTOCHECKBOX, TX + 412, w1 + 4, R - (TX + 412), 24, IDC_CHK_PAUSE_SPAWN);

        int w2 = y1 + 110;
        makeCtrl(p1, L"BUTTON", L"保持关卡不结算", BS_AUTOCHECKBOX, TX + 14, w2, 240, 26, IDC_CHK_NO_SETTLE);
        makeGroupBox(p1, L" 波次控制", TX, y1, TW, 152);

        int spY = y1 + 168;
        int sp1 = spY + 34;
        makeCtrl(p1, L"STATIC", L"选择敌军:", SS_LEFT, TX + 14, sp1 + 4, 78, 22, 0);
        HWND hCombo = makeCtrl(p1, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                               TX + 96, sp1, 410, 240, IDC_COMBO_ENEMY);
        SendMessageW(hCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"进入关卡后读取本关敌军"));
        SendMessageW(hCombo, CB_SETCURSEL, 0, 0);

        makeCtrl(p1, L"STATIC", L"数量:", SS_LEFT, TX + 520, sp1 + 4, 46, 22, 0);
        makeCtrl(p1, L"EDIT", L"1", ES_NUMBER | ES_AUTOHSCROLL, TX + 570, sp1, R - (TX + 570), 26, IDC_EDIT_SPAWN_NUM);

        int sp2 = spY + 82;
        makeCtrl(p1, L"BUTTON", L"生成指定数量", BS_PUSHBUTTON, TX + 14, sp2, 226, 32, IDC_BTN_SPAWN_ENEMY, g_fontBold);
        makeCtrl(p1, L"BUTTON", L"刷 3 只", BS_PUSHBUTTON, TX + 256, sp2, 186, 32, IDC_BTN_SPAWN_3);
        makeCtrl(p1, L"BUTTON", L"刷 5 只", BS_PUSHBUTTON, TX + 458, sp2, R - (TX + 458), 32, IDC_BTN_SPAWN_5);
        makeGroupBox(p1, L" 手动刷怪", TX, spY, TW, 136);
    }

    // =====================================================================
    // Tab 2: Stage Difficulty
    // =====================================================================
    {
        HWND p2 = g_tabPanels[2];
        int y1 = 10;
        makeCtrl(p2, L"STATIC", L"状态：未进入战斗关卡", SS_LEFT, TX + 14, y1 + 28, TW - 28, 22, IDC_VAL_DIFF_INFO);

        int d1 = y1 + 58;
        makeCtrl(p2, L"STATIC", L"关卡时长(秒):", SS_LEFT, TX + 14, d1 + 4, 106, 22, 0);
        makeCtrl(p2, L"EDIT", L"240", ES_NUMBER | ES_AUTOHSCROLL, TX + 124, d1, 76, 26, IDC_EDIT_STAGE_LEN);
        makeCtrl(p2, L"STATIC", L"总波数:", SS_LEFT, TX + 216, d1 + 4, 62, 22, 0);
        makeCtrl(p2, L"EDIT", L"8", ES_NUMBER | ES_AUTOHSCROLL, TX + 282, d1, 68, 26, IDC_EDIT_WAVE_NUM);
        makeCtrl(p2, L"BUTTON", L"应用时长与波数", BS_PUSHBUTTON, TX + 368, d1 - 1, R - (TX + 368), 30, IDC_BTN_APPLY_LEN_WAVE, g_fontBold);

        int d2 = y1 + 102;
        makeCtrl(p2, L"STATIC", L"快捷倍率:", SS_LEFT, TX + 14, d2 + 4, 82, 22, 0);
        int qx = TX + 102;
        int qw = (R - qx - 36) / 4;
        makeCtrl(p2, L"BUTTON", L"原版 1x",   BS_PUSHBUTTON, qx,              d2, qw, 28, IDC_BTN_LEN_1X);
        makeCtrl(p2, L"BUTTON", L"1.5x 时长", BS_PUSHBUTTON, qx + (qw + 12),     d2, qw, 28, IDC_BTN_LEN_15X);
        makeCtrl(p2, L"BUTTON", L"2x 时长",   BS_PUSHBUTTON, qx + (qw + 12) * 2, d2, qw, 28, IDC_BTN_LEN_2X);
        makeCtrl(p2, L"BUTTON", L"3x 时长",   BS_PUSHBUTTON, qx + (qw + 12) * 3, d2, R - (qx + (qw + 12) * 3), 28, IDC_BTN_LEN_3X);
        makeGroupBox(p2, L" 关卡时长与波数", TX, y1, TW, 146);

        int y2 = y1 + 158;
        int s1 = y2 + 32;
        makeCtrl(p2, L"STATIC", L"每波:", SS_LEFT, TX + 14, s1 + 4, 44, 22, 0);
        makeCtrl(p2, L"EDIT", L"12", ES_NUMBER | ES_AUTOHSCROLL, TX + 60, s1, 52, 26, IDC_EDIT_DIFF_WCNT);
        makeCtrl(p2, L"STATIC", L"递增:", SS_LEFT, TX + 122, s1 + 4, 44, 22, 0);
        makeCtrl(p2, L"EDIT", L"2", ES_NUMBER | ES_AUTOHSCROLL, TX + 168, s1, 46, 26, IDC_EDIT_DIFF_WINC);
        makeCtrl(p2, L"STATIC", L"上限:", SS_LEFT, TX + 224, s1 + 4, 44, 22, 0);
        makeCtrl(p2, L"EDIT", L"30", ES_NUMBER | ES_AUTOHSCROLL, TX + 270, s1, 52, 26, IDC_EDIT_DIFF_WMAX);
        makeCtrl(p2, L"STATIC", L"间隔(秒):", SS_LEFT, TX + 334, s1 + 4, 72, 22, 0);
        makeCtrl(p2, L"EDIT", L"4", ES_NUMBER | ES_AUTOHSCROLL, TX + 410, s1, 52, 26, IDC_EDIT_DIFF_NINTV);
        makeCtrl(p2, L"BUTTON", L"应用出怪", BS_PUSHBUTTON, TX + 478, s1 - 1, R - (TX + 478), 30, IDC_BTN_APPLY_SPAWN);

        int s2 = y2 + 78;
        makeCtrl(p2, L"STATIC", L"怪物血量(%):", SS_LEFT, TX + 14, s2 + 4, 102, 22, 0);
        makeCtrl(p2, L"EDIT", L"100", ES_NUMBER | ES_AUTOHSCROLL, TX + 120, s2, 68, 26, IDC_EDIT_HP_PCT);
        makeCtrl(p2, L"BUTTON", L"应用", BS_PUSHBUTTON, TX + 196, s2 - 1, 68, 28, IDC_BTN_APPLY_HP);
        int hx = TX + 276;
        int hw = (R - hx - 32) / 5;
        makeCtrl(p2, L"BUTTON", L"50%",  BS_PUSHBUTTON, hx,              s2 - 1, hw, 28, IDC_BTN_HP_50);
        makeCtrl(p2, L"BUTTON", L"100%", BS_PUSHBUTTON, hx + (hw + 8),     s2 - 1, hw, 28, IDC_BTN_HP_100);
        makeCtrl(p2, L"BUTTON", L"150%", BS_PUSHBUTTON, hx + (hw + 8) * 2, s2 - 1, hw, 28, IDC_BTN_HP_150);
        makeCtrl(p2, L"BUTTON", L"200%", BS_PUSHBUTTON, hx + (hw + 8) * 3, s2 - 1, hw, 28, IDC_BTN_HP_200);
        makeCtrl(p2, L"BUTTON", L"300%", BS_PUSHBUTTON, hx + (hw + 8) * 4, s2 - 1, R - (hx + (hw + 8) * 4), 28, IDC_BTN_HP_300);
        makeGroupBox(p2, L" 出怪量与怪物血量", TX, y2, TW, 124);

        int y3 = y2 + 138;
        makeCtrl(p2, L"BUTTON", L"新关卡自动应用以上设置", BS_AUTOCHECKBOX, TX + 14, y3 + 4, 232, 26, IDC_CHK_AUTO_DIFF);
        makeCtrl(p2, L"BUTTON", L"全部应用到当前关", BS_PUSHBUTTON, TX + 260, y3, 200, 32, IDC_BTN_APPLY_ALL_DIFF, g_fontBold);
        makeCtrl(p2, L"BUTTON", L"恢复本关默认", BS_PUSHBUTTON, TX + 474, y3, R - (TX + 474), 32, IDC_BTN_RESET_DIFF);
    }

    // =====================================================================
    // Tab 3: Enemy Spawn Weights
    // =====================================================================
    {
        HWND p3 = g_tabPanels[3];
        int y1 = 8;
        makeCtrl(p3, L"STATIC", L"状态：进入关卡后读取本关敌军权重",
                 SS_LEFT, TX + 14, y1 + 4, TW - 28, 22, IDC_VAL_WT_INFO);

        int gy = 36;
        makeCtrl(p3, L"STATIC", L"敌军名称", SS_LEFT,   TX + 14,  gy + 22, 214, 20, 0, g_fontBold);
        makeCtrl(p3, L"STATIC", L"常规",     SS_CENTER, TX + 236, gy + 22, 92,  20, 0, g_fontBold);
        makeCtrl(p3, L"STATIC", L"常规增",   SS_CENTER, TX + 344, gy + 22, 92,  20, 0, g_fontBold);
        makeCtrl(p3, L"STATIC", L"大波",     SS_CENTER, TX + 452, gy + 22, 92,  20, 0, g_fontBold);
        makeCtrl(p3, L"STATIC", L"大波增",   SS_CENTER, TX + 560, gy + 22, R - (TX + 560), 20, 0, g_fontBold);

        auto hookWheelEdit = [](HWND hEd) {
            WNDPROC prev = reinterpret_cast<WNDPROC>(
                SetWindowLongPtrW(hEd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WeightEditProc)));
            if (!g_origWeightEditProc) g_origWeightEditProc = prev;
            EnableWindow(hEd, FALSE);
        };

        for (int k = 0; k < 8; ++k) {
            int ry = gy + 46 + k * 32;
            wchar_t lbl[32];
            swprintf(lbl, 32, L"槽位 %d：--", k + 1);
            makeCtrl(p3, L"STATIC", lbl, SS_LEFT, TX + 14, ry + 4, 214, 22, IDC_LBL_WT_BASE + k);
            hookWheelEdit(makeCtrl(p3, L"EDIT", L"0", ES_AUTOHSCROLL, TX + 236, ry, 92, 26, IDC_EDIT_WT_BASE + k));
            hookWheelEdit(makeCtrl(p3, L"EDIT", L"0", ES_AUTOHSCROLL, TX + 344, ry, 92, 26, IDC_EDIT_WT_NINC_BASE + k));
            hookWheelEdit(makeCtrl(p3, L"EDIT", L"0", ES_AUTOHSCROLL, TX + 452, ry, 92, 26, IDC_EDIT_WT_WAVE_BASE + k));
            hookWheelEdit(makeCtrl(p3, L"EDIT", L"0", ES_AUTOHSCROLL, TX + 560, ry, R - (TX + 560), 26, IDC_EDIT_WT_WINC_BASE + k));
        }
        makeGroupBox(p3, L" 权重与增量（悬停输入框滚轮微调，按住 Shift 步进 5）", TX, gy, TW, 310);

        int by = gy + 320;
        makeCtrl(p3, L"BUTTON", L"应用出怪权重", BS_PUSHBUTTON, TX + 14, by, 316, 32, IDC_BTN_WT_APPLY, g_fontBold);
        makeCtrl(p3, L"BUTTON", L"恢复默认权重", BS_PUSHBUTTON, TX + 346, by, R - (TX + 346), 32, IDC_BTN_WT_RESET);
    }

    // =====================================================================
    // Tab 4: Player Unit Editor
    // =====================================================================
    {
        HWND p4 = g_tabPanels[4];
        makeCtrl(p4, L"STATIC", L"状态：未进入战斗关卡", SS_LEFT, TX + 14, 14, TW - 28, 22, IDC_VAL_PUNIT_INFO);

        makeCtrl(p4, L"STATIC", L"选择单位:", SS_LEFT, TX + 14, 50, 78, 22, 0);
        HWND hPCombo = makeCtrl(p4, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                                TX + 96, 46, R - (TX + 96), 260, IDC_COMBO_PUNIT);
        SendMessageW(hPCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"进入关卡后读取出战单位"));
        SendMessageW(hPCombo, CB_SETCURSEL, 0, 0);

        int gy = 86;
        int col1Lbl = TX + 20, col1Ed = TX + 108, col1W = 190;
        int col2Lbl = TX + 342, col2Ed = TX + 430, col2W = R - (TX + 430);

        int r1 = gy + 36;
        makeCtrl(p4, L"STATIC", L"血量上限:", SS_LEFT, col1Lbl, r1 + 4, 82, 22, 0);
        makeCtrl(p4, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col1Ed, r1, col1W, 26, IDC_EDIT_PUNIT_HP);
        makeCtrl(p4, L"STATIC", L"水晶造价:", SS_LEFT, col2Lbl, r1 + 4, 82, 22, 0);
        makeCtrl(p4, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col2Ed, r1, col2W, 26, IDC_EDIT_PUNIT_COST);

        int r2 = gy + 80;
        makeCtrl(p4, L"STATIC", L"卡牌冷却:", SS_LEFT, col1Lbl, r2 + 4, 82, 22, 0);
        makeCtrl(p4, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col1Ed, r2, col1W, 26, IDC_EDIT_PUNIT_CD);
        makeCtrl(p4, L"STATIC", L"攻击间隔:", SS_LEFT, col2Lbl, r2 + 4, 82, 22, 0);
        makeCtrl(p4, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col2Ed, r2, col2W, 26, IDC_EDIT_PUNIT_INTV);

        int r3 = gy + 124;
        makeCtrl(p4, L"STATIC", L"移动类型:", SS_LEFT, col1Lbl, r3 + 4, 82, 22, 0);
        HWND hPMove = makeCtrl(p4, L"COMBOBOX", L"", CBS_DROPDOWNLIST, col1Ed, r3, col1W, 180, IDC_COMBO_PUNIT_MOVE);
        const wchar_t* moveNames[] = { L"空中", L"地面", L"水上", L"水下", L"全地形" };
        for (const wchar_t* mn : moveNames) {
            SendMessageW(hPMove, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(mn));
        }
        SendMessageW(hPMove, CB_SETCURSEL, 1, 0);

        makeCtrl(p4, L"STATIC", L"武器编号:", SS_LEFT, col2Lbl, r3 + 4, 82, 22, 0);
        makeCtrl(p4, L"EDIT", L"", ES_AUTOHSCROLL, col2Ed, r3, col2W, 26, IDC_EDIT_PUNIT_WEP);

        makeGroupBox(p4, L" 单位属性", TX, gy, TW, 174);

        makeCtrl(p4, L"BUTTON", L"新关卡自动应用已修改的我方单位", BS_AUTOCHECKBOX,
                 TX + 14, 276, 320, 26, IDC_CHK_PUNIT_AUTO);
        makeCtrl(p4, L"BUTTON", L"应用修改", BS_PUSHBUTTON, TX + 14, 316, 210, 34, IDC_BTN_PUNIT_APPLY, g_fontBold);
        makeCtrl(p4, L"BUTTON", L"恢复当前默认", BS_PUSHBUTTON, TX + 238, 316, 210, 34, IDC_BTN_PUNIT_RESET);
        makeCtrl(p4, L"BUTTON", L"重置全部已改", BS_PUSHBUTTON, TX + 462, 316, R - (TX + 462), 34, IDC_BTN_PUNIT_RESETALL);
    }

    // =====================================================================
    // Tab 5: Enemy Unit Editor
    // =====================================================================
    {
        HWND p5 = g_tabPanels[5];
        makeCtrl(p5, L"STATIC", L"状态：未进入战斗关卡", SS_LEFT, TX + 14, 14, TW - 28, 22, IDC_VAL_EUNIT_INFO);

        makeCtrl(p5, L"STATIC", L"选择单位:", SS_LEFT, TX + 14, 50, 78, 22, 0);
        HWND hECombo = makeCtrl(p5, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                                TX + 96, 46, R - (TX + 96), 260, IDC_COMBO_EUNIT);
        SendMessageW(hECombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"进入关卡后读取本关敌军"));
        SendMessageW(hECombo, CB_SETCURSEL, 0, 0);

        int gy = 86;
        int col1Lbl = TX + 20, col1Ed = TX + 108, col1W = 190;
        int col2Lbl = TX + 342, col2Ed = TX + 430, col2W = R - (TX + 430);

        int r1 = gy + 36;
        makeCtrl(p5, L"STATIC", L"血量上限:", SS_LEFT, col1Lbl, r1 + 4, 82, 22, 0);
        makeCtrl(p5, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col1Ed, r1, col1W, 26, IDC_EDIT_EUNIT_HP);
        makeCtrl(p5, L"STATIC", L"攻击间隔:", SS_LEFT, col2Lbl, r1 + 4, 82, 22, 0);
        makeCtrl(p5, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col2Ed, r1, col2W, 26, IDC_EDIT_EUNIT_INTV);

        int r2 = gy + 80;
        makeCtrl(p5, L"STATIC", L"移动速度:", SS_LEFT, col1Lbl, r2 + 4, 82, 22, 0);
        makeCtrl(p5, L"EDIT", L"", ES_AUTOHSCROLL, col1Ed, r2, col1W, 26, IDC_EDIT_EUNIT_SPEED);
        makeCtrl(p5, L"STATIC", L"攻击距离:", SS_LEFT, col2Lbl, r2 + 4, 82, 22, 0);
        makeCtrl(p5, L"EDIT", L"", ES_NUMBER | ES_AUTOHSCROLL, col2Ed, r2, col2W, 26, IDC_EDIT_EUNIT_RANGE);

        int r3 = gy + 124;
        makeCtrl(p5, L"STATIC", L"移动类型:", SS_LEFT, col1Lbl, r3 + 4, 82, 22, 0);
        HWND hEMove = makeCtrl(p5, L"COMBOBOX", L"", CBS_DROPDOWNLIST, col1Ed, r3, col1W, 180, IDC_COMBO_EUNIT_MOVE);
        const wchar_t* moveNames[] = { L"空中", L"地面", L"水上", L"水下", L"全地形" };
        for (const wchar_t* mn : moveNames) {
            SendMessageW(hEMove, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(mn));
        }
        SendMessageW(hEMove, CB_SETCURSEL, 1, 0);

        makeCtrl(p5, L"STATIC", L"武器编号:", SS_LEFT, col2Lbl, r3 + 4, 82, 22, 0);
        makeCtrl(p5, L"EDIT", L"", ES_AUTOHSCROLL, col2Ed, r3, col2W, 26, IDC_EDIT_EUNIT_WEP);

        makeGroupBox(p5, L" 单位属性", TX, gy, TW, 174);

        makeCtrl(p5, L"BUTTON", L"新关卡自动应用已修改的敌方单位", BS_AUTOCHECKBOX,
                 TX + 14, 276, 320, 26, IDC_CHK_EUNIT_AUTO);
        makeCtrl(p5, L"BUTTON", L"应用修改", BS_PUSHBUTTON, TX + 14, 316, 210, 34, IDC_BTN_EUNIT_APPLY, g_fontBold);
        makeCtrl(p5, L"BUTTON", L"恢复当前默认", BS_PUSHBUTTON, TX + 238, 316, 210, 34, IDC_BTN_EUNIT_RESET);
        makeCtrl(p5, L"BUTTON", L"重置全部已改", BS_PUSHBUTTON, TX + 462, 316, R - (TX + 462), 34, IDC_BTN_EUNIT_RESETALL);
    }

    // =====================================================================
    // Tab 6: Save & Unlocks
    // =====================================================================
    {
        HWND p6 = g_tabPanels[6];
        int y1 = 12;
        int g1 = y1 + 34;
        makeCtrl(p6, L"STATIC", L"齿轮数量:", SS_LEFT, TX + 14, g1 + 4, 78, 22, 0);
        makeCtrl(p6, L"STATIC", L"当前：--", SS_LEFT, TX + 96, g1 + 4, 150, 22, IDC_VAL_PARTS);
        makeCtrl(p6, L"EDIT", L"99999", ES_NUMBER | ES_AUTOHSCROLL, TX + 252, g1, 96, 26, IDC_EDIT_PARTS);
        makeCtrl(p6, L"BUTTON", L"修改", BS_PUSHBUTTON, TX + 356, g1 - 1, 74, 28, IDC_BTN_SET_PARTS);
        makeCtrl(p6, L"BUTTON", L"+1万", BS_PUSHBUTTON, TX + 438, g1 - 1, 74, 28, IDC_BTN_ADD_PARTS);
        makeCtrl(p6, L"BUTTON", L"满99万", BS_PUSHBUTTON, TX + 520, g1 - 1, R - (TX + 520), 28, IDC_BTN_MAX_PARTS);

        int g2 = y1 + 80;
        makeCtrl(p6, L"STATIC", L"卡槽上限 (2-10):", SS_LEFT, TX + 14, g2 + 5, 118, 22, 0);
        makeCtrl(p6, L"EDIT", L"6", ES_NUMBER | ES_AUTOHSCROLL, TX + 136, g2 + 2, 62, 26, IDC_EDIT_SLOTS);
        makeCtrl(p6, L"BUTTON", L"设置卡槽", BS_PUSHBUTTON, TX + 208, g2, 116, 30, IDC_BTN_SET_SLOTS);
        makeCtrl(p6, L"BUTTON", L"同步商店与卡槽", BS_PUSHBUTTON, TX + 338, g2, R - (TX + 338), 30, IDC_BTN_REPAIR_SAVE, g_fontBold);
        makeGroupBox(p6, L" 齿轮与卡槽", TX, y1, TW, 128);

        int y2 = y1 + 144;
        makeCtrl(p6, L"STATIC", L"当前关：--  |  最高解锁：--", SS_LEFT, TX + 14, y2 + 30, TW - 28, 22, IDC_VAL_STAGE_INFO);

        int u1 = y2 + 64;
        makeCtrl(p6, L"STATIC", L"解锁到第", SS_LEFT, TX + 14, u1 + 5, 68, 22, 0);
        makeCtrl(p6, L"EDIT", L"180", ES_NUMBER | ES_AUTOHSCROLL, TX + 86, u1 + 2, 70, 26, IDC_EDIT_UNLOCK_STAGE);
        makeCtrl(p6, L"STATIC", L"关", SS_LEFT, TX + 162, u1 + 5, 22, 22, 0);
        makeCtrl(p6, L"BUTTON", L"应用进度", BS_PUSHBUTTON, TX + 194, u1, 130, 30, IDC_BTN_UNLOCK_STAGE);
        makeCtrl(p6, L"BUTTON", L"解锁全部 180 关", BS_PUSHBUTTON, TX + 338, u1, R - (TX + 338), 30, IDC_BTN_UNLOCK_ALL);

        int u2 = y2 + 108;
        makeCtrl(p6, L"BUTTON", L"解锁全部 40 种机器人", BS_PUSHBUTTON, TX + 14, u2, 310, 32, IDC_BTN_UNLOCK_ROBOTS);
        makeGroupBox(p6, L" 关卡与图鉴解锁", TX, y2, TW, 156);

        makeCtrl(p6, L"STATIC", L"注：主线共 1～150 关，151～180 为各章小游戏。",
                 SS_LEFT, TX + 14, y2 + 170, TW - 28, 22, 0);
    }

    // =====================================================================
    // Tab 7: Mini-Games
    // =====================================================================
    {
        HWND p7 = g_tabPanels[7];
        int y1 = 14;
        makeCtrl(p7, L"STATIC", L"当前进度：--", SS_LEFT, TX + 14, y1 + 32, TW - 28, 22, IDC_VAL_MG_STATUS);

        int m1 = y1 + 68;
        makeCtrl(p7, L"STATIC", L"选择小游戏:", SS_LEFT, TX + 14, m1 + 4, 90, 22, 0);
        HWND hMgCombo = makeCtrl(p7, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                                 TX + 108, m1, R - (TX + 108), 280, IDC_COMBO_MINIGAME);
        for (int m = 0; m < 30; ++m) {
            int ep    = (m / 10) + 1;
            int world = ((m % 10) / 2) + 1;
            int st    = ((m % 2) == 0) ? 5 : 10;
            wchar_t item[128];
            swprintf(item, 128, L"第%d章 %d-%d 小游戏", ep, world, st);
            SendMessageW(hMgCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
        }
        SendMessageW(hMgCombo, CB_SETCURSEL, 0, 0);

        int m2 = y1 + 116;
        makeCtrl(p7, L"BUTTON", L"切换至所选小游戏", BS_PUSHBUTTON, TX + 14, m2, 310, 34, IDC_BTN_APPLY_MINIGAME, g_fontBold);
        makeCtrl(p7, L"BUTTON", L"恢复主线进度", BS_PUSHBUTTON, TX + 338, m2, R - (TX + 338), 34, IDC_BTN_RESTORE_STAGE);
        makeGroupBox(p7, L" 小游戏直达", TX, y1, TW, 168);

        makeCtrl(p7, L"STATIC", L"注：切换后会临时修改当前存档的最高关卡，回游戏选关页点击对应关卡（如 1-5）即可进入。",
                 SS_LEFT, TX + 14, y1 + 184, TW - 28, 44, 0);
    }

    // Footer Log (always visible)
    makeCtrl(g_hwnd, L"STATIC", L"就绪，等待连接游戏。",
             SS_LEFT | SS_ENDELLIPSIS, M, 548, W, 24, IDC_LOG_LABEL);

    // Compact controls shown only in mini-window mode
    g_miniStatus = makeCtrl(g_hwnd, L"STATIC", L"● 未连接游戏", SS_LEFT | SS_CENTERIMAGE,
                            10, 10, 270, 22, IDC_MINI_STATUS, g_fontBold);
    g_miniRestoreBtn = makeCtrl(g_hwnd, L"BUTTON", L"展开 [F5]", BS_PUSHBUTTON,
                                286, 6, 100, 28, IDC_BTN_MINI_RESTORE, g_fontBold);
    ShowWindow(g_miniStatus, SW_HIDE);
    ShowWindow(g_miniRestoreBtn, SW_HIDE);

    switchTab(0);
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            g_hwnd = hWnd;
            createControls();
            setCtrlCheck(IDC_CHK_HUD_BARS, g_hudShowBars);
            setCtrlCheck(IDC_CHK_HUD_DMG, g_hudShowDmg);
            setCtrlCheck(IDC_CHK_PUNIT_AUTO, g_autoPlayerUnits);
            setCtrlCheck(IDC_CHK_EUNIT_AUTO, g_autoEnemyUnits);
            g_overlayHwnd = CreateWindowExW(
                WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                L"MRWOverlayWindowClass", L"", WS_POPUP,
                0, 0, 10, 10, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
            if (g_overlayHwnd) {
                SetLayeredWindowAttributes(g_overlayHwnd, RGB(0, 0, 0), 255, LWA_COLORKEY);
                ShowWindow(g_overlayHwnd, SW_HIDE);
            }
            syncHudControlShared();
            RegisterHotKey(hWnd, HK_LOCK_ENERGY,  0, VK_F6);
            RegisterHotKey(hWnd, HK_INSTANT_WIN,  0, VK_F7);
            RegisterHotKey(hWnd, HK_NO_COOLDOWN,  0, VK_F8);
            RegisterHotKey(hWnd, HK_GOD_BASE,     0, VK_F9);
            RegisterHotKey(hWnd, HK_KILL_ENEMIES, 0, VK_F10);
            RegisterHotKey(hWnd, HK_GAME_MINI,    0, VK_F4);
            RegisterHotKey(hWnd, HK_TRAINER_MINI, 0, VK_F5);
            SetTimer(hWnd, TIMER_POLL_ID, 50, nullptr);
            SetTimer(hWnd, TIMER_HUD_ID,  30, nullptr);
            refreshSnapshot();
            updateUI();
            return 0;

        case WM_NOTIFY: {
            NMHDR* nm = reinterpret_cast<NMHDR*>(lParam);
            if (nm && nm->idFrom == IDC_TAB_MAIN && nm->code == TCN_SELCHANGE) {
                int sel = TabCtrl_GetCurSel(g_tabCtrl);
                switchTab(sel);
            }
            return 0;
        }

        case WM_TIMER:
            if (wParam == TIMER_POLL_ID) {
                refreshSnapshot();
                applyContinuousCheats();
                updateUI();
            } else if (wParam == TIMER_HUD_ID) {
                updateHudOverlay();
            }
            return 0;

        case WM_HOTKEY:
            switch (wParam) {
                case HK_LOCK_ENERGY:
                    g_lockEnergy = !g_lockEnergy;
                    setCtrlCheck(IDC_CHK_LOCK_ENERGY, g_lockEnergy);
                    setLog(g_lockEnergy ? L"[F6] 已开启：锁定无限水晶" : L"[F6] 已关闭：锁定无限水晶");
                    break;
                case HK_INSTANT_WIN:
                    actionInstantWin();
                    break;
                case HK_NO_COOLDOWN:
                    g_noCooldown = !g_noCooldown;
                    setCtrlCheck(IDC_CHK_NO_COOLDOWN, g_noCooldown);
                    setLog(g_noCooldown ? L"[F8] 已开启：卡牌零冷却" : L"[F8] 已关闭：卡牌零冷却");
                    break;
                case HK_GOD_BASE:
                    g_godBase = !g_godBase;
                    setCtrlCheck(IDC_CHK_GOD_BASE, g_godBase);
                    setLog(g_godBase ? L"[F9] 已开启：基地满血无敌" : L"[F9] 已关闭：基地满血无敌");
                    break;
                case HK_KILL_ENEMIES:
                    actionKillEnemies();
                    break;
                case HK_GAME_MINI:
                    toggleGameMiniWindow(!g_gameMini);
                    break;
                case HK_TRAINER_MINI:
                    toggleTrainerMini(!g_trainerMini);
                    break;
            }
            return 0;

        case WM_MOUSEWHEEL:
            if (handleWeightMouseWheel(wParam)) return 0;
            break;

        case WM_COMMAND:
            handleCommand(LOWORD(wParam), HIWORD(wParam));
            return 0;

        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND hCtrl = reinterpret_cast<HWND>(lParam);
            int id = GetDlgCtrlID(hCtrl);
            SetBkMode(hdc, TRANSPARENT);
            if (id == IDC_STATUS_LABEL) {
                SetTextColor(hdc, g_snap.attached ? RGB(20, 128, 61) : RGB(180, 48, 48));
            } else if (id == IDC_LOG_LABEL) {
                SetTextColor(hdc, RGB(48, 86, 150));
            } else {
                SetTextColor(hdc, RGB(32, 36, 42));
            }
            return reinterpret_cast<INT_PTR>(g_brBg);
        }

        case WM_DESTROY:
            KillTimer(hWnd, TIMER_POLL_ID);
            KillTimer(hWnd, TIMER_HUD_ID);
            releaseHudControlShared();
            if (g_overlayHwnd) {
                DestroyWindow(g_overlayHwnd);
                g_overlayHwnd = nullptr;
            }
            cancelManualSpawn(true);
            if (g_pauseSpawn.enabled) {
                actionTogglePauseSpawn(false);
            }
            if (g_noSettle && g_game.isAlive()) {
                actionToggleNoSettle(false, true);
            }
            UnregisterHotKey(hWnd, HK_LOCK_ENERGY);
            UnregisterHotKey(hWnd, HK_INSTANT_WIN);
            UnregisterHotKey(hWnd, HK_NO_COOLDOWN);
            UnregisterHotKey(hWnd, HK_GOD_BASE);
            UnregisterHotKey(hWnd, HK_KILL_ENEMIES);
            UnregisterHotKey(hWnd, HK_GAME_MINI);
            UnregisterHotKey(hWnd, HK_TRAINER_MINI);
            g_game.detach();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    SetProcessDPIAware();

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES | ICC_TAB_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    g_brBg    = CreateSolidBrush(RGB(245, 247, 250));
    g_brTabBg = CreateSolidBrush(RGB(255, 255, 255));
    g_fontMain  = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
    g_fontBold  = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
    g_fontTitle = CreateFontW(-20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    WNDCLASSEXW pwc{};
    pwc.cbSize        = sizeof(pwc);
    pwc.lpfnWndProc   = TabPanelProc;
    pwc.hInstance     = hInst;
    pwc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    pwc.hbrBackground = g_brTabBg;
    pwc.lpszClassName = L"MRWTabPanelClass";
    RegisterClassExW(&pwc);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = g_brBg;
    wc.lpszClassName = L"MRWTrainerWindowClass";
    wc.hIcon         = LoadIconW(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    WNDCLASSEXW owc{};
    owc.cbSize        = sizeof(owc);
    owc.lpfnWndProc   = OverlayProc;
    owc.hInstance     = hInst;
    owc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    owc.hbrBackground = nullptr;
    owc.lpszClassName = L"MRWOverlayWindowClass";
    RegisterClassExW(&owc);

    RECT rc = {0, 0, 740, 580};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rc, style, FALSE);

    HWND hWnd = CreateWindowExW(
        0, wc.lpszClassName, L"迷你机器人战争修改器",
        style, CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_fontMain)  DeleteObject(g_fontMain);
    if (g_fontBold)  DeleteObject(g_fontBold);
    if (g_fontTitle) DeleteObject(g_fontTitle);
    if (g_brBg)      DeleteObject(g_brBg);
    if (g_brTabBg)   DeleteObject(g_brTabBg);
    return static_cast<int>(msg.wParam);
}
