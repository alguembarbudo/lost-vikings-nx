#include "sameboy_emulator.h"
#include "play.h"
#include "sameboy_bootroms.h"
#include "v2_boot_trace.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

namespace {
static void sameboy_boot_rom_callback(GB_gameboy_t* gb, GB_boot_rom_t type) {
    if (type == GB_BOOT_ROM_CGB_E || type == GB_BOOT_ROM_CGB || type == GB_BOOT_ROM_CGB_0) {
        GB_load_boot_rom_from_buffer(gb, kSameBoyCgbBootRom, kSameBoyCgbBootRomSize);
    }
}


#ifdef LOST_VIKINGS_SWITCH
const char* kRomDirectory = "sdmc:/switch/lost-vikings-nx/roms";
#else
const char* kRomDirectory = "roms/gameboy";
#endif
bool has_rom_extension(const char* name) {
    const char* dot = std::strrchr(name, '.');
    if (!dot) return false;
    char ext[8] = {};
    std::size_t n = std::strlen(dot);
    if (n >= sizeof ext) return false;
    for (std::size_t i = 0; i < n; ++i)
        ext[i] = (char)std::tolower((unsigned char)dot[i]);
    return std::strcmp(ext, ".gb") == 0 || std::strcmp(ext, ".gbc") == 0;
}
void make_rom_directory(const char* path) {
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
}
}

SameBoyEmulator::SameBoyEmulator()
    : gb_(nullptr), audio_device_(0), audio_sample_count_(0), rom_directory_(kRomDirectory) {
    std::memset(audio_samples_, 0, sizeof audio_samples_);
    std::memset(pixels_, 0, sizeof pixels_);
}

SameBoyEmulator::~SameBoyEmulator() { close(); }

bool SameBoyEmulator::scan_roms() {
    rom_names_.clear();
    rom_paths_.clear();
    DIR* dir = opendir(rom_directory_.c_str());
    if (!dir) {
        make_rom_directory(rom_directory_.c_str());
        dir = opendir(rom_directory_.c_str());
    }
    if (!dir) return false;
    while (dirent* entry = readdir(dir)) {
        if (entry->d_name[0] == '.' || !has_rom_extension(entry->d_name)) continue;
        rom_names_.push_back(entry->d_name);
        rom_paths_.push_back(rom_directory_ + "/" + entry->d_name);
    }
    closedir(dir);
    std::vector<std::size_t> order(rom_names_.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [this](std::size_t a, std::size_t b) {
        return rom_names_[a] < rom_names_[b];
    });
    std::vector<std::string> names, paths;
    names.reserve(order.size()); paths.reserve(order.size());
    for (std::size_t i : order) {
        names.push_back(rom_names_[i]);
        paths.push_back(rom_paths_[i]);
    }
    rom_names_.swap(names);
    rom_paths_.swap(paths);
    return true;
}

std::size_t SameBoyEmulator::rom_count() const { return rom_names_.size(); }
const char* SameBoyEmulator::rom_name(std::size_t index) const {
    return index < rom_names_.size() ? rom_names_[index].c_str() : "";
}

bool SameBoyEmulator::load_default() {
    if (!scan_roms()) return false;
    static constexpr char kDefaultRom[] = "default.gb";
    constexpr std::size_t kDefaultRomLength = sizeof(kDefaultRom) - 1;
    for (std::size_t i = 0; i < rom_names_.size(); ++i) {
        const std::string& name = rom_names_[i];
        if (name.size() != kDefaultRomLength) continue;
        bool matches = true;
        for (std::size_t j = 0; j < kDefaultRomLength; ++j) {
            const unsigned char c = static_cast<unsigned char>(name[j]);
            if (static_cast<char>(std::tolower(c)) != kDefaultRom[j]) {
                matches = false;
                break;
            }
        }
        if (matches) return load_rom(i);
    }
    return false;
}

bool SameBoyEmulator::open_audio() {
    if (audio_stream_) return true;

    audio_stream_ = SDL_NewAudioStream(
        AUDIO_S16SYS, 2, 48000,
        AUDIO_S16SYS, 2, static_cast<int>(v2_audio_output_rate()));

    if (!audio_stream_) {
        std::fprintf(stderr, "SameBoy shared audio stream unavailable: %s\n", SDL_GetError());
        return false;
    }
    return true;
}

