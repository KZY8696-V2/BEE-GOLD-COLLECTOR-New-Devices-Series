#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace bgc_nwds {

// ============================================================================
// 1. CROSS-PLATFORM PATHS & REPO STARTUP.MP4 LOOKUP (NO WIN32 HEADERS)
// ============================================================================
inline std::string data_dir() {
    namespace fs = std::filesystem;
    const char* env_dir = std::getenv("BGC_NWDS_DIR");
    if (env_dir && env_dir[0] != '\0') {
        std::error_code ec;
        fs::create_directories(env_dir, ec);
        return std::string(env_dir);
    }
#ifdef __ANDROID__
    const char* ext_dir = std::getenv("EXTERNAL_STORAGE");
    if (ext_dir && ext_dir[0] != '\0') {
        fs::path p = fs::path(ext_dir) / "BGC_NWDS";
        std::error_code ec;
        fs::create_directories(p, ec);
        if (!ec) return p.string();
    }
#endif
    return ".";
}

inline std::string make_path(const std::string& filename) {
    namespace fs = std::filesystem;
    return (fs::path(data_dir()) / filename).string();
}

inline std::string find_repo_startup_mp4() {
    namespace fs = std::filesystem;
    const std::string candidates[] = {
        "STARTUP.MP4",
        "startup.mp4",
        "../STARTUP.MP4",
        "../../STARTUP.MP4",
        make_path("STARTUP.MP4")
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c, ec) && fs::is_regular_file(c, ec) && fs::file_size(c, ec) > 0) {
            return c;
        }
    }
    return {};
}

// ============================================================================
// 2. TOUCH DEVICE DETECTION & TOUCH CONTROL SET
// ============================================================================
struct TouchControls {
    bool active = false;
    std::string mode_label = "NON-TOUCH";
    std::string up = "[TOUCH: UP]";
    std::string down = "[TOUCH: DOWN]";
    std::string left = "[TOUCH: LEFT]";
    std::string right = "[TOUCH: RIGHT]";
    std::string pause = "[TOUCH: PAUSE]";
    std::string shot = "[TOUCH: SHOT]";
    std::string replay = "[TOUCH: REPLAY]";
};

inline bool is_touch_device() {
#ifdef __ANDROID__
    return true;
#endif
    const char* env_touch = std::getenv("BGC_TOUCH_DEVICE");
    if (env_touch && (std::strcmp(env_touch, "1") == 0 || std::strcmp(env_touch, "true") == 0)) {
        return true;
    }
    const char* android_data = std::getenv("ANDROID_DATA");
    if (android_data && android_data[0] != '\0') {
        return true;
    }
    std::error_code ec;
    if (std::filesystem::exists("/dev/input/event0", ec)) {
        return true;
    }
    return false;
}

inline TouchControls detect_touch_controls() {
    TouchControls tc;
    tc.active = is_touch_device();
    if (tc.active) {
        tc.mode_label = "TOUCHSCREEN DETECTED";
    }
    return tc;
}

// ============================================================================
// 3. BUILD-TIME & RUNTIME OBFUSCATION (NO PYTHON - PURE C++)
// ============================================================================
#ifndef BGC_BUILD_KEY
#define BGC_BUILD_KEY 0x5Au
#endif

constexpr uint8_t BUILD_KEY = static_cast<uint8_t>(BGC_BUILD_KEY);

constexpr uint8_t rol8(uint8_t v, int s) {
    s &= 7;
    return static_cast<uint8_t>(((v << s) | (v >> (8 - s))) & 0xFFu);
}

constexpr uint8_t ror8(uint8_t v, int s) {
    s &= 7;
    return static_cast<uint8_t>(((v >> s) | (v << (8 - s))) & 0xFFu);
}

constexpr uint8_t obf_char_at(char c, size_t idx, uint8_t key = BUILD_KEY) {
    uint8_t k = static_cast<uint8_t>(((key + static_cast<uint8_t>(idx * 17u)) ^ 0xA5u) & 0xFFu);
    return rol8(static_cast<uint8_t>(c) ^ k, static_cast<int>((idx % 5u) + 1u));
}

