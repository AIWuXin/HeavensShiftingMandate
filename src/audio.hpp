#pragma once
#include <cstdint>
#include <vector>
#include <memory>

namespace mandate {
// Keep UI one-shots independent of both synchronized score tracks.
enum class Cue { Film, Tick, Accept };
std::vector<uint8_t> wave(Cue cue,int volume);
struct Audio {
    std::vector<uint8_t> bytes;
    void play(Cue cue,int volume);
    void stop();
    ~Audio(){stop();}
};
struct UI;
std::vector<uint8_t> preview_audio();
std::vector<uint8_t> journey_audio(double at,unsigned seconds);
class CyclePlayer {
    struct Mixer;
    std::unique_ptr<Mixer> mixer_;
public:
    CyclePlayer();
    ~CyclePlayer();
    void update(UI& ui,bool minimized,double step=0);
};
}