bool SameBoyEmulator::load_rom(std::size_t index) {
    if (index >= rom_paths_.size()) return false;
    close();
    gb_ = GB_alloc();
    if (!gb_) return false;
    if (!GB_init(gb_, GB_MODEL_CGB_E)) {
        GB_dealloc(gb_); gb_ = nullptr; return false;
    }
    // GB_init performs a reset. Install the bundled open-source CGB boot ROM
    // and reset once more so the cartridge starts through the real boot path.
    GB_set_boot_rom_load_callback(gb_, sameboy_boot_rom_callback);
    GB_reset(gb_);
    GB_set_user_data(gb_, this);
    GB_set_border_mode(gb_, GB_BORDER_NEVER);
    GB_set_rgb_encode_callback(gb_, rgb_callback);
    GB_set_pixels_output(gb_, pixels_);
    GB_set_sample_rate(gb_, 48000);
    GB_apu_set_sample_callback(gb_, sample_callback);
    if (GB_load_rom(gb_, rom_paths_[index].c_str()) != 0) {
        close();
        return false;
    }
    save_path_ = rom_paths_[index] + ".sav";
    GB_load_battery(gb_, save_path_.c_str());
    last_counter_ = SDL_GetPerformanceCounter();
    frame_accumulator_ = 1.0;
    if (!open_audio()) std::fprintf(stderr, "SameBoy audio unavailable: %s\n", SDL_GetError());
    return true;
}

bool SameBoyEmulator::active() const { return gb_ != nullptr; }

void SameBoyEmulator::sample_callback(GB_gameboy_t* gb, GB_sample_t* sample) {
    SameBoyEmulator* self = static_cast<SameBoyEmulator*>(GB_get_user_data(gb));
    if (!self || self->audio_sample_count_ + 2 > sizeof self->audio_samples_ / sizeof self->audio_samples_[0])
        return;
    self->audio_samples_[self->audio_sample_count_++] = sample->left;
    self->audio_samples_[self->audio_sample_count_++] = sample->right;
}