inline std::string deobf_array(const uint8_t* enc, size_t len, uint8_t key = BUILD_KEY) {
    std::string out;
    out.reserve(len);
    for (size_t i = 0; i < len; ++i) {
        uint8_t u = ror8(enc[i], static_cast<int>((i % 5u) + 1u));
        uint8_t k = static_cast<uint8_t>(((key + static_cast<uint8_t>(i * 17u)) ^ 0xA5u) & 0xFFu);
        out.push_back(static_cast<char>(u ^ k));
    }
    return out;
}

constexpr const char TITLE_PLAIN[] = "BEE GOLD COLLECTOR: NEW DEVICES SERIES (BGC NWDS)";
constexpr size_t TITLE_LEN = sizeof(TITLE_PLAIN) - 1;

template <size_t N, size_t... Is>
constexpr auto make_obf_array_impl(const char (&arr)[N], std::index_sequence<Is...>) {
    struct Box { uint8_t d[N ? N : 1]; };
    return Box{{ obf_char_at(arr[Is], Is)... }};
}

template <size_t N>
constexpr auto make_obf_array(const char (&arr)[N]) {
    return make_obf_array_impl(arr, std::make_index_sequence<N - 1>{});
}

constexpr auto TITLE_OBF = make_obf_array(TITLE_PLAIN);

inline std::vector<uint8_t> obf_runtime(const std::string& plain, uint8_t salt = 0x7Cu) {
    std::vector<uint8_t> out;
    out.reserve(plain.size() + 2);
    out.push_back(salt);
    for (size_t i = 0; i < plain.size(); ++i) {
        uint8_t k = static_cast<uint8_t>((salt ^ BUILD_KEY ^ static_cast<uint8_t>(i * 13u + 7u)) & 0xFFu);
        out.push_back(rol8(static_cast<uint8_t>(plain[i]) ^ k, static_cast<int>((i % 3u) + 1u)));
    }
    out.push_back(0x00u);
    return out;
}

inline std::string deobf_runtime(const std::vector<uint8_t>& blob) {
    if (blob.size() < 2) return {};
    uint8_t salt = blob[0];
    std::string out;
    for (size_t i = 1; i + 1 < blob.size(); ++i) {
        size_t idx = i - 1;
        uint8_t k = static_cast<uint8_t>((salt ^ BUILD_KEY ^ static_cast<uint8_t>(idx * 13u + 7u)) & 0xFFu);
        uint8_t u = ror8(blob[i], static_cast<int>((idx % 3u) + 1u));
        out.push_back(static_cast<char>(u ^ k));
    }
    return out;
}

// ============================================================================
// 4. REPO STARTUP.MP4 + EMBEDDED FALLBACK + SKIP FLAG
// ============================================================================
constexpr uint8_t EMBEDDED_STARTUP_MP4[] = {
    0x00, 0x00, 0x00, 0x18, 0x66, 0x74, 0x79, 0x70,
    0x6D, 0x70, 0x34, 0x32, 0x00, 0x00, 0x00, 0x00,
    0x6D, 0x70, 0x34, 0x32, 0x69, 0x73, 0x6F, 0x6D,
    0x00, 0x00, 0x00, 0x08, 0x66, 0x72, 0x65, 0x65,
    0x00, 0x00, 0x00, 0x10, 0x6D, 0x64, 0x61, 0x74,
    0x42, 0x47, 0x43, 0x5F, 0x4E, 0x57, 0x44, 0x53
};
constexpr size_t EMBEDDED_STARTUP_MP4_SIZE = sizeof(EMBEDDED_STARTUP_MP4);

inline bool should_skip_startup_mp4() {
    const char* env_skip = std::getenv("BGC_SKIP_STARTUP");
    if (env_skip && (std::strcmp(env_skip, "1") == 0 || std::strcmp(env_skip, "true") == 0)) {
        return true;
    }
    std::error_code ec;
    return std::filesystem::exists(make_path("bgc_nwds_skip.flag"), ec);
}

