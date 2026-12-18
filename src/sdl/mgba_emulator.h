#pragma once

#include <SDL2/SDL.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

struct mAVStream;
struct mCore;

class MGBAGameBoyAdvance {
public:
    MGBAGameBoyAdvance();
    ~MGBAGameBoyAdvance();

    bool scan_roms();
    std::size_t rom_count() const;
    const char* rom_name(std::size_t index) const;
    std::size_t selected_index() const;
    void move_selection(int delta);
    bool load_selected();
    bool load_default();
    bool active() const;

    void step();
    void draw(uint32_t* rgba, int width, int height, SDL_PixelFormat* format);
    bool handle_pad(Uint8 button, bool pressed);
    bool handle_axis(Uint8 axis, Sint16 value);
    void release_all_keys();
    void close();

private:
    static MGBAGameBoyAdvance* audio_owner_;
    static void audio_rate_changed(mAVStream* stream, unsigned rate);
    static void audio_frame(mAVStream* stream, int16_t left, int16_t right);

    bool load_rom(std::size_t index);
    bool open_audio();
    void close_audio();
    void set_audio_rate(unsigned rate);
    void flush_audio();
    void load_battery();
    void set_key(int key, bool pressed);

    mCore* core_ = nullptr;
    SDL_AudioDeviceID audio_device_ = 0;
    SDL_AudioSpec audio_obtained_{};
    SDL_AudioStream* audio_stream_ = nullptr;
    struct mAVStream* av_stream_storage_ = nullptr;

    std::vector<uint32_t> pixels_;
    std::vector<std::string> rom_names_;
    std::vector<std::string> rom_paths_;
    std::string rom_directory_;
    std::string save_path_;
    std::size_t selected_ = 0;

    int width_ = 240;
    int height_ = 160;
    int audio_rate_ = 32768;
    uint32_t keys_ = 0;
    uint64_t last_counter_ = 0;
    double frame_accumulator_ = 0.0;
    std::size_t audio_sample_count_ = 0;
    int16_t audio_samples_[8192]{};

    bool rom_loaded_ = false;
    bool axis_left_ = false;
    bool axis_right_ = false;
    bool axis_up_ = false;
    bool axis_down_ = false;
    bool axis_l_ = false;
    bool axis_r_ = false;
};