uint32_t SameBoyEmulator::rgb_callback(GB_gameboy_t*, uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

void SameBoyEmulator::flush_audio() {
    if (!audio_sample_count_) return;
    if (!audio_stream_) {
        audio_sample_count_ = 0;
        return;
    }

    const int bytes = static_cast<int>(audio_sample_count_ * sizeof(int16_t));
    const int put_result = SDL_AudioStreamPut(audio_stream_, audio_samples_, bytes);
    audio_sample_count_ = 0;
    if (put_result != 0) {
        std::fprintf(stderr, "SameBoy audio stream put failed: %s\n", SDL_GetError());
        return;
    }

    uint8_t output[8192];
    for (;;) {
        const int available = SDL_AudioStreamAvailable(audio_stream_);
        if (available <= 0) break;
        const int request = available < static_cast<int>(sizeof output)
            ? available : static_cast<int>(sizeof output);
        const int received = SDL_AudioStreamGet(audio_stream_, output, request);
        if (received <= 0) break;
        v2_emu_audio_push(
            reinterpret_cast<const int16_t*>(output),
            static_cast<uint32_t>(received / sizeof(int16_t)));
    }
}

void SameBoyEmulator::step() {
    if (!gb_) return;
    const uint64_t now = SDL_GetPerformanceCounter();
    const uint64_t frequency = SDL_GetPerformanceFrequency();
    if (!last_counter_) last_counter_ = now;
    double elapsed = frequency ? (double)(now - last_counter_) / (double)frequency : (1.0 / 60.0);
    last_counter_ = now;
    if (elapsed > 0.25) elapsed = 0.25;
    frame_accumulator_ += elapsed * 59.72750057;
    int frames = 0;
    while (frame_accumulator_ >= 1.0 && frames < 3) {
        audio_sample_count_ = 0;
        GB_run_frame(gb_);
        static bool sameboy_video_probe_done = false;
        if (!sameboy_video_probe_done) {
            std::size_t nonzero = 0;
            for (std::size_t i = 0; i < sizeof pixels_ / sizeof pixels_[0]; ++i) {
                if (pixels_[i] != 0) ++nonzero;
            }
            char video_probe[224];
            const std::size_t middle = (sizeof pixels_ / sizeof pixels_[0]) / 2;
            std::snprintf(video_probe, sizeof(video_probe),
                "SAMEBOY VIDEO: model_cgb=%u screen=%ux%u nonzero=%lu/%lu px0=%08lX mid=%08lX last=%08lX",
                GB_is_cgb(gb_) ? 1u : 0u,
                GB_get_screen_width(gb_), GB_get_screen_height(gb_),
                static_cast<unsigned long>(nonzero),
                static_cast<unsigned long>(sizeof pixels_ / sizeof pixels_[0]),
                static_cast<unsigned long>(pixels_[0]),
                static_cast<unsigned long>(pixels_[middle]),
                static_cast<unsigned long>(pixels_[(sizeof pixels_ / sizeof pixels_[0]) - 1]));
            v2_boot_trace(video_probe);
            sameboy_video_probe_done = true;
        }
        flush_audio();
        frame_accumulator_ -= 1.0;
        ++frames;
    }
}

void SameBoyEmulator::draw(uint32_t* rgba, int width, int height, SDL_PixelFormat* format) {
    if (!gb_ || !rgba || !format || width <= 0 || height <= 0) return;
    // Fit the 160x144 image to the available presenter canvas. The canvas on
    // Switch is commonly 640x240, where integer-only scaling would leave the
    // Game Boy image at 1x; nearest-neighbour sampling keeps pixel edges crisp.
    // Reserve a small status line at the bottom; never paint the return
    // hint over the Game Boy's last scanlines.
    const int image_height = height > 18 ? height - 18 : height;
    const double scale = std::min((double)width / 160.0, (double)image_height / 144.0);
    const int dw = std::max(1, (int)(160.0 * scale));
    const int dh = std::max(1, (int)(144.0 * scale));
    const int x0 = (width - dw) / 2, y0 = (image_height - dh) / 2;
    for (int y = 0; y < dh; ++y) {
        const int sy = (y * 144) / dh;
        for (int x = 0; x < dw; ++x) {
            const int sx = (x * 160) / dw;
            const uint32_t p = pixels_[sy * 160 + sx];
            const uint8_t r = (uint8_t)(p >> 16);
            const uint8_t g = (uint8_t)(p >> 8);
            const uint8_t b = (uint8_t)p;
            rgba[(y0 + y) * width + x0 + x] = SDL_MapRGBA(format, r, g, b, 255);
        }
    }
}

void SameBoyEmulator::set_key(GB_key_t key, bool pressed) {
    if (gb_) GB_set_key_state(gb_, key, pressed);
}

bool SameBoyEmulator::handle_pad(Uint8 button, bool pressed) {
    GB_key_t key;
    switch (button) {
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: key = GB_KEY_RIGHT; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  key = GB_KEY_LEFT; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:    key = GB_KEY_UP; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  key = GB_KEY_DOWN; break;
        case SDL_CONTROLLER_BUTTON_A:          key = GB_KEY_A; break;
        case SDL_CONTROLLER_BUTTON_B:          key = GB_KEY_B; break;
        case SDL_CONTROLLER_BUTTON_X:
        case SDL_CONTROLLER_BUTTON_BACK:       key = GB_KEY_SELECT; break;
        case SDL_CONTROLLER_BUTTON_Y:
        case SDL_CONTROLLER_BUTTON_START:      key = GB_KEY_START; break;
        default: return false;
    }
    set_key(key, pressed);
    return true;
}

bool SameBoyEmulator::handle_key(SDL_Keycode keycode, bool pressed) {
    GB_key_t key;
    switch (keycode) {
        case SDLK_RIGHT: key = GB_KEY_RIGHT; break;
        case SDLK_LEFT:  key = GB_KEY_LEFT; break;
        case SDLK_UP:    key = GB_KEY_UP; break;
        case SDLK_DOWN:  key = GB_KEY_DOWN; break;
        case SDLK_z:     key = GB_KEY_A; break;
        case SDLK_x:     key = GB_KEY_B; break;
        case SDLK_BACKSPACE: key = GB_KEY_SELECT; break;
        case SDLK_RETURN:
        case SDLK_SPACE: key = GB_KEY_START; break;
        default: return false;
    }
    set_key(key, pressed);
    return true;
}


bool SameBoyEmulator::handle_axis(Uint8 axis, Sint16 value) {
    if (!gb_) return false;
    const bool negative = value < -10000;
    const bool positive = value > 10000;
    if (axis == SDL_CONTROLLER_AXIS_LEFTX) {
        if (axis_left_ != negative) { axis_left_ = negative; set_key(GB_KEY_LEFT, negative); }
        if (axis_right_ != positive) { axis_right_ = positive; set_key(GB_KEY_RIGHT, positive); }
        return true;
    }
    if (axis == SDL_CONTROLLER_AXIS_LEFTY) {
        if (axis_up_ != negative) { axis_up_ = negative; set_key(GB_KEY_UP, negative); }
        if (axis_down_ != positive) { axis_down_ = positive; set_key(GB_KEY_DOWN, positive); }
        return true;
    }
    return false;
}

void SameBoyEmulator::close() {
    if (gb_) {
        GB_set_key_mask(gb_, (GB_key_mask_t)0);
        if (!save_path_.empty() && GB_save_battery_size(gb_) > 0)
            GB_save_battery(gb_, save_path_.c_str());
        GB_apu_set_sample_callback(gb_, nullptr);
        GB_free(gb_);
        GB_dealloc(gb_);
        gb_ = nullptr;
    }
    if (audio_stream_) {
        SDL_FreeAudioStream(audio_stream_);
        audio_stream_ = nullptr;
    }
    audio_device_ = 0;
    audio_sample_count_ = 0;
    last_counter_ = 0;
    frame_accumulator_ = 0.0;
    axis_left_ = axis_right_ = axis_up_ = axis_down_ = false;
    save_path_.clear();
}