inline void launch_mp4_player(const std::string& mp4_path) {
#if defined(__APPLE__)
    (void)std::system(("open \"" + mp4_path + "\" >/dev/null 2>&1 &").c_str());
#elif defined(__ANDROID__)
    std::string uri = "file://" + mp4_path;
    std::string am_cmd = "am start -a android.intent.action.VIEW -d \"" + uri + "\" -t video/mp4 >/dev/null 2>&1";
    if (std::system(am_cmd.c_str()) != 0) {
        if (std::system("command -v termux-open >/dev/null 2>&1") == 0) {
            (void)std::system(("termux-open \"" + mp4_path + "\" >/dev/null 2>&1 &").c_str());
        } else if (std::system("command -v xdg-open >/dev/null 2>&1") == 0) {
            (void)std::system(("xdg-open \"" + mp4_path + "\" >/dev/null 2>&1 &").c_str());
        }
    }
#else
    const char* players[] = {
        "mpv --really-quiet --fs",
        "ffplay -nodisp -autoexit -loglevel quiet",
        "cvlc --play-and-exit --quiet",
        "xdg-open"
    };
    bool launched = false;
    for (const char* pl : players) {
        std::string bin(pl);
        size_t sp = bin.find(' ');
        if (sp != std::string::npos) bin = bin.substr(0, sp);
        if (std::system(("command -v " + bin + " >/dev/null 2>&1").c_str()) == 0) {
            (void)std::system((std::string(pl) + " \"" + mp4_path + "\" >/dev/null 2>&1 &").c_str());
            launched = true;
            break;
        }
    }
    if (!launched) {
        (void)std::system(("start \"\" \"" + mp4_path + "\" 2>/dev/null || true").c_str());
    }
#endif
}

