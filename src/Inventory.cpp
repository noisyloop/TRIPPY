#include "Inventory.h"

#include <algorithm>
#include <unordered_map>

#include "Assets.h"
#include "Renderer.h"

std::string Inventory::displayName(const std::string& itemId) {
    static const std::unordered_map<std::string, std::string> names = {
        {"apology_note", "Apology Note"},
        {"humming_pebble", "Humming Pebble"},
        {"third_eye_marble", "Third Eye Marble"},
        {"core_spark", "Core Spark"},
        {"moon_milk", "Moon Milk"},
        {"library_page", "Library Page"},
        {"color_nine_seed", "Seed of the Color Nine"},
        {"saucer_song", "Saucer Song"},
        {"choir_echo", "Choir Echo"},
        {"visa_of_now", "Visa of Now"},
        {"feather_of_letting_go", "Feather of Letting Go"},
        {"the_color_nine", "The Color Nine"},
        {"kaleidoscope_lens", "Kaleidoscope Lens"},
        {"prism_shard", "Prism Shard"},
        {"unblinking_fig", "Unblinking Fig"},
        {"spore_of_yes", "Spore of Yes"},
        {"liquid_clock", "Liquid Clock"},
        {"jar_of_ocean", "Jar of Ocean"},
        {"forgotten_word", "A Forgotten Word"},
        {"tiny_you", "Tiny You"},
        {"lost_umbrella", "Lost Umbrella"},
        {"iris_lens", "Iris Lens"},
        {"mycelial_thread", "Mycelial Thread"},
        {"static_halo", "Static Halo"},
        {"golden_token", "Golden Token"},
        {"glow_worm_jar", "Glow Worm Jar"},
        {"bottled_aurora", "Bottled Aurora"},
        {"lava_seed", "Lava Seed"},
        {"color_ten", "The Color Ten"},
    };
    auto it = names.find(itemId);
    if (it != names.end()) return it->second;
    // Fallback: "some_item_id" -> "some item id"
    std::string pretty = itemId;
    std::replace(pretty.begin(), pretty.end(), '_', ' ');
    return pretty;
}

bool Inventory::has(const std::string& itemId) const {
    return std::find(items_.begin(), items_.end(), itemId) != items_.end();
}

void Inventory::add(const std::string& itemId) {
    if (!has(itemId))
        items_.push_back(itemId);
}

void Inventory::render(Renderer& r, Assets& assets) const {
    const SDL_Rect panel{r.width() / 2 - 180, 80, 360, 320};
    r.fillRect(panel, SDL_Color{16, 10, 28, 240});
    r.outlineRect(panel, SDL_Color{255, 179, 71, 255});

    r.drawText(assets, "INVENTORY", panel.x + 16, panel.y + 12, SDL_Color{255, 179, 71, 255});
    int y = panel.y + 12 + assets.fontHeight() + 12;

    if (items_.empty()) {
        r.drawText(assets, "(empty pockets, heavy heart)", panel.x + 16, y,
                   SDL_Color{160, 150, 175, 255});
        return;
    }
    for (const auto& id : items_) {
        SDL_Texture* icon = assets.sprite(id);
        SDL_Rect dst{panel.x + 16, y, 24, 24};
        SDL_RenderCopy(r.sdl(), icon, nullptr, &dst);
        r.drawText(assets, displayName(id), panel.x + 50, y + 2, SDL_Color{235, 231, 240, 255});
        y += 32;
    }
}
