#pragma once

#include <memory>
#include <string>
#include <unordered_set>

#include "Assets.h"
#include "Audio.h"
#include "Dialogue.h"
#include "Duel.h"
#include "Input.h"
#include "Inventory.h"
#include "Player.h"
#include "Renderer.h"
#include "Room.h"
#include "RoomLoader.h"
#include "SaveGame.h"
#include "TripFX.h"

#include <deque>

// Headless screenshot request (trippy --shot <room|title> <out.png> ...):
// skips the save file entirely, runs a fixed number of frames, writes a PNG.
struct ShotRequest {
    std::string room;    // "title" = the title screen
    std::string out;     // PNG path
    std::string talk;    // npc id to be mid-conversation with (optional)
    double seconds = 2.5;
    int width = 1280, height = 720;
};

// Top-level game: owns every subsystem, runs the loop, switches rooms.
class Game {
public:
    // throws std::runtime_error if a critical asset is missing
    explicit Game(const ShotRequest* shot = nullptr);
    void run();

private:
    enum class State { Title, Exploring, InDialogue, InventoryOpen, InDuel, Cutscene };

    // fromDir is the direction the player travelled to get here (spawns them
    // at the matching door); nullptr = use explicit/default position.
    void enterRoom(const std::string& name, const Direction* fromDir,
                   bool autosave);
    void save();
    void update(double dt);
    void updateTitle(double dt);
    void updateExploring(double dt);
    void tryInteract();
    void pickupItemsUnderPlayer();
    void render();
    void renderTitle();
    void renderWorld(double fxTrip, double pulse);
    void renderStatusBar();
    void renderToast();
    void toast(std::string text, double seconds = 3.0) { toast_ = std::move(text); toastTime_ = seconds; }
    void finishDuel();
    void updateSpecialTiles();
    void renderCutscene(int camX, int camY, float zoom);

    bool hasFlag(const std::string& f) const { return flags_.contains(f); }
    void setFlag(const std::string& f) { flags_.insert(f); }

    // Calm mode (photosensitivity): persisted as the "opt_calm" flag.
    bool calm() const { return hasFlag("opt_calm"); }
    void toggleCalm();
    void handleGlobalKeys();

    Renderer renderer_;
    Assets assets_;
    Audio audio_;
    Input input_;
    RoomLoader roomLoader_;
    SaveGame saveGame_;

    TripFX tripFx_;

    Player player_;
    Inventory inventory_;
    DialogueBox dialogue_;
    Duel duel_;
    std::unique_ptr<Room> room_;
    std::unordered_set<std::string> flags_;

    State state_ = State::Title;
    bool running_ = true;
    double worldTime_ = 0;   // drives ambient animation
    double titleHold_ = 0;   // seconds any key has been held on the title screen

    // Effect levels ease toward the current room's .meta values.
    double trip_ = 0;
    double kaleido_ = 0;
    double melt_ = 0;
    double chroma_ = 0;
    bool shotMode_ = false;   // never read or write the save in shot mode
    ShotRequest shot_;
    void startConversation(Entity& e);
    struct Ghost { double x, y; std::string frame; };
    std::deque<Ghost> trail_;  // player afterimages, newest first
    double trailClock_ = 0;

    // Music follows movement; visuals pulse on the synth's beat.
    double musicEnergy_ = 0;
    int turns_ = 0;
    Facing lastFacing_ = Facing::Down;
    uint32_t lastBeat_ = 0;
    double beatPulse_ = 0;   // 1 on a beat, decays to 0

    // Tractor-beam cutscene between rooms.
    double cutTime_ = 0;
    std::string cutTarget_;
    Direction cutDir_ = Direction::North;
    static constexpr double kBeamSeconds = 2.8;

    double entryX_ = 0, entryY_ = 0;  // where the player entered (void fallback)
    int visits_ = 0;                  // rooms entered this session (drives the deepening trip)
    int viewW_ = 800, viewH_ = 560;   // visible world size this frame (after zoom)
    bool onWarp_ = false;             // standing on the warp we arrived on

    std::string toast_;      // short centered message (doors, rewards)
    double toastTime_ = 0;

    static constexpr double kTitleHoldSeconds = 0.8;
};