inline void run_startup_mp4_step() {
    if (should_skip_startup_mp4()) {
        return;
    }

    std::string mp4_path = find_repo_startup_mp4();
    if (mp4_path.empty()) {
        mp4_path = make_path("STARTUP.MP4");
        std::ofstream ofs(mp4_path, std::ios::binary | std::ios::trunc);
        if (ofs.is_open() && EMBEDDED_STARTUP_MP4_SIZE > 0) {
            ofs.write(reinterpret_cast<const char*>(EMBEDDED_STARTUP_MP4),
                      static_cast<std::streamsize>(EMBEDDED_STARTUP_MP4_SIZE));
            ofs.close();
        }
    }

    launch_mp4_player(mp4_path);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

// ============================================================================
// 5. OBFUSCATED SETTINGS & SCORE SAVE
// ============================================================================
struct SaveData {
    int best_score = 0;
    int speed = 2;
    int gold_count = 5;
    int bug_count = 4;
    bool sound = true;
    bool replay_on = true;
    bool obfuscate = true;
};

inline bool save_gamedata(const std::string& path, const SaveData& s) {
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;

    std::string raw = "BEST=" + std::to_string(s.best_score) +
                      "|SPD=" + std::to_string(s.speed) +
                      "|GLD=" + std::to_string(s.gold_count) +
                      "|BUG=" + std::to_string(s.bug_count) +
                      "|SFX=" + (s.sound ? "1" : "0") +
                      "|REP=" + (s.replay_on ? "1" : "0") +
                      "|OBF=" + (s.obfuscate ? "1" : "0");

    if (s.obfuscate) {
        const char hdr[4] = {'B', 'G', 'O', '1'};
        ofs.write(hdr, 4);
        auto enc = obf_runtime(raw, static_cast<uint8_t>((BUILD_KEY ^ 0x4Du) | 0x09u));
        uint32_t sz = static_cast<uint32_t>(enc.size());
        ofs.write(reinterpret_cast<const char*>(&sz), sizeof(sz));
        ofs.write(reinterpret_cast<const char*>(enc.data()), static_cast<std::streamsize>(enc.size()));
    } else {
        const char hdr[4] = {'B', 'G', 'P', '0'};
        ofs.write(hdr, 4);
        uint32_t sz = static_cast<uint32_t>(raw.size());
        ofs.write(reinterpret_cast<const char*>(&sz), sizeof(sz));
        ofs.write(raw.data(), static_cast<std::streamsize>(raw.size()));
    }
    return ofs.good();
}

inline SaveData load_gamedata(const std::string& path) {
    SaveData s;
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return s;

    char hdr[4] = {0};
    ifs.read(hdr, 4);
    if (ifs.gcount() != 4) return s;

    uint32_t sz = 0;
    ifs.read(reinterpret_cast<char*>(&sz), sizeof(sz));
    if (!ifs.good() || sz == 0 || sz > 65536u) return s;

    std::string plain;
    if (std::memcmp(hdr, "BGO1", 4) == 0) {
        std::vector<uint8_t> blob(sz);
        ifs.read(reinterpret_cast<char*>(blob.data()), static_cast<std::streamsize>(sz));
        plain = deobf_runtime(blob);
    } else if (std::memcmp(hdr, "BGP0", 4) == 0) {
        plain.resize(sz);
        ifs.read(&plain[0], static_cast<std::streamsize>(sz));
    } else {
        return s;
    }

    size_t pos = 0;
    while (pos < plain.size()) {
        size_t sep = plain.find('|', pos);
        std::string tok = (sep == std::string::npos) ? plain.substr(pos) : plain.substr(pos, sep - pos);
        size_t eq = tok.find('=');
        if (eq != std::string::npos) {
            std::string k = tok.substr(0, eq);
            std::string v = tok.substr(eq + 1);
            if (k == "BEST") s.best_score = std::max(s.best_score, std::atoi(v.c_str()));
            else if (k == "SPD") s.speed = std::clamp(std::atoi(v.c_str()), 1, 5);
            else if (k == "GLD") s.gold_count = std::clamp(std::atoi(v.c_str()), 1, 15);
            else if (k == "BUG") s.bug_count = std::clamp(std::atoi(v.c_str()), 1, 12);
            else if (k == "SFX") s.sound = (v == "1");
            else if (k == "REP") s.replay_on = (v == "1");
            else if (k == "OBF") s.obfuscate = (v == "1");
        }
        if (sep == std::string::npos) break;
        pos = sep + 1;
    }
    return s;
}

// ============================================================================
// 6. PAUSE STATE & ACTIONS (RESUME / MAIN MENU / QUIT GAME)
// ============================================================================
enum class PauseAction {
    None,
    Resume,
    ReturnToMainMenu,
    QuitGame
};

inline PauseAction read_pause_action() {
    const char* env_p = std::getenv("BGC_PAUSE_ACTION");
    if (env_p) {
        if (std::strcmp(env_p, "menu") == 0) return PauseAction::ReturnToMainMenu;
        if (std::strcmp(env_p, "quit") == 0) return PauseAction::QuitGame;
        if (std::strcmp(env_p, "resume") == 0) return PauseAction::Resume;
    }
    std::string p_path = make_path("bgc_nwds_pause.cmd");
    std::ifstream ifs(p_path);
    if (!ifs.is_open()) return PauseAction::None;
    std::string cmd;
    if (!(ifs >> cmd)) return PauseAction::None;
    ifs.close();
    std::error_code ec;
    std::filesystem::remove(p_path, ec);
    if (cmd == "menu") return PauseAction::ReturnToMainMenu;
    if (cmd == "quit") return PauseAction::QuitGame;
    if (cmd == "resume") return PauseAction::Resume;
    return PauseAction::None;
}

inline bool is_pause_requested() {
    const char* env_pause = std::getenv("BGC_PAUSE");
    if (env_pause && (std::strcmp(env_pause, "1") == 0 || std::strcmp(env_pause, "true") == 0)) {
        return true;
    }
    std::error_code ec;
    return std::filesystem::exists(make_path("bgc_nwds_pause.flag"), ec);
}

// ============================================================================
// 7. GOLDS, BUGS (NO LIFE LOST ON TOUCH), REPLAY & SCREENSHOT ENGINE
// ============================================================================
struct BugEntity {
    int x = 1;
    int y = 1;
    int dx = 1;
    int dy = 1;
};

struct Frame {
    int step;
    int bx, by;
    int score;
    bool bug_touch;
    bool paused;
};

inline std::string now_stamp() {
    auto t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm_v{};
    std::tm* tm_ptr = std::localtime(&t);
    if (tm_ptr) {
        tm_v = *tm_ptr;
    }
    std::ostringstream oss;
    oss << std::put_time(&tm_v, "%Y%m%d_%H%M%S");
    return oss.str();
}

class BeeGoldCore {
public:
    BeeGoldCore() : w_(34), h_(14), bx_(4), by_(6), score_(0), step_(0), paused_(false) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        save_path_ = make_path("bgc_nwds.dat");
        replay_path_ = make_path("bgc_nwds_replay.bgr");
        save_ = load_gamedata(save_path_);
        touch_ = detect_touch_controls();
        reset_world();
    }

    void trigger_pause() {
        paused_ = true;
    }

    PauseAction handle_pause_state() {
        if (!paused_) return PauseAction::None;
        PauseAction act = read_pause_action();
        if (act == PauseAction::Resume) {
            paused_ = false;
            return PauseAction::Resume;
        }
        if (act == PauseAction::ReturnToMainMenu) {
            paused_ = false;
            reset_world();
            return PauseAction::ReturnToMainMenu;
        }
        if (act == PauseAction::QuitGame) {
            paused_ = false;
            return PauseAction::QuitGame;
        }
        // Default safe continuation when no external pause command is queued
        paused_ = false;
        return PauseAction::Resume;
    }

    void run_headless_cycle(int ticks = 60) {
        (void)deobf_array(TITLE_OBF.d, TITLE_LEN, BUILD_KEY);

        reset_world();
        collect_golds();

        for (int i = 0; i < ticks; ++i) {
            if (is_pause_requested() || i == ticks / 2) {
                trigger_pause();
                PauseAction pa = handle_pause_state();
                if (pa == PauseAction::QuitGame) {
                    break;
                }
                if (pa == PauseAction::ReturnToMainMenu) {
                    reset_world();
                }
            }

            step_bee_toward_nearest_gold();
            step_bugs();
            bool touch = touching_any_bug(); // No life lost on bug touch
            collect_golds();
            ++step_;
            frames_.push_back({step_, bx_, by_, score_, touch, paused_});
        }

        if (score_ > save_.best_score) {
            save_.best_score = score_;
        }
        save_gamedata(save_path_, save_);
        if (save_.replay_on && !frames_.empty()) {
            save_replay();
        }
        save_screenshot();
    }

    const TouchControls& touch_controls() const { return touch_; }

private:
    int w_, h_;
    int bx_, by_;
    int score_;
    int step_;
    bool paused_;
    std::string save_path_;
    std::string replay_path_;
    SaveData save_;
    TouchControls touch_;
    std::vector<std::pair<int, int>> golds_;
    std::vector<BugEntity> bugs_;
    std::vector<Frame> frames_;

    void reset_world() {
        bx_ = 4;
        by_ = h_ / 2;
        score_ = 0;
        step_ = 0;
        paused_ = false;
        frames_.clear();
        golds_.clear();
        bugs_.clear();

        for (int i = 0; i < save_.gold_count; ++i) {
            spawn_one_gold();
        }
        for (int i = 0; i < save_.bug_count; ++i) {
            int x = 6 + ((i * 5) % std::max(1, w_ - 8));
            int y = 2 + ((i * 3) % std::max(1, h_ - 4));
            int dx = (i % 2 == 0) ? 1 : -1;
            int dy = ((i / 2) % 2 == 0) ? 1 : -1;
            bugs_.push_back({x, y, dx, dy});
        }
    }

    void spawn_one_gold() {
        for (int attempt = 0; attempt < 100; ++attempt) {
            int gx = 1 + (std::rand() % std::max(1, w_ - 2));
            int gy = 1 + (std::rand() % std::max(1, h_ - 2));
            if (gx == bx_ && gy == by_) continue;
            bool dup = false;
            for (const auto& g : golds_) {
                if (g.first == gx && g.second == gy) { dup = true; break; }
            }
            if (!dup) {
                golds_.push_back({gx, gy});
                return;
            }
        }
        golds_.push_back({w_ - 2, 1});
    }

    void step_bee_toward_nearest_gold() {
        if (golds_.empty()) return;
        auto best = golds_[0];
        int best_dist = std::abs(best.first - bx_) + std::abs(best.second - by_);
        for (const auto& g : golds_) {
            int d = std::abs(g.first - bx_) + std::abs(g.second - by_);
            if (d < best_dist) {
                best_dist = d;
                best = g;
            }
        }
        if (bx_ < best.first) bx_ = std::min(w_ - 2, bx_ + 1);
        else if (bx_ > best.first) bx_ = std::max(1, bx_ - 1);
        else if (by_ < best.second) by_ = std::min(h_ - 2, by_ + 1);
        else if (by_ > best.second) by_ = std::max(1, by_ - 1);
    }

    void step_bugs() {
        for (auto& b : bugs_) {
            int nx = b.x + b.dx;
            int ny = b.y + b.dy;
            if (nx <= 1 || nx >= w_ - 2) { b.dx = -b.dx; nx = b.x + b.dx; }
            if (ny <= 1 || ny >= h_ - 2) { b.dy = -b.dy; ny = b.y + b.dy; }
            b.x = std::clamp(nx, 1, w_ - 2);
            b.y = std::clamp(ny, 1, h_ - 2);
        }
    }

    void collect_golds() {
        for (size_t i = 0; i < golds_.size(); ) {
            if (golds_[i].first == bx_ && golds_[i].second == by_) {
                score_ += 10 * save_.speed;
                if (score_ > save_.best_score) save_.best_score = score_;
                golds_.erase(golds_.begin() + static_cast<std::ptrdiff_t>(i));
                spawn_one_gold();
            } else {
                ++i;
            }
        }
    }

    bool touching_any_bug() const {
        for (const auto& b : bugs_) {
            if (b.x == bx_ && b.y == by_) return true;
        }
        return false;
    }

    std::vector<std::string> board() const {
        std::vector<std::string> rows(static_cast<size_t>(h_), std::string(static_cast<size_t>(w_), ' '));
        for (int y = 0; y < h_; ++y) {
            for (int x = 0; x < w_; ++x) {
                if (y == 0 || y == h_ - 1 || x == 0 || x == w_ - 1) rows[y][x] = '#';
            }
        }
        for (const auto& g : golds_) {
            rows[static_cast<size_t>(g.second)][static_cast<size_t>(g.first)] = 'G';
        }
        for (const auto& b : bugs_) {
            rows[static_cast<size_t>(b.y)][static_cast<size_t>(b.x)] = 'X';
        }
        rows[static_cast<size_t>(by_)][static_cast<size_t>(bx_)] = 'B';
        return rows;
    }

    void save_replay() const {
        std::ofstream ofs(replay_path_, std::ios::trunc);
        if (!ofs.is_open()) return;
        ofs << "BGC_NWDS_REPLAY_V4\nTOUCH=" << (touch_.active ? "1" : "0")
            << "\nSCORE=" << score_ << "\nFRAMES=" << frames_.size() << "\n";
        for (const auto& f : frames_) {
            ofs << f.step << "," << f.bx << "," << f.by << ","
                << f.score << "," << (f.bug_touch ? "1" : "0")
                << "," << (f.paused ? "1" : "0") << "\n";
        }
    }

    void save_screenshot() const {
        std::string fn = make_path("bgc_nwds_shot_" + now_stamp() + ".txt");
        std::ofstream ofs(fn, std::ios::trunc);
        if (!ofs.is_open()) return;
        ofs << "BGC NWDS SCREENSHOT | MODE=" << touch_.mode_label
            << " | SCORE=" << score_
            << " | GOLDS=" << golds_.size() << " | BUGS=" << bugs_.size() << "\n";
        for (const auto& r : board()) ofs << r << "\n";
    }
};

} // namespace bgc_nwds

int main() {
    bgc_nwds::run_startup_mp4_step();
    bgc_nwds::BeeGoldCore core;
    core.run_headless_cycle(60);
    return 0;
}
