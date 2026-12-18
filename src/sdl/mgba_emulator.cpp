#include "v2_boot_trace.h"
#include "mgba_emulator.h"
#include "play.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>

#include <mgba/core/core.h>
#include <mgba/gba/core.h>
#include <mgba/internal/gba/input.h>
#include <mgba-util/vfs.h>

namespace {
const char* kGbaRomDirectory = "sdmc:/switch/lost-vikings-nx/roms";
const double kGbaFramesPerSecond = 59.72750057;
const int kPadDeadZone = 10000;

bool has_gba_extension(const char* name) {
    if (!name) return false;
    const char* dot = std::strrchr(name, '.');
    if (!dot) return false;
    char ext[8] = {};
    const std::size_t length = std::strlen(dot);
    if (length >= sizeof ext) return false;
    for (std::size_t i = 0; i < length; ++i) {
        ext[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(dot[i])));
    }
    return std::strcmp(ext, ".gba") == 0 || std::strcmp(ext, ".agb") == 0;
}

uint32_t gba_button_mask(int key) {
    return key >= 0 && key < 32 ? (1u << static_cast<unsigned>(key)) : 0u;
}
}

MGBAGameBoyAdvance* MGBAGameBoyAdvance::audio_owner_ = nullptr;

MGBAGameBoyAdvance::MGBAGameBoyAdvance()
    : rom_directory_(kGbaRomDirectory) {
}

MGBAGameBoyAdvance::~MGBAGameBoyAdvance() {
    close();
}

