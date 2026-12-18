#pragma once

#include <SDL2/SDL.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "gb.h"

class SameBoyEmulator {
public:
    SameBoyEmulator();
    ~SameBoyEmulator();

    bool scan_roms();
    std::size_t rom_count() const;
    const char* rom_name(std::size_t index) const;
    bool load_rom(std::size_t index);
    bool load_default();
    bool active() const;
    void step();
    void draw(uint32_t* rgba, int width, int height, SDL_PixelFormat* format);
    void set_key(GB_key_t key, bool pressed);
    bool handle_pad(Uint8 button, bool pressed);
    bool handle_axis(Uint8 axis, Sint16 value);
    bool handle_key(SDL_Keycode key, bool pressed);
    void close();

private:
    static void sample_callback(GB_gameboy_t* gb, GB_sample_t* sample);
    static uint32_t rgb_callback(GB_gameboy_t* gb, uint8_t r, uint8_t g, uint8_t b);
    bool open_audio();
    void flush_audio();

    GB_gameboy_t* gb_;
    SDL_AudioDeviceID audio_device_ = 0;
    SDL_AudioStream* audio_stream_ = nullptr;
    int16_t audio_samples_[4096];
    std::size_t audio_sample_count_;
    uint32_t pixels_[160 * 144];
    std::vector<std::string> rom_names_;
    std::vector<std::string> rom_paths_;
    std::string rom_directory_;
    std::string save_path_;
    uint64_t last_counter_ = 0;
    double frame_accumulator_ = 0.0;
    bool axis_left_ = false, axis_right_ = false, axis_up_ = false, axis_down_ = false;
};