bool MGBAGameBoyAdvance::scan_roms() {
    rom_names_.clear();
    rom_paths_.clear();
    selected_ = 0;

    DIR* dir = opendir(rom_directory_.c_str());
    if (!dir) {
        mkdir(rom_directory_.c_str(), 0777);
        dir = opendir(rom_directory_.c_str());
    }
    if (!dir) return false;

    std::vector<std::pair<std::string, std::string>> entries;
    while (dirent* entry = readdir(dir)) {
        if (entry->d_name[0] == '.' || !has_gba_extension(entry->d_name)) continue;
        entries.emplace_back(entry->d_name, rom_directory_ + "/" + entry->d_name);
    }
    closedir(dir);

    std::sort(entries.begin(), entries.end(), [](const std::pair<std::string, std::string>& a, const std::pair<std::string, std::string>& b) {
        std::string left = a.first;
        std::string right = b.first;
        std::transform(left.begin(), left.end(), left.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::transform(right.begin(), right.end(), right.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return left < right;
    });

    rom_names_.reserve(entries.size());
    rom_paths_.reserve(entries.size());
    for (const auto& entry : entries) {
        rom_names_.push_back(entry.first);
        rom_paths_.push_back(entry.second);
    }
    return true;
}

std::size_t MGBAGameBoyAdvance::rom_count() const {
    return rom_names_.size();
}

const char* MGBAGameBoyAdvance::rom_name(std::size_t index) const {
    return index < rom_names_.size() ? rom_names_[index].c_str() : "";
}

std::size_t MGBAGameBoyAdvance::selected_index() const {
    return selected_;
}

void MGBAGameBoyAdvance::move_selection(int delta) {
    if (rom_names_.empty() || delta == 0) return;
    const int count = static_cast<int>(rom_names_.size());
    int next = static_cast<int>(selected_) + delta;
    next %= count;
    if (next < 0) next += count;
    selected_ = static_cast<std::size_t>(next);
}

bool MGBAGameBoyAdvance::load_selected() {
    return load_rom(selected_);
}

bool MGBAGameBoyAdvance::load_default() {
    if (!scan_roms()) return false;

    static constexpr char kDefaultRom[] = "default.gba";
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

bool MGBAGameBoyAdvance::active() const {
    return core_ != nullptr && rom_loaded_;
}

bool MGBAGameBoyAdvance::load_rom(std::size_t index) {
    if (index >= rom_paths_.size()) return false;
    close();
    selected_ = index;

    core_ = GBACoreCreate();
    if (!core_) return false;

    mCoreInitConfig(core_, nullptr);
    if (!core_->init(core_)) {
        mCoreConfigDeinit(&core_->config);
        std::free(core_);
        core_ = nullptr;
        return false;
    }

    // Run with the built-in HLE BIOS path; no proprietary BIOS file is needed.
    {
        struct mCoreOptions options = {};
        options.useBios = false;
        options.skipBios = true;
        options.volume = 0x100;
        options.audioBuffers = 1024;
        options.sampleRate = 32768;
        mCoreConfigLoadDefaults(&core_->config, &options);
    }
    mCoreLoadForeignConfig(core_, &core_->config);

    unsigned video_width = 240;
    unsigned video_height = 160;
    if (core_->desiredVideoDimensions) {
        core_->desiredVideoDimensions(core_, &video_width, &video_height);
    }
    if (video_width == 0 || video_height == 0 || video_width > 512 || video_height > 512) {
        video_width = 240;
        video_height = 160;
    }
    width_ = static_cast<int>(video_width);
    height_ = static_cast<int>(video_height);
    pixels_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), 0);

    if (!mCoreLoadFile(core_, rom_paths_[index].c_str())) {
        close();
        return false;
    }
    rom_loaded_ = true;
    save_path_ = rom_paths_[index] + ".sav";
    load_battery();

    // The public core API writes the software-rendered 240x160 frame here.
    core_->setVideoBuffer(core_, reinterpret_cast<color_t*>(pixels_.data()), static_cast<std::size_t>(width_));
    {
        char message[128];
        std::snprintf(message, sizeof(message),
            "MGBA DIAG: video=%ux%u color_t=%u pixel_element=%u",
            static_cast<unsigned>(width_),
            static_cast<unsigned>(height_),
            static_cast<unsigned>(sizeof(color_t)),
            static_cast<unsigned>(sizeof(pixels_[0])));
        v2_boot_trace(message);
    }
    open_audio(); // A missing audio device must not prevent the game from running.

    static struct mAVStream av_stream = {};
    av_stream_storage_ = &av_stream;
    av_stream.audioRateChanged = audio_rate_changed;
    av_stream.postAudioFrame = audio_frame;
    audio_owner_ = this;
    // Initialize the GBA CPU before attaching the AV callbacks.
    core_->reset(core_);
    v2_boot_trace("MGBA DIAG: core reset complete");
    core_->setAVStream(core_, &av_stream);
    v2_boot_trace("MGBA AUDIO: AV stream attached after reset");

    last_counter_ = SDL_GetPerformanceCounter();
    frame_accumulator_ = 1.0;
    release_all_keys();
    return true;
}

bool MGBAGameBoyAdvance::open_audio() {
    if (audio_stream_) return true;
    if (audio_rate_ <= 0) return false;
    set_audio_rate(static_cast<unsigned>(audio_rate_));
    if (!audio_stream_) {
        std::fprintf(stderr, "mGBA shared audio stream unavailable: %s\n", SDL_GetError());
        v2_boot_trace("MGBA AUDIO: shared SDL stream creation failed");
        return false;
    }
    v2_boot_trace("MGBA AUDIO: using shared SDL callback");
    return true;
}

void MGBAGameBoyAdvance::close_audio() {
    if (audio_stream_) {
        SDL_FreeAudioStream(audio_stream_);
        audio_stream_ = nullptr;
    }
    audio_sample_count_ = 0;
    std::memset(&audio_obtained_, 0, sizeof audio_obtained_);
    audio_device_ = 0;
}

void MGBAGameBoyAdvance::set_audio_rate(unsigned rate) {
    if (!rate) {
        v2_boot_trace("MGBA AUDIO: ignored zero-rate notification; retaining shared stream");
        return;
    }
    audio_rate_ = static_cast<int>(rate);
    if (audio_stream_) {
        SDL_FreeAudioStream(audio_stream_);
        audio_stream_ = nullptr;
    }
    if (!rate) return;

    audio_stream_ = SDL_NewAudioStream(
        AUDIO_S16SYS, 2, static_cast<int>(rate),
        AUDIO_S16SYS, 2, static_cast<int>(v2_audio_output_rate()));

    char message[160];
    std::snprintf(message, sizeof(message),
        "MGBA AUDIO: shared stream src=%u dst=%u created=%u",
        rate, v2_audio_output_rate(), audio_stream_ ? 1u : 0u);
    v2_boot_trace(message);

    if (!audio_stream_) {
        std::fprintf(stderr, "mGBA SDL_AudioStream failed: %s\n", SDL_GetError());
    }
}

void MGBAGameBoyAdvance::audio_rate_changed(mAVStream*, unsigned rate) {
    if (!audio_owner_) {
        v2_boot_trace("MGBA AUDIO: rate callback without owner");
        return;
    }
    audio_owner_->set_audio_rate(rate);

    char message[128];
    std::snprintf(message, sizeof(message),
        "MGBA AUDIO: rate callback rate=%u shared_stream=%u",
        rate, audio_owner_->audio_stream_ ? 1u : 0u);
    v2_boot_trace(message);
}

void MGBAGameBoyAdvance::audio_frame(mAVStream*, int16_t left, int16_t right) {
    MGBAGameBoyAdvance* self = audio_owner_;
    if (!self) return;
    if (self->audio_sample_count_ + 2 >
        sizeof self->audio_samples_ / sizeof self->audio_samples_[0]) return;

    self->audio_samples_[self->audio_sample_count_++] = left;
    self->audio_samples_[self->audio_sample_count_++] = right;
}

void MGBAGameBoyAdvance::flush_audio() {
    if (!audio_sample_count_) return;
    if (!audio_stream_) {
        audio_sample_count_ = 0;
        return;
    }

    const int bytes = static_cast<int>(audio_sample_count_ * sizeof(int16_t));
    const int put_result = SDL_AudioStreamPut(audio_stream_, audio_samples_, bytes);
    audio_sample_count_ = 0;
    if (put_result != 0) {
        std::fprintf(stderr, "mGBA audio stream put failed: %s\n", SDL_GetError());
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

void MGBAGameBoyAdvance::load_battery() {
    if (!core_ || save_path_.empty()) return;
    // GBALoadSave takes ownership of this writable VFile. The GBA core keeps
    // it mapped during play and unmaps/syncs/closes it in GBAUnloadROM().
    struct VFile* file = VFileOpen(save_path_.c_str(), O_RDWR | O_CREAT);
    if (!file) {
        std::fprintf(stderr, "mGBA save could not be opened: %s\n", save_path_.c_str());
        return;
    }
    if (!core_->loadSave(core_, file)) {
        file->close(file);
        std::fprintf(stderr, "mGBA save could not be attached: %s\n", save_path_.c_str());
    }
}

void MGBAGameBoyAdvance::set_key(int key, bool pressed) {
    if (!core_) return;
    const uint32_t mask = gba_button_mask(key);
    if (pressed) keys_ |= mask;
    else keys_ &= ~mask;
    core_->setKeys(core_, keys_);
}

bool MGBAGameBoyAdvance::handle_pad(Uint8 button, bool pressed) {
    int key = GBA_KEY_NONE;
    switch (button) {
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: key = GBA_KEY_RIGHT; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  key = GBA_KEY_LEFT; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP:    key = GBA_KEY_UP; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  key = GBA_KEY_DOWN; break;
        case SDL_CONTROLLER_BUTTON_A:          key = GBA_KEY_A; break;
        case SDL_CONTROLLER_BUTTON_B:          key = GBA_KEY_B; break;
        case SDL_CONTROLLER_BUTTON_X:
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  key = GBA_KEY_L; break;
        case SDL_CONTROLLER_BUTTON_Y:
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: key = GBA_KEY_R; break;
        case SDL_CONTROLLER_BUTTON_BACK:       key = GBA_KEY_SELECT; break;
        case SDL_CONTROLLER_BUTTON_START:      key = GBA_KEY_START; break;
        default: return false;
    }
    set_key(key, pressed);
    return true;
}

bool MGBAGameBoyAdvance::handle_axis(Uint8 axis, Sint16 value) {
    if (!core_) return false;
    const bool negative = value < -kPadDeadZone;
    const bool positive = value > kPadDeadZone;
    if (axis == SDL_CONTROLLER_AXIS_LEFTX) {
        if (axis_left_ != negative) { axis_left_ = negative; set_key(GBA_KEY_LEFT, negative); }
        if (axis_right_ != positive) { axis_right_ = positive; set_key(GBA_KEY_RIGHT, positive); }
        return true;
    }
    if (axis == SDL_CONTROLLER_AXIS_LEFTY) {
        if (axis_up_ != negative) { axis_up_ = negative; set_key(GBA_KEY_UP, negative); }
        if (axis_down_ != positive) { axis_down_ = positive; set_key(GBA_KEY_DOWN, positive); }
        return true;
    }
    if (axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) {
        const bool pressed = value > 16000;
        if (axis_l_ != pressed) { axis_l_ = pressed; set_key(GBA_KEY_L, pressed); }
        return true;
    }
    if (axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
        const bool pressed = value > 16000;
        if (axis_r_ != pressed) { axis_r_ = pressed; set_key(GBA_KEY_R, pressed); }
        return true;
    }
    return false;
}

void MGBAGameBoyAdvance::release_all_keys() {
    keys_ = 0;
    axis_left_ = axis_right_ = axis_up_ = axis_down_ = false;
    axis_l_ = axis_r_ = false;
    if (core_) core_->setKeys(core_, 0);
}

void MGBAGameBoyAdvance::step() {
    if (!active()) return;
    const uint64_t now = SDL_GetPerformanceCounter();
    const uint64_t frequency = SDL_GetPerformanceFrequency();
    if (!last_counter_) last_counter_ = now;
    double elapsed = frequency ? static_cast<double>(now - last_counter_) / static_cast<double>(frequency) : (1.0 / 60.0);
    last_counter_ = now;
    if (elapsed > 0.25) elapsed = 0.25;
    frame_accumulator_ += elapsed * kGbaFramesPerSecond;

    int frames = 0;
    while (frame_accumulator_ >= 1.0 && frames < 3) {
        audio_sample_count_ = 0;
        static bool mgba_diag_first_frame_logged = false;
        const bool mgba_diag_first_frame = !mgba_diag_first_frame_logged;

        if (mgba_diag_first_frame) {
            v2_boot_trace("MGBA DIAG: before first runFrame");
        }

        core_->runFrame(core_);
        static unsigned mgba_audio_probe_frames = 0;
        if (mgba_audio_probe_frames < 5) {
            char audio_probe[160];
            std::snprintf(audio_probe, sizeof(audio_probe),
                "MGBA AUDIO: frame=%u captured_s16=%lu stream=%u",
                mgba_audio_probe_frames + 1,
                static_cast<unsigned long>(audio_sample_count_),
                audio_stream_ ? 1u : 0u);
            v2_boot_trace(audio_probe);
            ++mgba_audio_probe_frames;
        }
        if (mgba_diag_first_frame) {
            std::size_t nonzero = 0;
            for (std::size_t i = 0; i < pixels_.size(); ++i) {
                if (pixels_[i] != 0) ++nonzero;
            }

            const std::size_t middle = pixels_.size() / 2;
            char message[192];

            std::snprintf(message, sizeof(message),
                "MGBA DIAG: runFrame returned; nonzero=%lu/%lu; px0=%08lX; mid=%08lX; last=%08lX",
                static_cast<unsigned long>(nonzero),
                static_cast<unsigned long>(pixels_.size()),
                pixels_.empty() ? 0ul : static_cast<unsigned long>(pixels_[0]),
                pixels_.empty() ? 0ul : static_cast<unsigned long>(pixels_[middle]),
                pixels_.empty() ? 0ul : static_cast<unsigned long>(pixels_.back()));

            v2_boot_trace(message);
            mgba_diag_first_frame_logged = true;
        }
        flush_audio();
        frame_accumulator_ -= 1.0;
        ++frames;
    }
}

void MGBAGameBoyAdvance::draw(uint32_t* rgba, int width, int height, SDL_PixelFormat* format) {
    if (!active() || !rgba || !format || width <= 0 || height <= 0 || width_ <= 0 || height_ <= 0) return;
    const int image_height = height > 18 ? height - 18 : height;
    const double sx = static_cast<double>(width) / static_cast<double>(width_);
    const double sy = static_cast<double>(image_height) / static_cast<double>(height_);
    const double scale = sx < sy ? sx : sy;
    const int draw_width = std::max(1, static_cast<int>(static_cast<double>(width_) * scale));
    const int draw_height = std::max(1, static_cast<int>(static_cast<double>(height_) * scale));
    const int x0 = (width - draw_width) / 2;
    const int y0 = (image_height - draw_height) / 2;

    for (int y = 0; y < draw_height; ++y) {
        const int source_y = (y * height_) / draw_height;
        for (int x = 0; x < draw_width; ++x) {
            const int source_x = (x * width_) / draw_width;
            const uint32_t pixel = pixels_[static_cast<std::size_t>(source_y) * static_cast<std::size_t>(width_) + static_cast<std::size_t>(source_x)];
            const uint8_t red = static_cast<uint8_t>(pixel & 0xFFu);
            const uint8_t green = static_cast<uint8_t>((pixel >> 8) & 0xFFu);
            const uint8_t blue = static_cast<uint8_t>((pixel >> 16) & 0xFFu);
            rgba[static_cast<std::size_t>(y0 + y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x0 + x)] =
                SDL_MapRGBA(format, red, green, blue, 255);
        }
    }
}

void MGBAGameBoyAdvance::close() {
    if (core_) {
        release_all_keys();
        if (core_->setAVStream) core_->setAVStream(core_, nullptr);
        if (core_->unloadROM) core_->unloadROM(core_);
        mCoreConfigDeinit(&core_->config);
        core_->deinit(core_);
        // GBACoreCreate() allocates the GBACore wrapper separately; deinit()
        // releases its internals but does not free that outer allocation.
        std::free(core_);
        core_ = nullptr;
    }
    if (audio_owner_ == this) audio_owner_ = nullptr;
    close_audio();
    av_stream_storage_ = nullptr;
    rom_loaded_ = false;
    audio_sample_count_ = 0;
    audio_rate_ = 32768;
    last_counter_ = 0;
    frame_accumulator_ = 0.0;
    width_ = 240;
    height_ = 160;
    pixels_.clear();
    save_path_.clear();
    release_all_keys();
}