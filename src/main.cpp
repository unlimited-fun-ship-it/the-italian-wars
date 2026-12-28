#include "world.hpp"
#include "battle.hpp"
#include "updater.hpp"
#include "family.hpp"
#include "scripting.hpp"

#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

namespace {

using namespace italianwars;

constexpr float kPi = 3.14159265358979323846f;
constexpr float kMaxCameraPitch = 1.28f;
constexpr float kMinCameraPitch = 0.34f;
constexpr float kMinCameraDistance = 58.0f;
constexpr float kMaxCameraDistance = 245.0f;

const Color kInk = {9, 15, 17, 255};
const Color kInkSoft = {17, 25, 27, 255};
const Color kPanel = {13, 21, 22, 235};
const Color kPanelBorder = {77, 87, 78, 180};
const Color kSand = {224, 214, 192, 255};
const Color kSandDim = {158, 151, 132, 255};
const Color kAmber = {224, 169, 76, 255};
const Color kAmberBright = {247, 201, 112, 255};
const Color kInkText = {17, 23, 22, 255};
const Color kWaterTop = {17, 29, 34, 255};
const Color kWaterBottom = {83, 92, 77, 255};

// v1.41: one sun direction drives terrain lighting, cast shadows and the sun
// in the sky. It sits front-left of the default camera so it is visible.
Vector3 sun_direction() {
    return Vector3Normalize(Vector3{-0.35f, 0.78f, -0.52f});
}

// Renaissance dispatch palette: vellum, sepia ink, old gold, dark walnut.
const Color kVellum = {226, 210, 173, 255};
const Color kVellumDark = {196, 174, 132, 255};
const Color kSepiaInk = {43, 31, 21, 255};
const Color kSepiaDim = {99, 76, 51, 255};
const Color kSepiaGold = {128, 86, 27, 255};
const Color kWalnut = {40, 28, 19, 255};
const Color kWalnutEdge = {92, 67, 39, 255};
const Color kOldGold = {201, 161, 83, 255};

struct Fonts {
    Font display = {};
    Font serif = {};
    Font sans = {};
    Font sans_bold = {};
    bool loaded = false;
};

constexpr int kMalePortraitCount = 32;
constexpr int kFemalePortraitCount = 24;

struct ArtState {
    Texture2D crests[4] = {};
    Texture2D icons[4] = {};
    Texture2D portraits_male[kMalePortraitCount] = {};
    Texture2D portraits_female[kFemalePortraitCount] = {};
    Texture2D unit_cards[4] = {};
    Texture2D unit_portraits[4] = {};
    Texture2D building_cards[3] = {};
    Texture2D wood = {};
    Texture2D parchment = {};
    Texture2D title_background = {};
    Texture2D corners[4] = {};
    Texture2D divider = {};
};

struct CameraRig {
    Vector3 target = {0.0f, 1.7f, 0.0f};
    float yaw = -0.42f;
    float pitch = 0.77f;
    float distance = 164.0f;
    float min_distance = kMinCameraDistance;
    float max_distance = kMaxCameraDistance;
    float max_target_x = 74.0f;
    float max_target_z = 54.0f;
    float pan_speed = 30.0f;
    Camera3D camera = {};
};

struct UiState {
    Rectangle end_turn = {};
    Rectangle province_panel = {};
    Rectangle top_bar = {};
    Rectangle bottom_bar = {};
    // v1.38 settlement tabs.
    Rectangle tab_buttons[4] = {};
    Rectangle building_cards[3] = {};
    Rectangle building_buttons[3] = {};
    Rectangle build_new_button = {};
    Rectangle unit_cards[4] = {};
    Rectangle retrain_button = {};
    Rectangle shortcuts_button = {};
    int settlement_tab = 0;
    int building_page = 0;
    int building_page_count = 1;
    int unit_page = 0;
    int unit_page_count = 1;
    Rectangle army_button = {};
    Rectangle muster_button = {};
    Rectangle family_button = {};
    Rectangle build_button = {};
    Rectangle map_button = {};
    Rectangle roster_button = {};
    bool show_roster_button = false;
    Rectangle restart_button = {};
    Rectangle recruit_buttons[4] = {};
    int recruit_costs[4] = {0, 0, 0, 0};
    int recruit_page = 0;
    int recruit_page_count = 1;
    bool show_province_panel = false;
    bool show_army_button = false;
    bool show_muster_button = false;
    bool show_recruit_row = false;
    bool game_over = false;
};

enum class MusicTrack {
    None = -1,
    Title = 0,
    Campaign = 1,
    Battle = 2,
};

struct AudioState {
    bool ready = false;
    bool muted = false;
    MusicTrack current = MusicTrack::None;
    Music title = {};
    Music campaign = {};
    Music battle = {};
    Sound click = {};
    Sound horn = {};
};

struct TerrainScene {
    Model terrain = {};
    Model water = {};
    Shader terrain_shader = {};
    Shader water_shader = {};
    Shader sky_shader = {};
    int loc_sky_forward = -1;
    int loc_sky_right = -1;
    int loc_sky_up = -1;
    int loc_sky_tan_half = -1;
    int loc_sky_aspect = -1;
    int loc_sky_sun = -1;
    int loc_light = -1;
    int loc_camera = -1;
    int loc_fog_color = -1;
    int loc_fog_start = -1;
    int loc_fog_end = -1;
    int loc_time = -1;
    int loc_deep = -1;
    int loc_shallow = -1;
    int loc_sky = -1;
    // v1.35: terrain fog-of-war mask (unseen land darkened).
    Texture2D fog_mask = {};
    unsigned long long fog_hash = 0;
    int loc_fog_mask = -1;
    int loc_fog_map_size = -1;
    int loc_fog_enabled = -1;
};

Fonts g_fonts;
AudioState g_audio;
ArtState g_art;
TerrainScene g_scene;
std::string g_asset_root = "assets";
std::vector<std::string> g_mod_asset_roots;

std::string detect_asset_root() {
    std::string root = "assets";
    if (!FileExists((root + "/fonts/DejaVuSerif-Bold.ttf").c_str())) {
        std::string directory = GetApplicationDirectory();
        if (!directory.empty() && directory.back() != '/') {
            directory += '/';
        }
        root = directory + "assets";
    }
    return root;
}

std::string asset_file(const std::string& relative) {
    return resolve_asset_file(g_asset_root, g_mod_asset_roots, relative);
}
std::vector<int> g_terrain_owners;

Color to_color(Rgb c, unsigned char alpha = 255) {
    return Color{c.r, c.g, c.b, alpha};
}

Color mix_color(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return Color{
        static_cast<unsigned char>(static_cast<float>(a.r) + (static_cast<float>(b.r) - static_cast<float>(a.r)) * t),
        static_cast<unsigned char>(static_cast<float>(a.g) + (static_cast<float>(b.g) - static_cast<float>(a.g)) * t),
        static_cast<unsigned char>(static_cast<float>(a.b) + (static_cast<float>(b.b) - static_cast<float>(a.b)) * t),
        static_cast<unsigned char>(static_cast<float>(a.a) + (static_cast<float>(b.a) - static_cast<float>(a.a)) * t),
    };
}

Color shade(Color c, float factor) {
    return Color{
        static_cast<unsigned char>(std::clamp(static_cast<float>(c.r) * factor, 0.0f, 255.0f)),
        static_cast<unsigned char>(std::clamp(static_cast<float>(c.g) * factor, 0.0f, 255.0f)),
        static_cast<unsigned char>(std::clamp(static_cast<float>(c.b) * factor, 0.0f, 255.0f)),
        c.a,
    };
}

Font load_font_file(const std::string& path, int size) {
    if (!FileExists(path.c_str())) {
        return GetFontDefault();
    }
    Font font = LoadFontEx(path.c_str(), size, nullptr, 0);
    if (!IsFontValid(font)) {
        return GetFontDefault();
    }
    // The UI draws the 64px atlases down to 11-24px; mipmaps keep the thin
    // Garamond strokes from breaking up at small sizes.
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    return font;
}

void load_fonts() {
    std::string root = "assets";
    if (!FileExists((root + "/fonts/DejaVuSerif-Bold.ttf").c_str())) {
        std::string directory = GetApplicationDirectory();
        if (!directory.empty() && directory.back() != '/') {
            directory += '/';
        }
        root = directory + "assets";
    }
    g_asset_root = root;
    // Period faces (SIL OFL) for the Renaissance-dispatch look; fall back to
    // the earlier DejaVu faces if a font is missing.
    const auto load_with_fallback = [&](const std::string& primary, const std::string& fallback, int size) {
        const std::string primary_path = resolve_asset_file(root, g_mod_asset_roots, "fonts/" + primary);
        if (FileExists(primary_path.c_str())) {
            return load_font_file(primary_path, size);
        }
        return load_font_file(resolve_asset_file(root, g_mod_asset_roots, "fonts/" + fallback), size);
    };
    g_fonts.display = load_with_fallback("CinzelDecorative-Bold.ttf", "DejaVuSerif-Bold.ttf", 96);
    g_fonts.serif = load_with_fallback("Cinzel.ttf", "DejaVuSerif-Bold.ttf", 64);
    g_fonts.sans = load_with_fallback("EBGaramond.ttf", "DejaVuSans.ttf", 36);
    // Labels, buttons and numbers use the Garamond face: at UI sizes Cinzel's
    // wide capitals became too small and airy for buttons; Cinzel stays for
    // headings, map labels and the big numbers that suit engraved capitals.
    g_fonts.sans_bold = load_with_fallback("EBGaramond.ttf", "DejaVuSans-Bold.ttf", 36);
    g_fonts.loaded = true;
}



void load_art() {
    const char* crest_names[4] = {"france", "venice", "papal", "spain"};
    const char* icon_names[4] = {"pikes", "swords", "crossbows", "cavalry"};
    for (int i = 0; i < 4; ++i) {
        g_art.crests[i] = LoadTexture(asset_file("ui/crest_" + std::string(crest_names[i]) + ".png").c_str());
        g_art.icons[i] = LoadTexture(asset_file("ui/icon_" + std::string(icon_names[i]) + ".png").c_str());
        if (IsTextureValid(g_art.crests[i])) {
            SetTextureFilter(g_art.crests[i], TEXTURE_FILTER_BILINEAR);
        }
        if (IsTextureValid(g_art.icons[i])) {
            SetTextureFilter(g_art.icons[i], TEXTURE_FILTER_BILINEAR);
        }
    }
    const auto load_ui_texture = [&](Texture2D& texture, const std::string& name) {
        texture = LoadTexture(asset_file("ui/" + name).c_str());
        if (IsTextureValid(texture)) {
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        }
    };
    for (int i = 0; i < kMalePortraitCount; ++i) {
        char name[48];
        std::snprintf(name, sizeof(name), "portraits/male_%02d.png", i);
        load_ui_texture(g_art.portraits_male[i], name);
    }
    for (int i = 0; i < kFemalePortraitCount; ++i) {
        char name[48];
        std::snprintf(name, sizeof(name), "portraits/female_%02d.png", i);
        load_ui_texture(g_art.portraits_female[i], name);
    }
    const char* card_unit_names[4] = {"unit_pikes", "unit_swords", "unit_crossbows", "unit_cavalry"};
    const char* card_building_names[3] = {"building_market", "building_walls", "building_barracks"};
    for (int i = 0; i < 4; ++i) {
        load_ui_texture(g_art.unit_cards[i], std::string("cards/") + card_unit_names[i] + ".png");
        load_ui_texture(g_art.unit_portraits[i], std::string("units/") + icon_names[i] + ".png");
    }
    for (int i = 0; i < 3; ++i) {
        load_ui_texture(g_art.building_cards[i], std::string("cards/") + card_building_names[i] + ".png");
    }
    load_ui_texture(g_art.wood, "wood.jpg");
    load_ui_texture(g_art.parchment, "parchment.jpg");
    load_ui_texture(g_art.title_background, "title_background.jpg");
    load_ui_texture(g_art.divider, "divider.png");
    load_ui_texture(g_art.corners[0], "corner_tl.png");
    load_ui_texture(g_art.corners[1], "corner_tr.png");
    load_ui_texture(g_art.corners[2], "corner_bl.png");
    load_ui_texture(g_art.corners[3], "corner_br.png");
}

void set_window_icon() {
    const std::string path = asset_file("ui/game_icon.png");
    if (!FileExists(path.c_str())) {
        return;
    }
    Image icon = LoadImage(path.c_str());
    if (icon.data != nullptr) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
}

void unload_art() {
    for (int i = 0; i < 4; ++i) {
        if (IsTextureValid(g_art.crests[i])) UnloadTexture(g_art.crests[i]);
        if (IsTextureValid(g_art.icons[i])) UnloadTexture(g_art.icons[i]);
        g_art.crests[i] = Texture2D{};
        g_art.icons[i] = Texture2D{};
    }
    for (int i = 0; i < kMalePortraitCount; ++i) {
        if (IsTextureValid(g_art.portraits_male[i])) UnloadTexture(g_art.portraits_male[i]);
        g_art.portraits_male[i] = Texture2D{};
    }
    for (int i = 0; i < kFemalePortraitCount; ++i) {
        if (IsTextureValid(g_art.portraits_female[i])) UnloadTexture(g_art.portraits_female[i]);
        g_art.portraits_female[i] = Texture2D{};
    }
    for (int i = 0; i < 4; ++i) {
        if (IsTextureValid(g_art.unit_cards[i])) UnloadTexture(g_art.unit_cards[i]);
        if (IsTextureValid(g_art.unit_portraits[i])) UnloadTexture(g_art.unit_portraits[i]);
        g_art.unit_cards[i] = Texture2D{};
        g_art.unit_portraits[i] = Texture2D{};
    }
    for (int i = 0; i < 3; ++i) {
        if (IsTextureValid(g_art.building_cards[i])) UnloadTexture(g_art.building_cards[i]);
        g_art.building_cards[i] = Texture2D{};
    }
    for (Texture2D* texture : {&g_art.wood, &g_art.parchment, &g_art.title_background, &g_art.divider,
                               &g_art.corners[0], &g_art.corners[1], &g_art.corners[2], &g_art.corners[3]}) {
        if (IsTextureValid(*texture)) {
            UnloadTexture(*texture);
        }
        *texture = Texture2D{};
    }
}

bool draw_crest(int faction, float center_x, float center_y, float size) {
    if (faction < 0 || faction >= 4 || !IsTextureValid(g_art.crests[faction])) {
        return false;
    }
    const Texture2D& texture = g_art.crests[faction];
    DrawTexturePro(texture,
                   Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                   Rectangle{center_x - size * 0.5f, center_y - size * 0.5f, size, size},
                   Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    return true;
}

bool draw_unit_icon(int type, float center_x, float center_y, float size) {
    if (type < 0 || type >= 4 || !IsTextureValid(g_art.icons[type])) {
        return false;
    }
    const Texture2D& texture = g_art.icons[type];
    DrawTexturePro(texture,
                   Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                   Rectangle{center_x - size * 0.5f, center_y - size * 0.5f, size, size},
                   Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    return true;
}

bool draw_unit_card(int type, Rectangle rect, Color border, float dim = 1.0f) {
    if (type < 0 || type >= 4) {
        return false;
    }
    if (IsTextureValid(g_art.unit_portraits[type])) {
        // v1.39: one realistic soldier per card, drawn whole (contain) on a
        // dark plate; the old group cards remain as a fallback.
        const Texture2D& texture = g_art.unit_portraits[type];
        DrawRectangleRec(rect, Color{22, 17, 12, 255});
        const float scale = std::min(rect.width / static_cast<float>(texture.width),
                                     rect.height / static_cast<float>(texture.height));
        const float draw_w = static_cast<float>(texture.width) * scale;
        const float draw_h = static_cast<float>(texture.height) * scale;
        const Rectangle dest{rect.x + (rect.width - draw_w) * 0.5f, rect.y + (rect.height - draw_h) * 0.5f, draw_w, draw_h};
        const Color tint{255, 255, 255, static_cast<unsigned char>(std::clamp(dim, 0.0f, 1.0f) * 255.0f)};
        DrawTexturePro(texture, Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       dest, Vector2{0.0f, 0.0f}, 0.0f, tint);
        if (dim < 1.0f) {
            DrawRectangleRec(rect, Fade(Color{0, 0, 0, 255}, 1.0f - std::clamp(dim, 0.0f, 1.0f)));
        }
        DrawRectangleLinesEx(rect, 1.2f, border);
        return true;
    }
    if (IsTextureValid(g_art.unit_cards[type])) {
        const Texture2D& texture = g_art.unit_cards[type];
        const Color tint{255, 255, 255, static_cast<unsigned char>(std::clamp(dim, 0.0f, 1.0f) * 255.0f)};
        DrawTexturePro(texture,
                       Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       rect, Vector2{0.0f, 0.0f}, 0.0f, tint);
        DrawRectangleLinesEx(rect, 1.2f, border);
        return true;
    }
    const float size = std::min(rect.width, rect.height);
    draw_unit_icon(type, rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f, size);
    if (dim < 1.0f) {
        DrawRectangleRec(rect, Fade(Color{0, 0, 0, 255}, 1.0f - std::clamp(dim, 0.0f, 1.0f)));
    }
    DrawRectangleLinesEx(rect, 1.2f, border);
    return false;
}

bool draw_building_card(int type, Rectangle rect, Color border) {
    if (type < 0) {
        return false;
    }
    if (type < 3 && IsTextureValid(g_art.building_cards[type])) {
        const Texture2D& texture = g_art.building_cards[type];
        DrawTexturePro(texture,
                       Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       rect, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        DrawRectangleLinesEx(rect, 1.2f, border);
        return true;
    }
    static const Color fallback_colors[] = {
        Color{178, 137, 74, 255}, Color{120, 112, 98, 255}, Color{142, 78, 55, 255},
        Color{96, 122, 96, 255}, Color{118, 96, 138, 255}, Color{86, 118, 138, 255},
    };
    DrawRectangleRec(rect, fallback_colors[static_cast<std::size_t>(type) % (sizeof(fallback_colors) / sizeof(fallback_colors[0]))]);
    DrawRectangleLinesEx(rect, 1.2f, border);
    return false;
}

void init_audio() {
    if (g_audio.ready) {
        return;
    }
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        return;
    }
    g_audio.title = LoadMusicStream(asset_file("audio/title_theme.wav").c_str());
    g_audio.campaign = LoadMusicStream(asset_file("audio/campaign_theme.wav").c_str());
    g_audio.battle = LoadMusicStream(asset_file("audio/battle_theme.wav").c_str());
    g_audio.click = LoadSound(asset_file("audio/ui_click.wav").c_str());
    g_audio.horn = LoadSound(asset_file("audio/battle_horn.wav").c_str());
    g_audio.ready = IsMusicValid(g_audio.title) && IsMusicValid(g_audio.campaign) && IsMusicValid(g_audio.battle) &&
                    IsSoundValid(g_audio.click) && IsSoundValid(g_audio.horn);
    if (!g_audio.ready) {
        if (IsMusicValid(g_audio.title)) UnloadMusicStream(g_audio.title);
        if (IsMusicValid(g_audio.campaign)) UnloadMusicStream(g_audio.campaign);
        if (IsMusicValid(g_audio.battle)) UnloadMusicStream(g_audio.battle);
        if (IsSoundValid(g_audio.click)) UnloadSound(g_audio.click);
        if (IsSoundValid(g_audio.horn)) UnloadSound(g_audio.horn);
        CloseAudioDevice();
        return;
    }
    g_audio.title.looping = true;
    g_audio.campaign.looping = true;
    g_audio.battle.looping = true;
    g_audio.muted = false;
    g_audio.current = MusicTrack::None;
}

void close_audio() {
    if (!g_audio.ready) {
        if (IsAudioDeviceReady()) {
            CloseAudioDevice();
        }
        g_audio.ready = false;
        return;
    }
    if (IsMusicValid(g_audio.title)) UnloadMusicStream(g_audio.title);
    if (IsMusicValid(g_audio.campaign)) UnloadMusicStream(g_audio.campaign);
    if (IsMusicValid(g_audio.battle)) UnloadMusicStream(g_audio.battle);
    if (IsSoundValid(g_audio.click)) UnloadSound(g_audio.click);
    if (IsSoundValid(g_audio.horn)) UnloadSound(g_audio.horn);
    CloseAudioDevice();
    g_audio.ready = false;
    g_audio.current = MusicTrack::None;
}

Music* music_for(MusicTrack track) {
    switch (track) {
        case MusicTrack::Title: return &g_audio.title;
        case MusicTrack::Campaign: return &g_audio.campaign;
        case MusicTrack::Battle: return &g_audio.battle;
        case MusicTrack::None: break;
    }
    return nullptr;
}

float music_volume(MusicTrack track) {
    switch (track) {
        case MusicTrack::Title: return 0.60f;
        case MusicTrack::Campaign: return 0.48f;
        case MusicTrack::Battle: return 0.52f;
        case MusicTrack::None: break;
    }
    return 0.0f;
}

void apply_music_volume() {
    Music* music = music_for(g_audio.current);
    if (music != nullptr && g_audio.ready) {
        SetMusicVolume(*music, g_audio.muted ? 0.0f : music_volume(g_audio.current));
    }
}

void play_music(MusicTrack track) {
    if (!g_audio.ready || g_audio.current == track) {
        apply_music_volume();
        return;
    }
    Music* old_music = music_for(g_audio.current);
    if (old_music != nullptr) {
        StopMusicStream(*old_music);
    }
    g_audio.current = track;
    Music* new_music = music_for(track);
    if (new_music != nullptr) {
        PlayMusicStream(*new_music);
    }
    apply_music_volume();
}

void update_audio() {
    if (!g_audio.ready) {
        return;
    }
    Music* music = music_for(g_audio.current);
    if (music != nullptr) {
        UpdateMusicStream(*music);
    }
}

void toggle_mute() {
    if (!g_audio.ready) {
        return;
    }
    g_audio.muted = !g_audio.muted;
    apply_music_volume();
}

void play_click() {
    if (g_audio.ready && !g_audio.muted && IsSoundValid(g_audio.click)) {
        PlaySound(g_audio.click);
    }
}

void play_horn() {
    if (g_audio.ready && !g_audio.muted && IsSoundValid(g_audio.horn)) {
        PlaySound(g_audio.horn);
    }
}

Vector2 measure(Font font, const std::string& text, float size, float spacing = 0.4f) {
    return MeasureTextEx(font, text.c_str(), size, spacing);
}

float fit_text_size(Font font, const std::string& text, float size, float max_width, float spacing = 0.4f,
                    float min_size = 9.0f) {
    if (max_width <= 0.0f) {
        return min_size;
    }
    while (size > min_size && measure(font, text, size, spacing).x > max_width) {
        size -= 0.5f;
    }
    return size;
}

void draw_text(Font font, const std::string& text, Vector2 position, float size, Color color, float spacing = 0.4f) {
    DrawTextEx(font, text.c_str(), position, size, spacing, color);
}

void draw_text_centered(Font font, const std::string& text, float center_x, float y, float size, Color color, float spacing = 0.4f) {
    const Vector2 size_px = measure(font, text, size, spacing);
    draw_text(font, text, Vector2{center_x - size_px.x * 0.5f, y}, size, color, spacing);
}

void draw_panel(Rectangle rect, Color fill, Color border, float roundness = 0.12f) {
    DrawRectangleRounded(rect, roundness, 8, fill);
    DrawRectangleRoundedLinesEx(rect, roundness, 8, 1.0f, border);
}

void draw_text_centered_shadow(Font font, const std::string& text, float center_x, float y, float size, Color color,
                               float spacing = 0.4f, float offset = 2.0f) {
    draw_text_centered(font, text, center_x + offset, y + offset, size, Fade(Color{0, 0, 0, 255}, 0.72f), spacing);
    draw_text_centered(font, text, center_x, y, size, color, spacing);
}

std::uint32_t character_name_hash(const std::string& text) {
    std::uint32_t hash = 2166136261u;
    for (unsigned char c : text) {
        hash ^= static_cast<std::uint32_t>(c);
        hash *= 16777619u;
    }
    return hash;
}

const Texture2D* character_portrait_texture(const Character& member) {
    const int count = member.female ? kFemalePortraitCount : kMalePortraitCount;
    if (count <= 0) {
        return nullptr;
    }
    const int index = static_cast<int>(character_name_hash(member.name) % static_cast<std::uint32_t>(count));
    const Texture2D& texture = member.female ? g_art.portraits_female[index] : g_art.portraits_male[index];
    return IsTextureValid(texture) ? &texture : nullptr;
}

bool draw_character_portrait(const Character& member, Rectangle rect, Color border) {
    const Texture2D* texture = character_portrait_texture(member);
    if (texture != nullptr) {
        const Color tint = member.alive ? WHITE : Color{168, 158, 148, 255};
        DrawTexturePro(*texture,
                       Rectangle{0.0f, 0.0f, static_cast<float>(texture->width), static_cast<float>(texture->height)},
                       rect, Vector2{0.0f, 0.0f}, 0.0f, tint);
    } else {
        DrawRectangleRec(rect, member.alive ? Color{176, 150, 108, 255} : Color{120, 112, 100, 255});
        DrawCircleV(Vector2{rect.x + rect.width * 0.5f, rect.y + rect.height * 0.42f}, rect.width * 0.25f,
                    Color{92, 70, 48, 255});
        draw_text_centered(g_fonts.serif, member.name.substr(0, 1),
                           rect.x + rect.width * 0.5f, rect.y + rect.height * 0.25f, rect.height * 0.38f, kSand);
    }
    DrawRectangleLinesEx(rect, 1.4f, border);
    return texture != nullptr;
}

void draw_wrapped_text(Font font, const std::string& text, Vector2 position, float max_width, float size, Color color,
                       float spacing = 0.2f, float line_gap = 3.0f) {
    std::string line;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t space = text.find(' ', start);
        const std::string word = text.substr(start, space == std::string::npos ? std::string::npos : space - start);
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(font, candidate, size, spacing).x > max_width) {
            draw_text(font, line, position, size, color, spacing);
            position.y += size + line_gap;
            line = word;
        } else {
            line = candidate;
        }
        if (space == std::string::npos) {
            break;
        }
        start = space + 1;
    }
    if (!line.empty()) {
        draw_text(font, line, position, size, color, spacing);
    }
}

void draw_texture_rect(Rectangle rect, Texture2D texture, Color fallback, Color tint = WHITE) {
    if (IsTextureValid(texture)) {
        DrawTexturePro(texture,
                       Rectangle{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       rect, Vector2{0.0f, 0.0f}, 0.0f, tint);
    } else {
        DrawRectangleRec(rect, fallback);
    }
}

void draw_texture_cover(Texture2D texture, int width, int height, Color tint) {
    if (!IsTextureValid(texture)) {
        return;
    }
    const float target_aspect = static_cast<float>(width) / static_cast<float>(height);
    const float image_aspect = static_cast<float>(texture.width) / static_cast<float>(texture.height);
    Rectangle source{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    if (image_aspect > target_aspect) {
        source.width = static_cast<float>(texture.height) * target_aspect;
        source.x = (static_cast<float>(texture.width) - source.width) * 0.5f;
    } else if (image_aspect < target_aspect) {
        source.height = static_cast<float>(texture.width) / target_aspect;
        source.y = (static_cast<float>(texture.height) - source.height) * 0.5f;
    }
    DrawTexturePro(texture, source, Rectangle{0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)},
                   Vector2{0.0f, 0.0f}, 0.0f, tint);
}

void draw_corner_ornaments(Rectangle rect, float size, Color tint) {
    if (!IsTextureValid(g_art.corners[0])) {
        return;
    }
    const Rectangle tl{rect.x, rect.y, size, size};
    const Rectangle tr{rect.x + rect.width - size, rect.y, size, size};
    const Rectangle bl{rect.x, rect.y + rect.height - size, size, size};
    const Rectangle br{rect.x + rect.width - size, rect.y + rect.height - size, size, size};
    const Rectangle source{0.0f, 0.0f, 128.0f, 128.0f};
    DrawTexturePro(g_art.corners[0], source, tl, Vector2{0.0f, 0.0f}, 0.0f, tint);
    DrawTexturePro(g_art.corners[1], source, tr, Vector2{0.0f, 0.0f}, 0.0f, tint);
    DrawTexturePro(g_art.corners[2], source, bl, Vector2{0.0f, 0.0f}, 0.0f, tint);
    DrawTexturePro(g_art.corners[3], source, br, Vector2{0.0f, 0.0f}, 0.0f, tint);
}

void draw_wood_panel(Rectangle rect, Color border = kOldGold, bool ornaments = false, float ornament_size = 44.0f,
                     float darken = 0.18f) {
    draw_texture_rect(rect, g_art.wood, Color{24, 18, 13, 248});
    if (darken > 0.0f) {
        DrawRectangleRec(rect, Fade(Color{0, 0, 0, 255}, darken));
    }
    DrawRectangleLinesEx(rect, 2.0f, border);
    DrawRectangleLinesEx(Rectangle{rect.x + 5.0f, rect.y + 5.0f, rect.width - 10.0f, rect.height - 10.0f}, 1.0f,
                         Fade(border, 0.55f));
    if (ornaments) {
        draw_corner_ornaments(rect, ornament_size, WHITE);
    }
}

void draw_parchment_panel(Rectangle rect, Color border = kSepiaGold) {
    draw_texture_rect(rect, g_art.parchment, kVellum, Color{255, 250, 236, 255});
    DrawRectangleLinesEx(rect, 2.0f, border);
    DrawRectangleLinesEx(Rectangle{rect.x + 5.0f, rect.y + 5.0f, rect.width - 10.0f, rect.height - 10.0f}, 1.0f,
                         Fade(border, 0.65f));
    // A faint inner shadow gives the vellum a mounted, framed feel.
    DrawRectangleLinesEx(Rectangle{rect.x + 7.0f, rect.y + 7.0f, rect.width - 14.0f, rect.height - 14.0f}, 2.0f,
                         Fade(Color{92, 63, 33, 255}, 0.12f));
}

void draw_ornamental_divider(float center_x, float y, float width) {
    if (!IsTextureValid(g_art.divider)) {
        return;
    }
    const float height = 16.0f;
    DrawTexturePro(g_art.divider, Rectangle{0.0f, 0.0f, static_cast<float>(g_art.divider.width),
                                           static_cast<float>(g_art.divider.height)},
                   Rectangle{center_x - width * 0.5f, y, width, height}, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

void draw_wood_bar(int width, int height) {
    const Rectangle rect{0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)};
    draw_texture_rect(rect, g_art.wood, Color{13, 10, 8, 245}, Color{255, 246, 232, 255});
    DrawRectangle(0, 0, width, height, Fade(Color{5, 8, 9, 255}, 0.20f));
    DrawRectangle(0, 0, width, 2, Color{7, 9, 8, 255});
    DrawRectangle(0, height - 3, width, 2, kOldGold);
    DrawRectangle(0, height - 1, width, 1, Fade(kAmberBright, 0.65f));
}

void draw_title_backdrop(int width, int height) {
    if (IsTextureValid(g_art.title_background)) {
        draw_texture_cover(g_art.title_background, width, height, Color{255, 244, 228, 255});
        // Keep the painting visible but quiet behind cards and text.
        DrawRectangle(0, 0, width, height, Color{6, 9, 10, 118});
        DrawRectangleGradientV(0, 0, width, static_cast<int>(height * 0.34f), Color{5, 8, 9, 190}, Color{5, 8, 9, 0});
        DrawRectangleGradientV(0, static_cast<int>(height * 0.66f), width, static_cast<int>(height * 0.34f),
                               Color{5, 8, 9, 0}, Color{5, 8, 9, 205});
    } else {
        DrawRectangleGradientV(0, 0, width, height, Color{7, 13, 15, 255}, Color{31, 36, 29, 255});
        DrawRectangle(0, 0, width, 4, kAmber);
        DrawRectangleGradientV(0, 0, width, 150, Fade(kAmber, 0.06f), Fade(kInk, 0.0f));
    }
}

bool point_in(Rectangle rect, Vector2 point) {
    return CheckCollisionPointRec(point, rect);
}

std::string join_names(const std::vector<std::string>& names, const std::string& separator) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i != 0) {
            out += separator;
        }
        out += names[i];
    }
    return out;
}

float vertex_height(const World& world, int ix, int iz) {
    // Includes the carved river channel so the terrain mesh and the gameplay
    // height agree.
    return terrain_height_at(world, static_cast<float>(ix) - world.map_w * 0.5f,
                             static_cast<float>(iz) - world.map_h * 0.5f);
}

Color terrain_color(const World& world, int cx, int cz) {
    const int province_id = world.province[static_cast<std::size_t>(cz * world.map_w + cx)];
    const float e = (world.elevation_at_vertex(cx, cz) + world.elevation_at_vertex(cx + 1, cz) +
                     world.elevation_at_vertex(cx, cz + 1) + world.elevation_at_vertex(cx + 1, cz + 1)) * 0.25f;
    if (province_id < 0 || e <= kSeaLevel + 0.01f) {
        const float depth = std::clamp((kSeaLevel - e) * 4.5f, 0.0f, 1.0f);
        return mix_color(Color{44, 79, 77, 255}, Color{15, 38, 46, 255}, depth);
    }

    const float h = (e - kSeaLevel) * kHeightScale;
    Color base;
    if (h < 0.35f) {
        base = Color{156, 139, 96, 255};
    } else if (h < 2.1f) {
        base = mix_color(Color{151, 135, 92, 255}, Color{82, 103, 57, 255}, std::clamp((h - 0.35f) / 1.75f, 0.0f, 1.0f));
    } else if (h < 4.9f) {
        base = mix_color(Color{82, 103, 57, 255}, Color{123, 105, 67, 255}, std::clamp((h - 2.1f) / 2.8f, 0.0f, 1.0f));
    } else if (h < 7.4f) {
        base = mix_color(Color{123, 105, 67, 255}, Color{126, 115, 101, 255}, std::clamp((h - 4.9f) / 2.5f, 0.0f, 1.0f));
    } else {
        base = mix_color(Color{126, 115, 101, 255}, Color{155, 147, 132, 255}, std::clamp((h - 7.4f) / 2.5f, 0.0f, 1.0f));
    }

    // v1.41: natural terrain, not a faction paint wash. v1.42: river channels
    // are baked into the terrain colour: a darker bank blending into blue
    // water at the centre, with the mesh itself carved to match.
    Color color = base;
    const float river = river_depth_at(world, static_cast<float>(cx) + 0.5f - world.map_w * 0.5f,
                                       static_cast<float>(cz) + 0.5f - world.map_h * 0.5f);
    if (river > 0.01f) {
        const auto smooth = [](float edge0, float edge1, float value) {
            const float t = std::clamp((value - edge0) / (edge1 - edge0), 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        };
        const Color bank = mix_color(shade(base, 0.86f), Color{88, 80, 58, 255}, 0.25f);
        const Color water = mix_color(Color{38, 84, 102, 255}, Color{82, 142, 160, 255}, std::clamp((river - 0.28f) / 0.72f, 0.0f, 1.0f));
        color = mix_color(color, bank, smooth(0.01f, 0.28f, river));
        color = mix_color(color, water, smooth(0.24f, 0.62f, river));
    }
    const float variation = 0.94f + 0.06f * std::sin(static_cast<float>(cx) * 0.37f + static_cast<float>(cz) * 0.61f);
    color = shade(color, variation);
    return color;
}

Model build_terrain(const World& world, Shader shader) {
    const std::size_t triangle_count = static_cast<std::size_t>(world.map_w) * world.map_h * 2;
    const std::size_t vertex_count = triangle_count * 3;

    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<unsigned char> colors;
    vertices.reserve(vertex_count * 3);
    normals.reserve(vertex_count * 3);
    colors.reserve(vertex_count * 4);

    auto normal_at = [&](int ix, int iz) -> Vector3 {
        const float left = vertex_height(world, ix - 1, iz);
        const float right = vertex_height(world, ix + 1, iz);
        const float up = vertex_height(world, ix, iz - 1);
        const float down = vertex_height(world, ix, iz + 1);
        Vector3 n = Vector3Normalize(Vector3{-(right - left) * 0.5f, 1.0f, -(down - up) * 0.5f});
        return n;
    };

    auto push_vertex = [&](int ix, int iz, Color color) {
        const float x = static_cast<float>(ix) - world.map_w * 0.5f;
        const float z = static_cast<float>(iz) - world.map_h * 0.5f;
        const Vector3 n = normal_at(ix, iz);
        vertices.push_back(x);
        vertices.push_back(vertex_height(world, ix, iz));
        vertices.push_back(z);
        normals.push_back(n.x);
        normals.push_back(n.y);
        normals.push_back(n.z);
        colors.push_back(color.r);
        colors.push_back(color.g);
        colors.push_back(color.b);
        colors.push_back(255);
    };

    for (int cz = 0; cz < world.map_h; ++cz) {
        for (int cx = 0; cx < world.map_w; ++cx) {
            const Color color = terrain_color(world, cx, cz);
            // Two triangles per cell, each vertex duplicated so each cell keeps
            // its own political colour while the height field stays continuous.
            push_vertex(cx, cz, color);
            push_vertex(cx, cz + 1, color);
            push_vertex(cx + 1, cz, color);

            push_vertex(cx + 1, cz, color);
            push_vertex(cx, cz + 1, color);
            push_vertex(cx + 1, cz + 1, color);
        }
    }

    Mesh mesh = {};
    mesh.vertexCount = static_cast<int>(vertices.size() / 3);
    mesh.triangleCount = static_cast<int>(triangle_count);
    mesh.vertices = static_cast<float*>(MemAlloc(vertices.size() * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(normals.size() * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(colors.size() * sizeof(unsigned char)));
    std::memcpy(mesh.vertices, vertices.data(), vertices.size() * sizeof(float));
    std::memcpy(mesh.normals, normals.data(), normals.size() * sizeof(float));
    std::memcpy(mesh.colors, colors.data(), colors.size() * sizeof(unsigned char));
    UploadMesh(&mesh, false);

    Model model = LoadModelFromMesh(mesh);
    model.materials[0].shader = shader;
    return model;
}

// The map mesh stores one political colour per cell in its vertex-colour
// buffer. Ownership changes after a battle, an AI turn, a load or a new
// campaign; compare the owner list and refresh only that buffer when it has
// changed, so captured provinces visibly take the new power's colour. This is
// cheaper than rebuilding the whole terrain model and keeps the shader alive.
void sync_terrain_ownership(const World& world) {
    std::vector<int> owners;
    owners.reserve(world.provinces.size());
    for (const Province& province : world.provinces) {
        owners.push_back(province.owner);
    }
    if (owners == g_terrain_owners) {
        return;
    }
    g_terrain_owners = std::move(owners);
    if (g_scene.terrain.meshCount <= 0 || g_scene.terrain.meshes == nullptr) {
        return;
    }
    Mesh& mesh = g_scene.terrain.meshes[0];
    const int expected = world.map_w * world.map_h * 6;
    if (mesh.vertexCount != expected || mesh.colors == nullptr) {
        return;
    }
    std::size_t vertex = 0;
    for (int cz = 0; cz < world.map_h; ++cz) {
        for (int cx = 0; cx < world.map_w; ++cx) {
            const Color color = terrain_color(world, cx, cz);
            for (int corner = 0; corner < 6; ++corner) {
                mesh.colors[vertex * 4 + 0] = color.r;
                mesh.colors[vertex * 4 + 1] = color.g;
                mesh.colors[vertex * 4 + 2] = color.b;
                mesh.colors[vertex * 4 + 3] = 255;
                ++vertex;
            }
        }
    }
    UpdateMeshBuffer(mesh, 3, mesh.colors, mesh.vertexCount * 4, 0);
}

const char* kTerrainVertexShader = R"GLSL(
#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 fragNormal;
out vec3 fragWorld;
out vec4 fragColor;
void main()
{
    vec4 world = matModel * vec4(vertexPosition, 1.0);
    fragWorld = world.xyz;
    fragNormal = mat3(matNormal) * vertexNormal;
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kTerrainFragmentShader = R"GLSL(
#version 330
in vec3 fragNormal;
in vec3 fragWorld;
in vec4 fragColor;
uniform vec3 lightDir;
uniform vec3 cameraPos;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform sampler2D fogMask;
uniform vec2 fogMapSize;
uniform float fogEnabled;
out vec4 finalColor;
void main()
{
    vec3 n = normalize(fragNormal);
    float diffuse = max(dot(n, normalize(lightDir)), 0.0);
    vec3 base = fragColor.rgb;
    vec3 lit = base * (0.62 + 0.56 * diffuse);
    float distance = length(fragWorld - cameraPos);
    float fog = clamp((distance - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    vec3 color = mix(lit, fogColor, fog * 0.68);
    if (fogEnabled > 0.5) {
        vec2 uv = clamp((fragWorld.xz + fogMapSize * 0.5) / fogMapSize, 0.0, 1.0);
        float visible = texture(fogMask, uv).r;
        // The terrain stays visible through the shroud: unseen land is dark and
        // desaturated, remembered land is lightly dimmed, live land is normal.
        float luma = dot(color, vec3(0.299, 0.587, 0.114));
        vec3 unseen = mix(color, vec3(luma) * vec3(0.68, 0.75, 0.78), 0.62) * 0.72;
        vec3 remembered = mix(color, vec3(luma) * vec3(0.82, 0.87, 0.88), 0.18) * 0.88;
        vec3 fogged = visible < 0.25 ? unseen : (visible < 0.75 ? remembered : color);
        color = fogged;
    }
    finalColor = vec4(color, 1.0);
}
)GLSL";

const char* kWaterVertexShader = R"GLSL(
#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
uniform mat4 mvp;
uniform mat4 matModel;
out vec3 fragWorld;
void main()
{
    vec4 world = matModel * vec4(vertexPosition, 1.0);
    fragWorld = world.xyz;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kWaterFragmentShader = R"GLSL(
#version 330
in vec3 fragWorld;
uniform vec3 cameraPos;
uniform vec3 lightDir;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform float time;
uniform vec3 deepColor;
uniform vec3 shallowColor;
uniform vec3 skyColor;
out vec4 finalColor;
void main()
{
    vec2 p = fragWorld.xz;
    float a = sin(p.x * 0.17 + p.y * 0.11 + time * 0.55);
    float b = sin(p.y * 0.23 - p.x * 0.05 - time * 0.40);
    float c = sin((p.x + p.y) * 0.08 + time * 0.30);
    float shimmer = smoothstep(0.45, 1.0, 0.5 + 0.5 * (a * 0.45 + b * 0.35 + c * 0.20));
    vec3 base = mix(deepColor, shallowColor, 0.42 + 0.30 * shimmer);
    float view = clamp(normalize(cameraPos - fragWorld).y, 0.0, 1.0);
    float fresnel = pow(1.0 - view, 3.0);
    vec3 color = mix(base, skyColor, fresnel * 0.45 + shimmer * 0.07);
    float distance = length(fragWorld - cameraPos);
    float fog = clamp((distance - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    color = mix(color, fogColor, fog * 0.68);
    finalColor = vec4(color, 0.88);
}
)GLSL";

const char* kSkyFragmentShader = R"GLSL(
#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform vec3 camForward;
uniform vec3 camRight;
uniform vec3 camUp;
uniform float tanHalfFov;
uniform float aspect;
uniform vec3 sunDir;

void main()
{
    // v1.42: a real sky dome rendered in screen space. The ray direction comes
    // from the campaign camera, so the sun sits at its world direction and
    // leaves the screen when the camera turns away; there is no fixed HUD sun.
    vec2 ndc = vec2(fragTexCoord.x * 2.0 - 1.0, 1.0 - fragTexCoord.y * 2.0);
    vec3 dir = normalize(camForward + camRight * ndc.x * aspect * tanHalfFov + camUp * ndc.y * tanHalfFov);
    vec3 zenith = vec3(0.045, 0.075, 0.090);
    vec3 horizon = vec3(0.36, 0.39, 0.31);
    vec3 low = vec3(0.075, 0.115, 0.125);
    float up = clamp(dir.y, -1.0, 1.0);
    vec3 sky = mix(horizon, zenith, pow(clamp(up, 0.0, 1.0), 0.52));
    if (up < 0.0) {
        sky = mix(horizon, low, clamp(-up * 5.0, 0.0, 1.0));
    }
    float sunDot = max(dot(dir, normalize(sunDir)), 0.0);
    vec3 sunColor = vec3(1.0, 0.86, 0.61);
    float glow = pow(sunDot, 8.0) * 0.30 + pow(sunDot, 48.0) * 0.42;
    float disc = smoothstep(0.9992, 0.99975, sunDot);
    sky += sunColor * (glow + disc * 1.7);
    finalColor = vec4(sky, 1.0);
}
)GLSL";

void setup_shaders() {
    g_scene.terrain_shader = LoadShaderFromMemory(kTerrainVertexShader, kTerrainFragmentShader);
    g_scene.water_shader = LoadShaderFromMemory(kWaterVertexShader, kWaterFragmentShader);
    g_scene.sky_shader = LoadShaderFromMemory(nullptr, kSkyFragmentShader);
    g_scene.loc_sky_forward = GetShaderLocation(g_scene.sky_shader, "camForward");
    g_scene.loc_sky_right = GetShaderLocation(g_scene.sky_shader, "camRight");
    g_scene.loc_sky_up = GetShaderLocation(g_scene.sky_shader, "camUp");
    g_scene.loc_sky_tan_half = GetShaderLocation(g_scene.sky_shader, "tanHalfFov");
    g_scene.loc_sky_aspect = GetShaderLocation(g_scene.sky_shader, "aspect");
    g_scene.loc_sky_sun = GetShaderLocation(g_scene.sky_shader, "sunDir");

    g_scene.loc_light = GetShaderLocation(g_scene.terrain_shader, "lightDir");
    g_scene.loc_camera = GetShaderLocation(g_scene.terrain_shader, "cameraPos");
    g_scene.loc_fog_color = GetShaderLocation(g_scene.terrain_shader, "fogColor");
    g_scene.loc_fog_start = GetShaderLocation(g_scene.terrain_shader, "fogStart");
    g_scene.loc_fog_end = GetShaderLocation(g_scene.terrain_shader, "fogEnd");
    g_scene.loc_fog_mask = GetShaderLocation(g_scene.terrain_shader, "fogMask");
    g_scene.loc_fog_map_size = GetShaderLocation(g_scene.terrain_shader, "fogMapSize");
    g_scene.loc_fog_enabled = GetShaderLocation(g_scene.terrain_shader, "fogEnabled");

    g_scene.loc_time = GetShaderLocation(g_scene.water_shader, "time");
    g_scene.loc_deep = GetShaderLocation(g_scene.water_shader, "deepColor");
    g_scene.loc_shallow = GetShaderLocation(g_scene.water_shader, "shallowColor");
    g_scene.loc_sky = GetShaderLocation(g_scene.water_shader, "skyColor");
}

void set_vec3(Shader shader, int location, Vector3 value) {
    if (location >= 0) {
        SetShaderValue(shader, location, &value, SHADER_UNIFORM_VEC3);
    }
}

void set_float(Shader shader, int location, float value) {
    if (location >= 0) {
        SetShaderValue(shader, location, &value, SHADER_UNIFORM_FLOAT);
    }
}

void draw_sky(const CameraRig& rig, int width, int height) {
    if (!IsShaderValid(g_scene.sky_shader)) {
        DrawRectangleGradientV(0, 0, width, height, Color{17, 29, 34, 255}, Color{83, 92, 77, 255});
        return;
    }
    const Vector3 forward = Vector3Normalize(Vector3Subtract(rig.camera.target, rig.camera.position));
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, Vector3{0.0f, 1.0f, 0.0f}));
    const Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));
    const Vector3 sun = sun_direction();
    const float tan_half = std::tan(rig.camera.fovy * DEG2RAD * 0.5f);
    const float aspect = static_cast<float>(width) / static_cast<float>(std::max(1, height));
    SetShaderValue(g_scene.sky_shader, g_scene.loc_sky_forward, &forward, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_scene.sky_shader, g_scene.loc_sky_right, &right, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_scene.sky_shader, g_scene.loc_sky_up, &up, SHADER_UNIFORM_VEC3);
    SetShaderValue(g_scene.sky_shader, g_scene.loc_sky_tan_half, &tan_half, SHADER_UNIFORM_FLOAT);
    SetShaderValue(g_scene.sky_shader, g_scene.loc_sky_aspect, &aspect, SHADER_UNIFORM_FLOAT);
    SetShaderValue(g_scene.sky_shader, g_scene.loc_sky_sun, &sun, SHADER_UNIFORM_VEC3);
    BeginShaderMode(g_scene.sky_shader);
    DrawRectangle(0, 0, width, height, WHITE);
    EndShaderMode();
}

void update_shader_common(const CameraRig& rig, const Color& fog, bool fog_of_war, int map_width, int map_height) {
    const Vector3 light = sun_direction();
    const Vector3 fog_color = {static_cast<float>(fog.r) / 255.0f, static_cast<float>(fog.g) / 255.0f, static_cast<float>(fog.b) / 255.0f};
    const float fog_start = 105.0f;
    const float fog_end = 305.0f;
    const Vector3 camera_pos = rig.camera.position;

    set_vec3(g_scene.terrain_shader, g_scene.loc_light, light);
    set_vec3(g_scene.terrain_shader, g_scene.loc_camera, camera_pos);
    set_vec3(g_scene.terrain_shader, g_scene.loc_fog_color, fog_color);
    set_float(g_scene.terrain_shader, g_scene.loc_fog_start, fog_start);
    set_float(g_scene.terrain_shader, g_scene.loc_fog_end, fog_end);
    set_float(g_scene.terrain_shader, g_scene.loc_fog_enabled, fog_of_war ? 1.0f : 0.0f);
    if (g_scene.loc_fog_map_size >= 0) {
        const float map_size[2] = {static_cast<float>(map_width), static_cast<float>(map_height)};
        SetShaderValue(g_scene.terrain_shader, g_scene.loc_fog_map_size, map_size, SHADER_UNIFORM_VEC2);
    }

    // The water shader reuses the same location ids for its shared uniforms.
    set_vec3(g_scene.water_shader, GetShaderLocation(g_scene.water_shader, "lightDir"), light);
    set_vec3(g_scene.water_shader, GetShaderLocation(g_scene.water_shader, "cameraPos"), camera_pos);
    set_vec3(g_scene.water_shader, GetShaderLocation(g_scene.water_shader, "fogColor"), fog_color);
    set_float(g_scene.water_shader, GetShaderLocation(g_scene.water_shader, "fogStart"), fog_start);
    set_float(g_scene.water_shader, GetShaderLocation(g_scene.water_shader, "fogEnd"), fog_end);
    set_vec3(g_scene.water_shader, g_scene.loc_deep, Vector3{0.055f, 0.19f, 0.22f});
    set_vec3(g_scene.water_shader, g_scene.loc_shallow, Vector3{0.20f, 0.40f, 0.37f});
    set_vec3(g_scene.water_shader, g_scene.loc_sky, Vector3{0.31f, 0.35f, 0.30f});

    const float time = static_cast<float>(GetTime());
    set_float(g_scene.water_shader, g_scene.loc_time, time);
}


// v1.35: build/refresh the terrain visibility mask only when the player's
// vision state key changes. The key is cheap (owners + own living armies);
// the 160x160 tile mask and texture are rebuilt only on a change.
void update_fog_mask(World& world) {
    const unsigned long long hash = fog_visibility_state_key(world, world.player_faction);
    if (hash == g_scene.fog_hash && IsTextureValid(g_scene.fog_mask)) {
        return;
    }
    // Live vision may add new cells to remembered geography before the mask
    // is built (the state key changes whenever live vision changes).
    refresh_explored(world);
    const std::vector<unsigned char> mask = fog_overlay_mask(world, world.player_faction);
    Image image = GenImageColor(world.map_w, world.map_h, Color{255, 255, 255, 255});
    for (int z = 0; z < world.map_h; ++z) {
        for (int x = 0; x < world.map_w; ++x) {
            const unsigned char state = mask[static_cast<std::size_t>(z * world.map_w + x)];
            if (state == 0) {
                ImageDrawPixel(&image, x, z, Color{0, 0, 0, 255});
            } else if (state == 1) {
                ImageDrawPixel(&image, x, z, Color{130, 130, 130, 255});
            }
        }
    }
    // Keep the old texture until the new one has loaded, so a failed load
    // falls back cleanly (fog_active false) instead of sampling an unbound
    // texture.
    Texture2D next = LoadTextureFromImage(image);
    UnloadImage(image);
    if (!IsTextureValid(next)) {
        g_scene.fog_hash = 0;
        return;
    }
    if (IsTextureValid(g_scene.fog_mask)) {
        UnloadTexture(g_scene.fog_mask);
    }
    g_scene.fog_mask = next;
    SetTextureFilter(g_scene.fog_mask, TEXTURE_FILTER_POINT);
    g_scene.fog_hash = hash;
}

void update_camera(CameraRig& rig) {
    rig.pitch = std::clamp(rig.pitch, kMinCameraPitch, kMaxCameraPitch);
    rig.distance = std::clamp(rig.distance, rig.min_distance, rig.max_distance);
    rig.target.x = std::clamp(rig.target.x, -rig.max_target_x, rig.max_target_x);
    rig.target.z = std::clamp(rig.target.z, -rig.max_target_z, rig.max_target_z);

    const float horizontal = std::cos(rig.pitch) * rig.distance;
    rig.camera.position = Vector3{
        rig.target.x + std::sin(rig.yaw) * horizontal,
        rig.target.y + std::sin(rig.pitch) * rig.distance,
        rig.target.z + std::cos(rig.yaw) * horizontal,
    };
    rig.camera.target = rig.target;
    rig.camera.up = Vector3{0.0f, 1.0f, 0.0f};
    rig.camera.fovy = 38.0f;
    rig.camera.projection = CAMERA_PERSPECTIVE;
}

void pan_camera(CameraRig& rig, float dt) {
    Vector3 forward = Vector3{rig.target.x - rig.camera.position.x, 0.0f, rig.target.z - rig.camera.position.z};
    if (Vector3Length(forward) < 0.001f) {
        return;
    }
    forward = Vector3Normalize(forward);
    // Screen-right for a camera looking along `forward`: with forward = (0,0,-1)
    // this is (1,0,0), so D/Right pans the view right and A/Left pans left.
    const Vector3 right = Vector3Normalize(Vector3{-forward.z, 0.0f, forward.x});
    const float speed = rig.pan_speed * dt;

    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
        rig.target.x += forward.x * speed;
        rig.target.z += forward.z * speed;
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
        rig.target.x -= forward.x * speed;
        rig.target.z -= forward.z * speed;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        rig.target.x += right.x * speed;
        rig.target.z += right.z * speed;
    }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        rig.target.x -= right.x * speed;
        rig.target.z -= right.z * speed;
    }
}


void configure_camera_for_map(CameraRig& rig, const World& world) {
    const float map_w = static_cast<float>(std::max(1, world.map_w));
    const float map_h = static_cast<float>(std::max(1, world.map_h));
    const float largest = std::max(map_w, map_h);
    rig.min_distance = std::max(58.0f, largest * 0.3625f);
    rig.max_distance = std::max(150.0f, largest * 1.53125f);
    rig.max_target_x = std::max(2.0f, map_w * 0.4625f);
    rig.max_target_z = std::max(2.0f, map_h * 0.3375f);
    rig.pan_speed = std::max(8.0f, largest * 0.1875f);
    rig.distance = std::clamp(std::max(58.0f, largest * 1.025f), rig.min_distance, rig.max_distance);
    rig.target = Vector3{0.0f, 1.7f, 0.0f};
}

bool pick_tile(const World& world, const CameraRig& rig, Vector2 mouse, int& tile_x, int& tile_z, int& province,
               bool& hit_hidden) {
    hit_hidden = false;
    const Ray ray = GetScreenToWorldRay(mouse, rig.camera);
    for (float distance = 0.0f; distance < std::max(120.0f, rig.max_distance * 2.6f); distance += 0.35f) {
        const Vector3 point = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
        if (point.y <= terrain_height_at(world, point.x, point.z) + 0.25f) {
            if (point.x < -world.map_w * 0.5f || point.x > world.map_w * 0.5f || point.z < -world.map_h * 0.5f || point.z > world.map_h * 0.5f) {
                return false;
            }
            tile_x = std::clamp(static_cast<int>(std::floor(point.x + world.map_w * 0.5f)), 0, world.map_w - 1);
            tile_z = std::clamp(static_cast<int>(std::floor(point.z + world.map_h * 0.5f)), 0, world.map_h - 1);
            province = province_at_tile(world, tile_x, tile_z);
            if (province < 0) {
                return false;
            }
            if (!tile_visible_to_faction(world, world.player_faction, tile_x, tile_z)) {
                hit_hidden = true;  // land, but unseen: the caller must not treat this as a miss
                return false;
            }
            return true;
        }
        if (point.y < -18.0f) {
            break;
        }
    }
    return false;
}

void draw_border_segment(const World& world, float x0, float z0, float x1, float z1, int province_a, int province_b, bool highlight, int selected) {
    const bool touches_selected = selected >= 0 && (province_a == selected || province_b == selected);
    if (!highlight && touches_selected) {
        return;
    }
    if (highlight && !touches_selected) {
        return;
    }
    if (highlight) {
        const float lift = 0.35f;
        DrawCylinderEx(Vector3{x0, terrain_height_at(world, x0, z0) + lift, z0},
                       Vector3{x1, terrain_height_at(world, x1, z1) + lift, z1}, 0.09f, 0.09f, 4, kAmberBright);
        return;
    }
    const int owner_a = world.provinces[static_cast<std::size_t>(province_a)].owner;
    const int owner_b = world.provinces[static_cast<std::size_t>(province_b)].owner;
    const float dx = x1 - x0;
    const float dz = z1 - z0;
    const float length = std::sqrt(dx * dx + dz * dz);
    if (length < 0.0001f) {
        return;
    }
    const float perp_x = -dz / length;
    const float perp_z = dx / length;
    auto line = [&](float side, Color color, float radius) {
        const float sx0 = x0 + perp_x * side;
        const float sz0 = z0 + perp_z * side;
        const float sx1 = x1 + perp_x * side;
        const float sz1 = z1 + perp_z * side;
        DrawCylinderEx(Vector3{sx0, terrain_height_at(world, sx0, sz0) + 0.16f, sz0},
                       Vector3{sx1, terrain_height_at(world, sx1, sz1) + 0.16f, sz1}, radius, radius, 4, color);
    };
    if (owner_a == owner_b) {
        line(0.0f, Color{38, 40, 34, 255}, 0.055f);
    } else {
        const Color colour_a = to_color(world.factions[static_cast<std::size_t>(owner_a)].color);
        const Color colour_b = to_color(world.factions[static_cast<std::size_t>(owner_b)].color);
        // Two adjacent strokes, one for each faction, on their own side of the
        // boundary. Internal provincial borders stay a thin neutral line.
        line(-0.13f, colour_a, 0.10f);
        line(0.13f, colour_b, 0.10f);
        line(0.0f, Color{28, 30, 26, 255}, 0.04f);
    }
}

float map_marker_scale(const World& world);

void draw_borders(const World& world, int selected) {
    // One pass for ordinary borders and one for the currently selected
    // province, so its outline can be warm and thick without touching every
    // other boundary.
    for (int pass = 0; pass < 2; ++pass) {
        const bool highlight = pass == 1;
        for (int cz = 0; cz < world.map_h; ++cz) {
            for (int cx = 0; cx < world.map_w; ++cx) {
                const int here = world.province[static_cast<std::size_t>(cz * world.map_w + cx)];
                if (here < 0) {
                    continue;
                }
                if (cx + 1 < world.map_w) {
                    const int other = world.province[static_cast<std::size_t>(cz * world.map_w + cx + 1)];
                    if (other >= 0 && other != here) {
                        const float x = static_cast<float>(cx + 1) - world.map_w * 0.5f;
                        draw_border_segment(world, x, static_cast<float>(cz) - world.map_h * 0.5f,
                                            x, static_cast<float>(cz + 1) - world.map_h * 0.5f, here, other, highlight, selected);
                    }
                }
                if (cz + 1 < world.map_h) {
                    const int other = world.province[static_cast<std::size_t>((cz + 1) * world.map_w + cx)];
                    if (other >= 0 && other != here) {
                        const float z = static_cast<float>(cz + 1) - world.map_h * 0.5f;
                        draw_border_segment(world, static_cast<float>(cx) - world.map_w * 0.5f, z,
                                            static_cast<float>(cx + 1) - world.map_w * 0.5f, z, here, other, highlight, selected);
                    }
                }
            }
        }
    }
}

float map_marker_scale(const World& world) {
    return std::clamp(std::max(world.map_w, world.map_h) / 160.0f, 0.35f, 2.5f);
}

// Soft projected ground shadow for a town or army: several overlapping flat
// discs stepping away from the sun, all hugging the terrain (angle in degrees).
void draw_ground_shadow(const World& world, float x, float z, float radius, float length) {
    const Vector3 sun = sun_direction();
    float dx = -sun.x;
    float dz = -sun.z;
    const float length_xz = std::sqrt(dx * dx + dz * dz);
    if (length_xz < 0.0001f) {
        return;
    }
    dx /= length_xz;
    dz /= length_xz;
    for (int i = 0; i < 4; ++i) {
        const float t = static_cast<float>(i) / 3.0f;
        const float cx = x + dx * length * t;
        const float cz = z + dz * length * t;
        const float r = radius * (1.0f - 0.16f * t);
        const float y = terrain_height_at(world, cx, cz) + 0.045f;
        const unsigned char alpha = static_cast<unsigned char>(96 - i * 17);
        DrawCircle3D(Vector3{cx, y, cz}, r, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, Color{8, 14, 13, alpha});
    }
}

void draw_town(const World& world, const Province& province, Color faction) {
    const float base_y = terrain_height_at(world, province.seed.x, province.seed.z);
    const float s = (province.capital ? 1.20f : 0.92f) * map_marker_scale(world);
    const Vector3 base{province.seed.x, base_y, province.seed.z};
    const Color stone{146, 135, 111, 255};
    const Color stone_dark{102, 96, 83, 255};
    const Color roof = shade(faction, 0.72f);
    const Color roof_dark = shade(faction, 0.50f);

    // Low stone drum: the town sitting on the landscape.
    DrawCylinderEx(base + Vector3{0.0f, 0.04f, 0.0f}, base + Vector3{0.0f, 0.55f * s, 0.0f}, 3.25f * s, 2.95f * s, 12, stone_dark);
    DrawCylinderEx(base + Vector3{0.0f, 0.55f * s, 0.0f}, base + Vector3{0.0f, 1.35f * s, 0.0f}, 2.95f * s, 2.55f * s, 12, stone);

    // Inner keep and its roof.
    DrawCube(Vector3{base.x, base.y + 2.7f * s, base.z}, 1.9f * s, 2.4f * s, 1.9f * s, stone);
    DrawCylinderEx(base + Vector3{0.0f, 3.9f * s, 0.0f}, base + Vector3{0.0f, 5.4f * s, 0.0f}, 1.55f * s, 0.05f, 4, roof_dark);

    // Gatehouse towers.
    for (int i = 0; i < 2; ++i) {
        const float direction = i == 0 ? -1.0f : 1.0f;
        const Vector3 tower{base.x + direction * 2.35f * s, base.y + 0.9f * s, base.z + 1.65f * s};
        DrawCylinderEx(tower, Vector3{tower.x, tower.y + 2.7f * s, tower.z}, 0.62f * s, 0.56f * s, 8, stone_dark);
        DrawCylinderEx(Vector3{tower.x, tower.y + 2.7f * s, tower.z}, Vector3{tower.x, tower.y + 4.0f * s, tower.z}, 0.85f * s, 0.02f, 4, roof);
    }

    // Banner pole and flag.
    const Vector3 pole_base{base.x + 2.55f * s, base.y + 0.4f, base.z - 1.2f * s};
    const float pole_top = pole_base.y + 6.1f * s;
    DrawCylinderEx(pole_base, Vector3{pole_base.x, pole_top, pole_base.z}, 0.065f, 0.05f, 5, Color{43, 38, 31, 255});
    DrawCube(Vector3{pole_base.x + 0.75f * s, pole_top - 0.55f * s, pole_base.z}, 1.35f * s, 0.76f * s, 0.055f, faction);
    DrawCube(Vector3{pole_base.x + 0.75f * s, pole_top - 0.55f * s, pole_base.z}, 0.55f * s, 0.22f * s, 0.07f, kAmberBright);

    if (province.capital) {
        DrawCylinderEx(base + Vector3{0.0f, 5.4f * s + 0.18f, 0.0f}, base + Vector3{0.0f, 6.35f * s + 0.18f, 0.0f}, 0.10f, 0.02f, 4, kAmberBright);
        DrawCircle3D(Vector3{base.x, base.y + 0.22f, base.z}, 4.35f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, kAmber);
    }
}

void draw_army(const World& world, const Army& army, bool selected, const CameraRig& rig) {
    const Color color = to_color(world.factions[static_cast<std::size_t>(army.faction)].color);
    const float base_y = terrain_height_at(world, army.pos.x, army.pos.z);
    const Vector3 base{army.pos.x, base_y, army.pos.z};
    const float s = map_marker_scale(world);

    if (selected) {
        DrawCircle3D(Vector3{base.x, base.y + 0.18f * s, base.z}, 2.2f * s, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, kAmberBright);
    }
    DrawCylinderEx(base + Vector3{0.0f, 0.05f * s, 0.0f}, base + Vector3{0.0f, 2.0f * s, 0.0f}, 0.34f * s, 0.23f * s, 7, shade(color, 0.70f));
    DrawSphere(Vector3{base.x, base.y + 2.42f * s, base.z}, 0.40f * s, shade(color, 1.20f));
    const Vector3 pole_base{base.x - 0.95f * s, base.y + 0.3f * s, base.z + 0.55f * s};
    const float pole_top = pole_base.y + 4.8f * s;
    DrawCylinderEx(pole_base, Vector3{pole_base.x, pole_top, pole_base.z}, 0.06f * s, 0.04f * s, 5, Color{45, 39, 30, 255});
    DrawCube(Vector3{pole_base.x - 0.55f * s, pole_top - 0.55f * s, pole_base.z}, 1.05f * s, 0.72f * s, 0.05f * s, color);
    if (army.faction >= 0 && army.faction < 4 && IsTextureValid(g_art.crests[army.faction])) {
        DrawBillboard(rig.camera, g_art.crests[army.faction], Vector3{pole_base.x, pole_top + 0.95f * s, pole_base.z}, 1.35f * s, WHITE);
    }
}

void draw_selected_marker(const World& world, const Province& province) {
    const float base_y = terrain_height_at(world, province.seed.x, province.seed.z);
    const float s = map_marker_scale(world);
    const Vector3 center{province.seed.x, base_y + 0.22f * s, province.seed.z};
    DrawCircle3D(center, 4.2f * s, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, kAmberBright);
    DrawCircle3D(Vector3{center.x, center.y + 0.08f, center.z}, 4.65f * s, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, Fade(kAmber, 0.55f));
}

void draw_world_labels(const World& world, const CameraRig& rig, int selected, const std::vector<int>& reachable) {
    struct Label {
        int province = -1;
        Vector2 anchor = {};
        Rectangle rect = {};
        bool selected = false;
        bool capital = false;
        bool reachable = false;
        bool live = true;
        int priority = 0;
    };

    const int screen_w = GetScreenWidth();
    const int screen_h = GetScreenHeight();
    std::vector<Label> candidates;
    candidates.reserve(world.provinces.size());

    for (const Province& province : world.provinces) {
        const bool live = tile_visible_to_faction(world, world.player_faction, settlement_tile_x(world, province.id),
                                                  settlement_tile_z(world, province.id));
        if (!live && !tile_explored(world, settlement_tile_x(world, province.id),
                                    settlement_tile_z(world, province.id))) {
            continue;  // label marks the settlement itself; hide it until seen or remembered
        }
        const float ground = terrain_height_at(world, province.seed.x, province.seed.z);
        const float anchor_height = ground + 7.4f * map_marker_scale(world);
        const Vector2 anchor = GetWorldToScreen(Vector3{province.seed.x, anchor_height, province.seed.z}, rig.camera);
        if (anchor.x < -80.0f || anchor.x > screen_w + 80.0f || anchor.y < 74.0f || anchor.y > screen_h + 40.0f) {
            continue;
        }
        const bool is_selected = province.id == selected;
        const bool is_capital = province.capital;
        const bool is_reachable = std::find(reachable.begin(), reachable.end(), province.id) != reachable.end();
        const float font_size = (is_capital || is_selected) ? 20.0f : 18.5f;
        const Vector2 label_size = measure(g_fonts.serif, province.settlement, font_size, 0.25f);
        const float marker_width = is_capital ? 14.0f : 0.0f;
        Label label;
        label.province = province.id;
        label.anchor = anchor;
        label.selected = is_selected;
        label.capital = is_capital;
        label.reachable = is_reachable;
        label.live = live;
        // Liveness dominates: every live label (including an ordinary one)
        // outranks every remembered label (including a remembered capital or a
        // selected remembered province), so memory never pushes live labels out.
        label.priority = (live ? 100000 : 0) +
                         (is_selected ? 1000 : (is_capital ? 500 : (is_reachable ? 300 : 100))) - province.id;
        label.rect.width = label_size.x + marker_width + 20.0f;
        label.rect.height = label_size.y + 12.0f;
        candidates.push_back(label);
    }

    std::sort(candidates.begin(), candidates.end(), [](const Label& a, const Label& b) {
        if (a.priority != b.priority) {
            return a.priority > b.priority;
        }
        return a.province < b.province;
    });

    std::vector<Label> placed;
    placed.reserve(candidates.size());
    for (Label label : candidates) {
        const bool important = label.selected || label.capital;
        const float base_x = label.anchor.x - label.rect.width * 0.5f;
        const float base_y = label.anchor.y - 26.0f - label.rect.height * 0.5f;
        const float vertical_tries[] = {0.0f, -34.0f, 34.0f, -68.0f, 68.0f, -102.0f, 102.0f};
        bool found = false;
        for (float dy : vertical_tries) {
            for (float dx : {0.0f, -34.0f, 34.0f, -68.0f, 68.0f}) {
                Rectangle rect{base_x + dx, base_y + dy, label.rect.width, label.rect.height};
                rect.x = std::clamp(rect.x, 8.0f, static_cast<float>(screen_w) - rect.width - 8.0f);
                rect.y = std::clamp(rect.y, 84.0f, static_cast<float>(screen_h) - rect.height - 8.0f);
                Rectangle padded{rect.x - 6.0f, rect.y - 5.0f, rect.width + 12.0f, rect.height + 12.0f};
                bool collides = false;
                for (const Label& other : placed) {
                    if (CheckCollisionRecs(padded, other.rect)) {
                        collides = true;
                        break;
                    }
                }
                if (!collides) {
                    label.rect = rect;
                    found = true;
                    break;
                }
            }
            if (found) {
                break;
            }
        }
        if (!found && !important) {
            continue;
        }
        if (!found) {
            label.rect.x = std::clamp(base_x, 8.0f, static_cast<float>(screen_w) - label.rect.width - 8.0f);
            label.rect.y = std::clamp(base_y, 84.0f, static_cast<float>(screen_h) - label.rect.height - 8.0f);
        }
        placed.push_back(label);
    }

    std::sort(placed.begin(), placed.end(), [](const Label& a, const Label& b) {
        return a.priority < b.priority;
    });

    for (const Label& label : placed) {
        const Province& province = world.provinces[static_cast<std::size_t>(label.province)];
        const bool remembered_only = !label.live && !label.selected;
        const float connection_x = label.rect.x + label.rect.width * 0.5f;
        const float connection_y = label.rect.y + label.rect.height;
        if (std::abs(connection_y - label.anchor.y) > 28.0f) {
            DrawLineEx(Vector2{connection_x, connection_y - 2.0f}, label.anchor, 1.0f,
                       remembered_only ? Fade(kAmber, 0.20f) : Fade(kAmber, 0.42f));
        }
        const Color border = remembered_only ? Fade(kPanelBorder, 0.65f)
                             : (label.selected ? kAmberBright
                                               : (label.reachable ? kAmberBright
                                                                  : (label.capital ? Fade(kAmber, 0.50f) : kPanelBorder)));
        const Color fill = remembered_only ? Color{20, 16, 12, 170}
                           : (label.selected ? kAmber
                                             : (label.reachable ? Color{37, 28, 18, 242} : Color{25, 18, 13, 232}));
        draw_panel(label.rect, fill, border, 0.28f);
        if (label.capital) {
            DrawPoly(Vector2{label.rect.x + 15.0f, label.rect.y + label.rect.height * 0.5f}, 4, 4.2f, 45.0f,
                     remembered_only ? Fade(kAmber, 0.45f) : (label.selected ? kInkText : kAmber));
        }
        const Color text_color = remembered_only ? Fade(kSand, 0.55f)
                                : (label.selected ? kInkText
                                                  : (label.capital || label.reachable ? kAmberBright : kSand));
        const float font_size = (label.capital || label.selected) ? 20.0f : 18.5f;
        draw_text(g_fonts.serif, province.settlement,
                  Vector2{label.rect.x + 10.0f + (label.capital ? 14.0f : 0.0f), label.rect.y + 5.0f},
                  font_size, text_color, 0.25f);
        if (label.selected) {
            DrawCircleLines(static_cast<int>(label.anchor.x), static_cast<int>(label.anchor.y), 11.0f, Fade(kAmberBright, 0.85f));
        }
    }
}

int army_in_province_for_ui(const World& world, int province, int selected_army, int faction = -1) {
    auto eligible = [&world, province, faction](const Army& army) {
        return army.strength > 0 && army.province == province && (faction < 0 || army.faction == faction) &&
               army_visible_to_faction(world, world.player_faction, army);
    };
    if (selected_army >= 0 && selected_army < static_cast<int>(world.armies.size())) {
        const Army& army = world.armies[static_cast<std::size_t>(selected_army)];
        if (eligible(army)) {
            return selected_army;
        }
    }
    for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
        if (eligible(world.armies[static_cast<std::size_t>(i)])) {
            return i;
        }
    }
    return -1;
}

void add_companies(std::vector<int>& target, const std::vector<int>& extra) {
    if (target.size() < extra.size()) {
        target.resize(extra.size(), 0);
    }
    for (std::size_t i = 0; i < extra.size(); ++i) {
        target[i] += extra[i];
    }
}

void gather_field_side(const World& world, const std::vector<int>& group, int& strength, int& command, int& morale,
                       std::vector<int>& companies) {
    strength = 0;
    command = 0;
    morale = 0;
    companies.clear();
    for (int index : group) {
        const Army& member = world.armies[static_cast<std::size_t>(index)];
        strength += member.strength;
        command = std::max(command, effective_command(world, member));
        morale = std::max(morale, battle_morale_bonus(world, member));
        add_companies(companies, member.companies);
    }
}

int group_command(const World& world, const std::vector<int>& group, int fallback_primary) {
    int command = 0;
    for (int index : group) {
        command = std::max(command, effective_command(world, world.armies[static_cast<std::size_t>(index)]));
    }
    return command;
}

std::string group_battle_name(const World& world, int primary_index, const std::vector<int>& group) {
    std::string name = world.armies[static_cast<std::size_t>(primary_index)].name;
    if (group.size() > 1) {
        name += " +" + std::to_string(group.size() - 1);
    }
    return name;
}

std::vector<int> building_card_types(const World& world, int province, int settlement_tab);

UiState layout_ui(int width, int height, int selected, const World& world, int selected_army, int recruit_page,
                  int settlement_tab, int building_page) {
    UiState ui;
    const float bar_h = 54.0f;
    const float bar_w = std::min(760.0f, static_cast<float>(width) - 184.0f - 34.0f);
    ui.bottom_bar = Rectangle{10.0f, static_cast<float>(height) - bar_h - 4.0f, bar_w, bar_h};
    ui.top_bar = ui.bottom_bar;
    ui.shortcuts_button = Rectangle{ui.bottom_bar.x + ui.bottom_bar.width - 92.0f, ui.bottom_bar.y + 12.0f, 80.0f, 30.0f};
    ui.end_turn = Rectangle{static_cast<float>(width) - 78.0f, static_cast<float>(height) - bar_h - 4.0f, 68.0f, 50.0f};
    ui.game_over = world.result != GameResult::Ongoing;
    ui.restart_button = Rectangle{static_cast<float>(width) * 0.5f - 112.0f, static_cast<float>(height) * 0.5f + 62.0f, 224.0f, 50.0f};
    if (!ui.game_over) {
        // Edge-pinned icon rail above the bottom bar.
        const float rail_x = static_cast<float>(width) - 52.0f;
        const float rail_y = static_cast<float>(height) - bar_h - 14.0f;
        ui.roster_button = Rectangle{rail_x, rail_y - 44.0f, 44.0f, 44.0f};
        ui.family_button = Rectangle{rail_x, rail_y - 44.0f - 50.0f, 44.0f, 44.0f};
        ui.map_button = Rectangle{rail_x, rail_y - 44.0f - 100.0f, 44.0f, 44.0f};
        ui.build_button = Rectangle{rail_x, rail_y - 44.0f - 150.0f, 44.0f, 44.0f};
    }

    ui.settlement_tab = settlement_tab;
    if (selected >= 0 && selected < static_cast<int>(world.provinces.size())) {
        ui.show_province_panel = true;
        const float panel_w = std::min(560.0f, static_cast<float>(width));
        const float panel_h = std::min(430.0f, static_cast<float>(height) - bar_h - 18.0f);
        ui.province_panel = Rectangle{0.0f, static_cast<float>(height) - bar_h - 8.0f - panel_h, panel_w, panel_h};
        const float tab_gap = 6.0f;
        const float tab_w = (panel_w - 24.0f - tab_gap * 3.0f) / 4.0f;
        for (int i = 0; i < 4; ++i) {
            ui.tab_buttons[i] = Rectangle{ui.province_panel.x + 12.0f + static_cast<float>(i) * (tab_w + tab_gap),
                                          ui.province_panel.y + 58.0f, tab_w, 30.0f};
        }
        const float content_y = ui.province_panel.y + 100.0f;
        const float card_h = std::max(120.0f, ui.province_panel.height - 100.0f - 90.0f);
        if (!ui.game_over) {
            const int player = world.player_faction;
            const int army_index = army_in_province_for_ui(world, selected, selected_army, player);
            const bool owned_here = world.provinces[static_cast<std::size_t>(selected)].owner == player;
            const bool at_capital = selected == world.factions[static_cast<std::size_t>(player)].capital_province;
            if (army_index >= 0) {
                ui.show_roster_button = true;
            }
            if (army_index >= 0 && selected_army != army_index) {
                ui.show_army_button = true;
                ui.army_button = Rectangle{ui.province_panel.x + ui.province_panel.width - 190.0f,
                                           ui.province_panel.y + ui.province_panel.height - 38.0f, 178.0f, 28.0f};
            }
            if (at_capital && owned_here && can_muster(world, player)) {
                ui.show_muster_button = true;
                ui.muster_button = Rectangle{ui.province_panel.x + 12.0f,
                                             ui.province_panel.y + ui.province_panel.height - 38.0f, 178.0f, 28.0f};
            }
            // Construction lists the full catalogue, Repair the existing
            // buildings: three cards per page.
            const std::vector<int> shown = building_card_types(world, selected, settlement_tab);
            ui.building_page_count = std::max(1, (static_cast<int>(shown.size()) + 2) / 3);
            ui.building_page = std::clamp(building_page, 0, ui.building_page_count - 1);
            const int first_building = ui.building_page * 3;
            const float building_gap = 8.0f;
            const float building_w = (panel_w - 24.0f - building_gap * 2.0f) / 3.0f;
            for (int slot = 0; slot < 3; ++slot) {
                const int index = first_building + slot;
                if (index < static_cast<int>(shown.size())) {
                    ui.building_cards[slot] = Rectangle{ui.province_panel.x + 12.0f +
                                                            static_cast<float>(slot) * (building_w + building_gap),
                                                        content_y, building_w, card_h};
                    ui.building_buttons[slot] = Rectangle{ui.building_cards[slot].x + 6.0f,
                                                          ui.building_cards[slot].y + card_h + 6.0f,
                                                          building_w - 12.0f, 28.0f};
                } else {
                    ui.building_cards[slot] = Rectangle{};
                    ui.building_buttons[slot] = Rectangle{};
                }
            }
            ui.build_new_button = Rectangle{ui.province_panel.x + 12.0f,
                                            ui.province_panel.y + ui.province_panel.height - 38.0f, 178.0f, 28.0f};
            // Unit cards for Recruitment/Retrain: four per page.
            const int unit_count = static_cast<int>(world.company_defs.size());
            ui.unit_page_count = std::max(1, (unit_count + 3) / 4);
            ui.unit_page = std::clamp(recruit_page, 0, ui.unit_page_count - 1);
            ui.recruit_page = ui.unit_page;
            ui.recruit_page_count = ui.unit_page_count;
            const float unit_gap = 8.0f;
            const float unit_w = (panel_w - 24.0f - unit_gap * 3.0f) / 4.0f;
            for (int slot = 0; slot < 4; ++slot) {
                const int type = ui.unit_page * 4 + slot;
                if (type < unit_count) {
                    ui.unit_cards[slot] = Rectangle{ui.province_panel.x + 12.0f + static_cast<float>(slot) * (unit_w + unit_gap),
                                                    content_y + 22.0f, unit_w, card_h - 22.0f};
                    ui.recruit_buttons[slot] = Rectangle{ui.unit_cards[slot].x + 4.0f,
                                                         content_y + card_h + 6.0f,
                                                         unit_w - 8.0f, 28.0f};
                    ui.recruit_costs[slot] = recruit_cost_at(world, selected, type);
                } else {
                    ui.unit_cards[slot] = Rectangle{};
                    ui.recruit_buttons[slot] = Rectangle{};
                    ui.recruit_costs[slot] = 0;
                }
            }
            ui.retrain_button = Rectangle{ui.province_panel.x + 12.0f,
                                          ui.province_panel.y + ui.province_panel.height - 38.0f, 210.0f, 28.0f};
        }
    }
    return ui;
}

bool pointer_over_ui(const UiState& ui, Vector2 mouse) {
    if (point_in(ui.top_bar, mouse) || point_in(ui.end_turn, mouse)) {
        return true;
    }
    if (ui.show_province_panel && point_in(ui.province_panel, mouse)) {
        return true;
    }
    if (ui.show_army_button && point_in(ui.army_button, mouse)) {
        return true;
    }
    if (ui.show_muster_button && point_in(ui.muster_button, mouse)) {
        return true;
    }
    if (ui.family_button.width > 0.0f && point_in(ui.family_button, mouse)) {
        return true;
    }
    if (ui.build_button.width > 0.0f && point_in(ui.build_button, mouse)) {
        return true;
    }
    if (ui.map_button.width > 0.0f && point_in(ui.map_button, mouse)) {
        return true;
    }
    if (ui.show_roster_button && point_in(ui.roster_button, mouse)) {
        return true;
    }
    if (ui.show_recruit_row) {
        for (const Rectangle& button : ui.recruit_buttons) {
            if (point_in(button, mouse)) {
                return true;
            }
        }
    }
    return false;
}

void draw_action_button(Rectangle rect, const std::string& label, bool hovered, bool primary,
                        float label_size_override = 0.0f) {
    const Color fill = hovered ? kAmber : (primary ? Color{37, 27, 17, 250} : Color{24, 18, 12, 242});
    const Color border = hovered ? kAmberBright : Fade(kOldGold, 0.85f);
    const Color text = hovered ? kInkText : (primary ? kAmberBright : kSand);
    DrawRectangleRounded(Rectangle{rect.x, rect.y + 2.0f, rect.width, rect.height}, 0.22f, 8, Fade(Color{0, 0, 0, 255}, 0.35f));
    DrawRectangleRounded(rect, 0.22f, 8, fill);
    DrawRectangleRoundedLinesEx(rect, 0.22f, 8, 1.4f, border);
    DrawLineEx(Vector2{rect.x + 10.0f, rect.y + 5.0f}, Vector2{rect.x + rect.width - 10.0f, rect.y + 5.0f}, 1.0f,
               Fade(kSand, primary || hovered ? 0.45f : 0.25f));
    const float label_size = label_size_override > 0.0f ? label_size_override
                             : (rect.height >= 44.0f ? 16.0f : 14.0f);
    const Vector2 label_extent = measure(g_fonts.sans_bold, label, label_size, 1.1f);
    draw_text_centered(g_fonts.sans_bold, label, rect.x + rect.width * 0.5f,
                       rect.y + (rect.height - label_extent.y) * 0.5f, label_size, text, 1.1f);
}

void draw_top_bar(const World& world, int width) {
    const Faction& faction = world.factions[static_cast<std::size_t>(world.player_faction)];
    const Color faction_color = to_color(faction.color);

    draw_wood_bar(width, 76);

    const Vector2 crest_center{38.0f, 38.0f};
    if (!draw_crest(world.player_faction, crest_center.x, crest_center.y, 48.0f)) {
        DrawCircleV(crest_center, 21.0f, Color{9, 14, 16, 255});
        DrawCircleV(crest_center, 18.0f, faction_color);
        DrawRing(crest_center, 19.0f, 21.5f, 0.0f, 360.0f, 48, kAmber);
        draw_text_centered(g_fonts.serif, std::string(1, faction.name[0]), crest_center.x, crest_center.y - 14.0f, 23.0f, kInkText);
    }

    draw_text(g_fonts.serif, "THE ITALIAN WARS", Vector2{72.0f, 8.0f}, 23.0f, kSand, 1.8f);
    draw_text(g_fonts.sans, faction.name, Vector2{74.0f, 45.0f}, 17.5f, mix_color(faction_color, kSand, 0.35f), 0.5f);
    DrawCircleV(Vector2{64.0f, 51.5f}, 3.0f, kAmber);

    if (width >= 1280) {
        draw_text_centered(g_fonts.serif, "ITALY", static_cast<float>(width) * 0.5f, 12.0f, 20.0f, kAmber, 2.2f);
        const std::string date = std::to_string(world.year) + "  -  " + season_name(world.season);
        draw_text_centered(g_fonts.sans, date, static_cast<float>(width) * 0.5f, 42.0f, 16.0f, kSandDim, 0.7f);
    }

    const float stats_right = static_cast<float>(width) - 26.0f;
    const float provinces_x = stats_right - 132.0f;
    const float treasury_x = provinces_x - 190.0f;

    draw_text(g_fonts.sans_bold, "TREASURY", Vector2{treasury_x, 12.0f}, 13.0f, kSand, 1.2f);
    draw_text(g_fonts.sans_bold, std::to_string(faction.treasury), Vector2{treasury_x, 29.0f}, 29.0f, kSand, 0.2f);
    draw_text(g_fonts.sans, "+" + std::to_string(faction.income) + " / turn", Vector2{treasury_x + 82.0f, 40.0f}, 14.0f, kAmber, 0.2f);

    draw_text(g_fonts.sans_bold, "PROVINCES", Vector2{provinces_x, 12.0f}, 13.0f, kSand, 1.2f);
    draw_text(g_fonts.sans_bold, std::to_string(faction.province_count) + " / " + std::to_string(world.provinces.size()), Vector2{provinces_x, 29.0f}, 26.0f, kSand, 0.2f);
}

enum class UiIcon {
    Build,
    Recruit,
    Repair,
    Retrain,
    Roster,
    Map,
    Family,
    Coin,
    Shield,
    Capital,
    Scroll,
    Arrow,
    Hourglass,
    Sword,
    Bow,
    Heart,
    Boot,
};

void draw_ui_icon(UiIcon icon, Vector2 c, float s, Color color);
void draw_ui_tooltip(Rectangle anchor, const std::string& text, Vector2 mouse);

void draw_end_turn_button(const UiState& ui, Vector2 mouse, bool& hovered) {
    hovered = point_in(ui.end_turn, mouse);
    // A compact dark ink button with a bright hourglass: the icon stands out
    // against the button instead of sitting in a solid amber block.
    const Color fill = hovered ? kAmberBright : Color{34, 23, 17, 245};
    DrawRectangleRounded(Rectangle{ui.end_turn.x, ui.end_turn.y + 3.0f, ui.end_turn.width, ui.end_turn.height}, 0.24f, 8, Fade(Color{0, 0, 0, 255}, 0.35f));
    DrawRectangleRounded(ui.end_turn, 0.24f, 8, fill);
    DrawRectangleRoundedLinesEx(ui.end_turn, 0.24f, 8, hovered ? 2.2f : 1.8f, hovered ? kSand : kAmberBright);
    DrawCircleLines(static_cast<int>(ui.end_turn.x + ui.end_turn.width * 0.5f),
                    static_cast<int>(ui.end_turn.y + ui.end_turn.height * 0.5f), 19.0f,
                    hovered ? Fade(kSepiaInk, 0.55f) : Fade(kAmberBright, 0.28f));
    draw_ui_icon(UiIcon::Hourglass, Vector2{ui.end_turn.x + ui.end_turn.width * 0.5f, ui.end_turn.y + ui.end_turn.height * 0.5f},
                 33.0f, hovered ? kInkText : kAmberBright);
    if (hovered) {
        draw_ui_tooltip(ui.end_turn, "End Turn  (finish the season)", mouse);
    }
}




// Original, code-drawn line icons for the campaign shell (no third-party art).
void draw_ui_icon(UiIcon icon, Vector2 c, float s, Color color) {
    const float h = s * 0.5f;
    switch (icon) {
        case UiIcon::Build:
            DrawLineEx(Vector2{c.x - h * 0.62f, c.y + h * 0.62f}, Vector2{c.x + h * 0.28f, c.y - h * 0.28f}, s * 0.16f, color);
            DrawRectangleRec(Rectangle{c.x - h * 0.07f, c.y - h * 0.72f, h * 0.92f, h * 0.34f}, color);
            break;
        case UiIcon::Recruit:
            DrawLineEx(Vector2{c.x - h * 0.48f, c.y - h * 0.75f}, Vector2{c.x - h * 0.48f, c.y + h * 0.8f}, s * 0.11f, color);
            DrawTriangle(Vector2{c.x - h * 0.38f, c.y - h * 0.7f}, Vector2{c.x + h * 0.6f, c.y - h * 0.36f},
                         Vector2{c.x - h * 0.38f, c.y - h * 0.02f}, color);
            break;
        case UiIcon::Repair:
            DrawCircleLines(static_cast<int>(c.x - h * 0.38f), static_cast<int>(c.y - h * 0.38f), h * 0.33f, color);
            DrawLineEx(Vector2{c.x + h * 0.05f, c.y - h * 0.05f}, Vector2{c.x + h * 0.62f, c.y + h * 0.62f}, s * 0.17f, color);
            break;
        case UiIcon::Retrain:
            DrawRing(c, h * 0.62f, h * 0.62f + s * 0.10f, 40.0f, 320.0f, 22, color);
            DrawTriangle(Vector2{c.x + h * 0.25f, c.y - h * 0.94f}, Vector2{c.x + h * 0.78f, c.y - h * 0.58f},
                         Vector2{c.x + h * 0.2f, c.y - h * 0.38f}, color);
            break;
        case UiIcon::Roster:
            DrawRectangleLinesEx(Rectangle{c.x - h * 0.72f, c.y - h * 0.82f, s * 0.72f, s * 0.88f}, std::max(1.2f, s * 0.09f), color);
            DrawCircle(static_cast<int>(c.x - h * 0.36f), static_cast<int>(c.y - h * 0.28f), h * 0.2f, color);
            DrawRectangleRec(Rectangle{c.x - h * 0.57f, c.y + h * 0.02f, h * 0.42f, h * 0.3f}, color);
            break;
        case UiIcon::Map:
            DrawLineEx(Vector2{c.x - h * 0.75f, c.y - h * 0.52f}, Vector2{c.x - h * 0.25f, c.y - h * 0.74f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x - h * 0.25f, c.y - h * 0.74f}, Vector2{c.x + h * 0.25f, c.y - h * 0.48f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x + h * 0.25f, c.y - h * 0.48f}, Vector2{c.x + h * 0.75f, c.y - h * 0.7f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x - h * 0.75f, c.y + h * 0.58f}, Vector2{c.x - h * 0.25f, c.y + h * 0.36f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x - h * 0.25f, c.y + h * 0.36f}, Vector2{c.x + h * 0.25f, c.y + h * 0.62f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x + h * 0.25f, c.y + h * 0.62f}, Vector2{c.x + h * 0.75f, c.y + h * 0.4f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x - h * 0.75f, c.y - h * 0.52f}, Vector2{c.x - h * 0.75f, c.y + h * 0.58f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x - h * 0.25f, c.y - h * 0.74f}, Vector2{c.x - h * 0.25f, c.y + h * 0.36f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x + h * 0.25f, c.y - h * 0.48f}, Vector2{c.x + h * 0.25f, c.y + h * 0.62f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x + h * 0.75f, c.y - h * 0.7f}, Vector2{c.x + h * 0.75f, c.y + h * 0.4f}, s * 0.11f, color);
            break;
        case UiIcon::Family:
            DrawCircle(static_cast<int>(c.x), static_cast<int>(c.y - h * 0.52f), h * 0.26f, color);
            DrawCircle(static_cast<int>(c.x - h * 0.48f), static_cast<int>(c.y + h * 0.46f), h * 0.22f, color);
            DrawCircle(static_cast<int>(c.x + h * 0.48f), static_cast<int>(c.y + h * 0.46f), h * 0.22f, color);
            DrawLineEx(Vector2{c.x, c.y - h * 0.22f}, Vector2{c.x, c.y + h * 0.08f}, s * 0.1f, color);
            DrawLineEx(Vector2{c.x - h * 0.48f, c.y + h * 0.18f}, Vector2{c.x + h * 0.48f, c.y + h * 0.18f}, s * 0.1f, color);
            break;
        case UiIcon::Coin:
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), h * 0.74f, color);
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), h * 0.48f, color);
            DrawLineEx(Vector2{c.x, c.y - h * 0.34f}, Vector2{c.x, c.y + h * 0.34f}, s * 0.1f, color);
            break;
        case UiIcon::Shield:
            DrawTriangle(Vector2{c.x - h * 0.62f, c.y - h * 0.5f}, Vector2{c.x + h * 0.62f, c.y - h * 0.5f}, Vector2{c.x, c.y + h * 0.8f}, color);
            DrawRectangleRec(Rectangle{c.x - h * 0.62f, c.y - h * 0.7f, h * 1.24f, h * 0.26f}, color);
            break;
        case UiIcon::Capital:
            DrawPoly(c, 5, h * 0.86f, -90.0f, color);
            break;
        case UiIcon::Scroll:
            DrawRectangleLinesEx(Rectangle{c.x - h * 0.7f, c.y - h * 0.78f, s * 0.7f, s * 0.78f}, std::max(1.2f, s * 0.09f), color);
            DrawLineEx(Vector2{c.x - h * 0.82f, c.y - h * 0.78f}, Vector2{c.x - h * 0.55f, c.y - h * 0.78f}, s * 0.16f, color);
            DrawLineEx(Vector2{c.x - h * 0.82f, c.y + h * 0.78f}, Vector2{c.x - h * 0.55f, c.y + h * 0.78f}, s * 0.16f, color);
            DrawLineEx(Vector2{c.x - h * 0.82f, c.y - h * 0.78f}, Vector2{c.x - h * 0.82f, c.y + h * 0.78f}, s * 0.12f, color);
            DrawLineEx(Vector2{c.x - h * 0.45f, c.y - h * 0.35f}, Vector2{c.x + h * 0.35f, c.y - h * 0.35f}, s * 0.08f, color);
            DrawLineEx(Vector2{c.x - h * 0.45f, c.y - h * 0.05f}, Vector2{c.x + h * 0.25f, c.y - h * 0.05f}, s * 0.08f, color);
            DrawLineEx(Vector2{c.x - h * 0.45f, c.y + h * 0.25f}, Vector2{c.x + h * 0.15f, c.y + h * 0.25f}, s * 0.08f, color);
            break;
        case UiIcon::Arrow:
            DrawTriangle(Vector2{c.x - h * 0.55f, c.y - h * 0.62f}, Vector2{c.x + h * 0.62f, c.y},
                         Vector2{c.x - h * 0.55f, c.y + h * 0.62f}, color);
            break;
        case UiIcon::Hourglass:
            DrawRectangleRec(Rectangle{c.x - h * 0.62f, c.y - h * 0.86f, h * 1.24f, h * 0.16f}, color);
            DrawRectangleRec(Rectangle{c.x - h * 0.62f, c.y + h * 0.7f, h * 1.24f, h * 0.16f}, color);
            DrawTriangle(Vector2{c.x - h * 0.48f, c.y - h * 0.7f}, Vector2{c.x + h * 0.48f, c.y - h * 0.7f},
                         Vector2{c.x, c.y - h * 0.02f}, color);
            DrawTriangle(Vector2{c.x - h * 0.48f, c.y + h * 0.7f}, Vector2{c.x + h * 0.48f, c.y + h * 0.7f},
                         Vector2{c.x, c.y + h * 0.02f}, color);
            break;
        case UiIcon::Sword:
            DrawLineEx(Vector2{c.x - h * 0.55f, c.y + h * 0.55f}, Vector2{c.x + h * 0.62f, c.y - h * 0.62f}, s * 0.14f, color);
            DrawLineEx(Vector2{c.x - h * 0.62f, c.y + h * 0.12f}, Vector2{c.x - h * 0.12f, c.y + h * 0.62f}, s * 0.11f, color);
            DrawLineEx(Vector2{c.x - h * 0.7f, c.y + h * 0.7f}, Vector2{c.x - h * 0.35f, c.y + h * 0.35f}, s * 0.16f, color);
            break;
        case UiIcon::Bow:
            DrawRing(Vector2{c.x - h * 0.1f, c.y}, h * 0.76f, h * 0.76f + s * 0.10f, -78.0f, 78.0f, 18, color);
            DrawLineEx(Vector2{c.x - h * 0.1f + h * 0.74f * 0.21f, c.y - h * 0.74f}, Vector2{c.x - h * 0.1f + h * 0.74f * 0.21f, c.y + h * 0.74f},
                       s * 0.08f, color);
            DrawLineEx(Vector2{c.x - h * 0.6f, c.y}, Vector2{c.x + h * 0.7f, c.y}, s * 0.1f, color);
            DrawTriangle(Vector2{c.x + h * 0.72f, c.y}, Vector2{c.x + h * 0.42f, c.y - h * 0.22f},
                         Vector2{c.x + h * 0.42f, c.y + h * 0.22f}, color);
            break;
        case UiIcon::Heart:
            DrawCircle(static_cast<int>(c.x - h * 0.34f), static_cast<int>(c.y - h * 0.28f), h * 0.36f, color);
            DrawCircle(static_cast<int>(c.x + h * 0.34f), static_cast<int>(c.y - h * 0.28f), h * 0.36f, color);
            DrawTriangle(Vector2{c.x - h * 0.68f, c.y - h * 0.02f}, Vector2{c.x + h * 0.68f, c.y - h * 0.02f},
                         Vector2{c.x, c.y + h * 0.74f}, color);
            break;
        case UiIcon::Boot:
            DrawRectangleRec(Rectangle{c.x - h * 0.3f, c.y - h * 0.8f, h * 0.52f, h * 1.1f}, color);
            DrawRectangleRec(Rectangle{c.x - h * 0.3f, c.y + h * 0.14f, h * 1.0f, h * 0.44f}, color);
            DrawRectangleRec(Rectangle{c.x - h * 0.46f, c.y + h * 0.54f, h * 1.24f, h * 0.2f}, color);
            break;
    }
}

void draw_ui_tooltip(Rectangle anchor, const std::string& text, Vector2 mouse) {
    if (text.empty()) {
        return;
    }
    const Vector2 size = measure(g_fonts.sans, text, 12.0f, 0.3f);
    Rectangle tip{anchor.x - size.x - 22.0f, anchor.y + (anchor.height - 26.0f) * 0.5f, size.x + 16.0f, 26.0f};
    tip.x = std::max(8.0f, tip.x);
    draw_panel(tip, Color{20, 15, 11, 245}, kAmber, 0.25f);
    draw_text(g_fonts.sans, text, Vector2{tip.x + 8.0f, tip.y + 5.0f}, 12.0f, kSand, 0.3f);
}

void draw_ui_icon_button(Rectangle rect, UiIcon icon, bool hovered, const std::string& tooltip = "") {
    const Color fill = hovered ? Color{58, 43, 26, 245} : Color{27, 20, 14, 235};
    DrawRectangleRounded(Rectangle{rect.x, rect.y + 3.0f, rect.width, rect.height}, 0.22f, 8, Fade(Color{0, 0, 0, 255}, 0.35f));
    DrawRectangleRounded(rect, 0.22f, 8, fill);
    DrawRectangleRoundedLinesEx(rect, 0.22f, 8, hovered ? 1.8f : 1.2f, hovered ? kAmberBright : Fade(kAmber, 0.6f));
    draw_ui_icon(icon, Vector2{rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f}, std::min(rect.width, rect.height) * 0.46f,
                 hovered ? kAmberBright : kSand);
    if (hovered) {
        draw_ui_tooltip(rect, tooltip, GetMousePosition());
    }
}

void draw_ui_label_button(Rectangle rect, UiIcon icon, const std::string& label, bool hovered, bool enabled,
                          bool primary = false) {
    const Color fill = !enabled ? Color{38, 32, 26, 200}
                       : (hovered ? (primary ? kAmberBright : Color{58, 43, 26, 245})
                                  : (primary ? kAmber : Color{29, 22, 15, 235}));
    const Color border = !enabled ? Fade(kPanelBorder, 0.5f) : (hovered ? kAmberBright : Fade(kAmber, 0.7f));
    const Color ink = !enabled ? Fade(kSandDim, 0.55f) : (primary ? kInkText : (hovered ? kAmberBright : kSand));
    DrawRectangleRounded(Rectangle{rect.x, rect.y + 2.0f, rect.width, rect.height}, 0.2f, 8, Fade(Color{0, 0, 0, 255}, 0.28f));
    DrawRectangleRounded(rect, 0.2f, 8, fill);
    DrawRectangleRoundedLinesEx(rect, 0.2f, 8, 1.2f, border);
    const float icon_size = std::min(15.0f, rect.height * 0.55f);
    const Vector2 label_size = measure(g_fonts.sans_bold, label, 12.0f, 0.5f);
    const float total = icon_size + 7.0f + label_size.x;
    const float start_x = rect.x + (rect.width - total) * 0.5f;
    draw_ui_icon(icon, Vector2{start_x + icon_size * 0.5f, rect.y + rect.height * 0.5f}, icon_size, ink);
    draw_text(g_fonts.sans_bold, label, Vector2{start_x + icon_size + 7.0f, rect.y + (rect.height - label_size.y) * 0.5f}, 12.0f,
              ink, 0.5f);
}

std::vector<int> built_building_types(const World& world, int province) {
    std::vector<int> built;
    if (province < 0 || province >= static_cast<int>(world.provinces.size())) {
        return built;
    }
    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
        if (building_level(world, world.provinces[static_cast<std::size_t>(province)], type) > 0) {
            built.push_back(type);
        }
    }
    return built;
}

// Construction lists the whole building catalogue (like Recruitment lists
// every unit type); Repair lists only existing buildings.
std::vector<int> building_card_types(const World& world, int province, int settlement_tab) {
    if (settlement_tab == 0) {
        std::vector<int> all;
        all.reserve(world.building_defs.size());
        for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
            all.push_back(type);
        }
        return all;
    }
    return built_building_types(world, province);
}

std::string format_stat(float value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1f", static_cast<double>(value));
    return std::string(buffer);
}

void draw_bottom_bar(const World& world, const UiState& ui, Vector2 mouse) {
    const Rectangle bar = ui.bottom_bar;
    draw_wood_panel(bar, kOldGold, true, 26.0f, 0.2f);
    const Faction& f = world.factions[static_cast<std::size_t>(world.player_faction)];
    const Color fc = to_color(f.color);
    const float cy = bar.y + bar.height * 0.5f;
    const float crest_x = bar.x + 28.0f;
    if (!draw_crest(world.player_faction, crest_x, cy, 36.0f)) {
        DrawCircle(static_cast<int>(crest_x), static_cast<int>(cy), 17.0f, Fade(fc, 0.85f));
        DrawCircleLines(static_cast<int>(crest_x), static_cast<int>(cy), 17.0f, kAmber);
        const Vector2 initial = measure(g_fonts.serif, f.name.substr(0, 1), 18.0f, 0.0f);
        draw_text(g_fonts.serif, f.name.substr(0, 1), Vector2{crest_x - initial.x * 0.5f, cy - initial.y * 0.5f}, 18.0f,
                  kSand, 0.0f);
    }
    draw_text(g_fonts.serif, f.name, Vector2{bar.x + 54.0f, bar.y + 8.0f}, 17.0f, kSand, 0.2f);
    draw_text(g_fonts.sans, std::to_string(world.year) + "  -  " + season_name(world.season), Vector2{bar.x + 54.0f, bar.y + 29.0f},
              12.0f, kSandDim, 0.5f);
    float x = bar.x + 238.0f;
    draw_ui_icon(UiIcon::Coin, Vector2{x + 8.0f, cy}, 17.0f, kAmberBright);
    draw_text(g_fonts.sans_bold, std::to_string(f.treasury), Vector2{x + 22.0f, cy - 9.0f}, 14.0f, kSand, 0.3f);
    x += 96.0f;
    draw_ui_icon(UiIcon::Arrow, Vector2{x + 8.0f, cy}, 13.0f, kAmber);
    draw_text(g_fonts.sans, "+" + std::to_string(f.income), Vector2{x + 20.0f, cy - 8.0f}, 13.0f, kAmberBright, 0.3f);
    x += 82.0f;
    draw_ui_icon(UiIcon::Shield, Vector2{x + 8.0f, cy}, 17.0f, kSand);
    draw_text(g_fonts.sans_bold, std::to_string(f.province_count), Vector2{x + 22.0f, cy - 9.0f}, 14.0f, kSand, 0.3f);
    const Rectangle f1 = ui.shortcuts_button;
    const bool f1_hover = point_in(f1, mouse);
    DrawRectangleRounded(f1, 0.25f, 8, f1_hover ? Color{58, 43, 26, 245} : Color{24, 18, 12, 230});
    DrawRectangleRoundedLinesEx(f1, 0.25f, 8, 1.0f, Fade(kAmber, f1_hover ? 0.95f : 0.5f));
    draw_ui_icon(UiIcon::Scroll, Vector2{f1.x + 18.0f, cy}, 15.0f, kSand);
    draw_text(g_fonts.sans_bold, "F1", Vector2{f1.x + 31.0f, cy - 8.0f}, 12.0f, kSandDim, 0.5f);
}

void draw_side_rail(const UiState& ui, Vector2 mouse) {
    draw_ui_icon_button(ui.family_button, UiIcon::Family, point_in(ui.family_button, mouse), "Family tree  (C)");
    draw_ui_icon_button(ui.build_button, UiIcon::Build, point_in(ui.build_button, mouse), "Building works  (B)");
    draw_ui_icon_button(ui.map_button, UiIcon::Map, point_in(ui.map_button, mouse), "Faction map  (V)");
    if (ui.show_roster_button) {
        draw_ui_icon_button(ui.roster_button, UiIcon::Roster, point_in(ui.roster_button, mouse), "Army roster  (R)");
    }
}

void draw_settlement_panel(const World& world, const UiState& ui, int selected, int selected_army, Vector2 mouse) {
    if (!ui.show_province_panel || selected < 0 || selected >= static_cast<int>(world.provinces.size())) {
        return;
    }
    const Province& province = world.provinces[static_cast<std::size_t>(selected)];
    if (province.owner < 0 || province.owner >= static_cast<int>(world.factions.size())) {
        return;
    }
    const Faction& owner = world.factions[static_cast<std::size_t>(province.owner)];
    const Color owner_color = to_color(owner.color);
    const int player = world.player_faction;
    const int army_index = army_in_province_for_ui(world, selected, selected_army, player);
    const bool owned_here = province.owner == player;
    const bool at_capital = selected == world.factions[static_cast<std::size_t>(player)].capital_province;
    const float px = ui.province_panel.x;
    const float py = ui.province_panel.y;
    const float pw = ui.province_panel.width;

    draw_wood_panel(ui.province_panel, kOldGold, true, 42.0f, 0.2f);
    DrawRectangle(static_cast<int>(px), static_cast<int>(py), 4, static_cast<int>(ui.province_panel.height), owner_color);
    DrawCircle(static_cast<int>(px) + 30, static_cast<int>(py) + 28, 17.0f, Fade(Color{15, 11, 8, 255}, 0.65f));
    DrawCircleLines(static_cast<int>(px) + 30, static_cast<int>(py) + 28, 17.0f, kAmber);
    if (!draw_crest(province.owner, px + 30.0f, py + 28.0f, 32.0f)) {
        const Vector2 initial = measure(g_fonts.serif, province.settlement.substr(0, 1), 20.0f, 0.0f);
        draw_text(g_fonts.serif, province.settlement.substr(0, 1),
                  Vector2{px + 30.0f - initial.x * 0.5f, py + 28.0f - initial.y * 0.5f}, 20.0f, kSand, 0.0f);
    }
    draw_text(g_fonts.serif, province.settlement, Vector2{px + 56.0f, py + 8.0f}, 23.0f, kSand, 0.2f);
    const std::string subtitle = owner.name + "  -  " + province.name;
    draw_text(g_fonts.sans, subtitle, Vector2{px + 58.0f, py + 36.0f}, 11.5f, kSandDim, 0.4f);
    float stat_x = px + pw - 216.0f;
    draw_ui_icon(UiIcon::Coin, Vector2{stat_x, py + 26.0f}, 14.0f, kAmber);
    draw_text(g_fonts.sans_bold, std::to_string(province_income(world, province.id)), Vector2{stat_x + 12.0f, py + 17.0f}, 12.0f, kSand, 0.3f);
    stat_x += 62.0f;
    draw_ui_icon(UiIcon::Shield, Vector2{stat_x, py + 26.0f}, 14.0f, kSand);
    draw_text(g_fonts.sans_bold, std::to_string(province.garrison), Vector2{stat_x + 12.0f, py + 17.0f}, 12.0f, kSand, 0.3f);
    if (at_capital) {
        draw_ui_icon(UiIcon::Capital, Vector2{stat_x + 66.0f, py + 26.0f}, 15.0f, kAmberBright);
    }

    static const UiIcon tab_icons[4] = {UiIcon::Build, UiIcon::Recruit, UiIcon::Repair, UiIcon::Retrain};
    static const char* tab_labels[4] = {"BUILD", "RECRUIT", "REPAIR", "RETRAIN"};
    for (int i = 0; i < 4; ++i) {
        const Rectangle tab = ui.tab_buttons[i];
        const bool active = ui.settlement_tab == i;
        const bool hovered = point_in(tab, mouse);
        DrawRectangleRounded(tab, 0.2f, 8, active ? kAmber : (hovered ? Color{55, 42, 26, 245} : Color{27, 20, 14, 235}));
        DrawRectangleRoundedLinesEx(tab, 0.2f, 8, active ? 1.6f : 1.0f, active ? kSand : Fade(kAmber, hovered ? 0.8f : 0.45f));
        const Color ink = active ? kInkText : (hovered ? kSand : kSandDim);
        const Vector2 label_size = measure(g_fonts.sans_bold, tab_labels[i], 11.5f, 0.6f);
        const float total = 15.0f + 5.0f + label_size.x;
        const float sx = tab.x + (tab.width - total) * 0.5f;
        draw_ui_icon(tab_icons[i], Vector2{sx + 7.5f, tab.y + tab.height * 0.5f}, 15.0f, ink);
        draw_text(g_fonts.sans_bold, tab_labels[i], Vector2{sx + 20.0f, tab.y + (tab.height - label_size.y) * 0.5f}, 11.5f, ink, 0.6f);
    }

    const float content_y = py + 100.0f;
    const int tab = ui.settlement_tab;
    if (tab == 0 || tab == 2) {
        const std::vector<int> shown = building_card_types(world, selected, tab);
        const bool building = province.build_type >= 0 && province.build_turns > 0;
        if (tab == 2 && shown.empty()) {
            draw_text_centered(g_fonts.sans, "No buildings stand here to repair.", px + pw * 0.5f, content_y + 86.0f, 14.0f,
                               kSandDim, 0.3f);
        }
        int hovered_building_slot = -1;
        for (int slot = 0; slot < 3; ++slot) {
            const int index = ui.building_page * 3 + slot;
            if (index >= static_cast<int>(shown.size())) {
                continue;
            }
            const int type = shown[static_cast<std::size_t>(index)];
            const Rectangle card = ui.building_cards[slot];
            const BuildingDef& def = world.building_defs[static_cast<std::size_t>(type)];
            const int level = building_level(world, province, type);
            const int max_level = building_max_level(world, type);
            const bool is_project = building && province.build_type == type;
            const bool needs_repair = def.fortification_per_level > 0 && level < max_level;
            draw_panel(card, Color{28, 21, 15, 235}, Fade(kAmber, 0.55f), 0.08f);
            const Rectangle art{card.x + 6.0f, card.y + 6.0f, card.width - 12.0f, 106.0f};
            DrawRectangleRec(art, Color{18, 13, 9, 255});
            draw_building_card(type, art, Fade(kAmber, 0.45f));
            if (tab == 0 && level == 0) {
                DrawRectangleRec(art, Fade(Color{8, 6, 4, 255}, 0.42f));
            }
            const Vector2 name_size = measure(g_fonts.serif, def.name, 14.0f, 0.2f);
            draw_text(g_fonts.serif, def.name, Vector2{card.x + 8.0f, card.y + 118.0f}, 14.0f, kSand, 0.2f);
            std::string level_text = "Level " + std::to_string(level) + " / " + std::to_string(max_level);
            if (is_project) {
                level_text = "Under construction  -  " + std::to_string(province.build_turns) + " turns";
            }
            draw_text(g_fonts.sans, level_text, Vector2{card.x + 8.0f, card.y + 139.0f}, 11.0f, kSandDim, 0.3f);
            if (def.income_per_level != 0) {
                draw_text(g_fonts.sans, "+" + std::to_string(def.income_per_level * level) + " gold / turn",
                          Vector2{card.x + 8.0f, card.y + 158.0f}, 10.5f, kAmber, 0.2f);
            } else if (def.defence_per_level != 0) {
                draw_text(g_fonts.sans, "+" + std::to_string(def.defence_per_level * level) + " defence",
                          Vector2{card.x + 8.0f, card.y + 158.0f}, 10.5f, kSandDim, 0.2f);
            } else if (def.fortification_per_level != 0) {
                draw_text(g_fonts.sans, "Fortification " + std::to_string(def.fortification_per_level * level),
                          Vector2{card.x + 8.0f, card.y + 158.0f}, 10.5f, kSandDim, 0.2f);
            }
            std::string label;
            bool enabled = false;
            if (tab == 0) {
                if (is_project) {
                    label = "BUILDING";
                } else if (level >= max_level) {
                    label = "MAX LEVEL";
                } else {
                    label = (level == 0 ? "BUILD " : "UPGRADE ") +
                            std::to_string(building_cost(world, type, level + 1));
                    enabled = can_start_build(world, selected, player, type);
                }
            } else {
                if (is_project) {
                    label = "REPAIRING";
                } else if (needs_repair) {
                    label = "REPAIR " + std::to_string(building_cost(world, type, level + 1));
                    enabled = can_start_build(world, selected, player, type);
                } else {
                    label = "INTACT";
                }
            }
            const Rectangle button = ui.building_buttons[slot];
            const bool hovered = enabled && point_in(button, mouse);
            if (point_in(card, mouse) || point_in(button, mouse)) {
                hovered_building_slot = slot;
            }
            draw_ui_label_button(button, tab == 0 ? UiIcon::Build : UiIcon::Repair, label, hovered, enabled);
        }
        if (hovered_building_slot >= 0) {
            const int index = ui.building_page * 3 + hovered_building_slot;
            if (index < static_cast<int>(shown.size())) {
                const int type = shown[static_cast<std::size_t>(index)];
                const BuildingDef& def = world.building_defs[static_cast<std::size_t>(type)];
                const int level = building_level(world, province, type);
                const int max_level = building_max_level(world, type);
                const Rectangle card = ui.building_cards[hovered_building_slot];
                const float tip_w = 330.0f;
                const float tip_h = 158.0f;
                float tip_x = card.x + card.width + 10.0f;
                if (tip_x + tip_w > static_cast<float>(GetScreenWidth()) - 8.0f) {
                    tip_x = static_cast<float>(GetScreenWidth()) - tip_w - 8.0f;
                }
                const float tip_y = std::clamp(card.y + 6.0f, 10.0f, static_cast<float>(GetScreenHeight()) - tip_h - 10.0f);
                draw_panel(Rectangle{tip_x, tip_y, tip_w, tip_h}, Color{19, 14, 10, 248}, kAmber, 0.10f);
                draw_text(g_fonts.serif, def.name, Vector2{tip_x + 12.0f, tip_y + 8.0f}, 15.0f, kAmberBright, 0.2f);
                draw_wrapped_text(g_fonts.sans, def.description, Vector2{tip_x + 12.0f, tip_y + 32.0f}, tip_w - 24.0f, 11.5f,
                                  kSand, 0.2f, 2.5f);
                const std::string next = level >= max_level
                    ? std::string("At maximum level (" + std::to_string(max_level) + ").")
                    : "Next level " + std::to_string(level + 1) + ": " + std::to_string(building_cost(world, type, level + 1)) +
                          " gold, " + std::to_string(building_turns(world, type, level + 1)) + " turn(s)";
                draw_text(g_fonts.sans, next, Vector2{tip_x + 12.0f, tip_y + tip_h - 28.0f}, 11.0f, kAmber, 0.2f);
                draw_text(g_fonts.sans,
                          tab == 2 ? "Repair restores or upgrades fortifications."
                                   : (level == 0 ? "Build this building." : "Upgrade this building."),
                          Vector2{tip_x + 12.0f, tip_y + tip_h - 12.0f}, 10.0f, kSandDim, 0.2f);
            }
        }
        if (ui.building_page_count > 1) {
            const std::string page = "PAGE " + std::to_string(ui.building_page + 1) + " / " + std::to_string(ui.building_page_count) +
                                     "   [ ]";
            const Vector2 page_size = measure(g_fonts.sans, page, 10.5f, 0.3f);
            draw_text(g_fonts.sans, page, Vector2{px + (pw - page_size.x) * 0.5f, py + ui.province_panel.height - 30.0f}, 10.5f,
                      kSandDim, 0.3f);
        }
    } else {
        const bool retrain_tab = tab == 3;
        if (army_index >= 0) {
            const Army& army = world.armies[static_cast<std::size_t>(army_index)];
            draw_ui_icon(UiIcon::Recruit, Vector2{px + 22.0f, content_y + 8.0f}, 14.0f, kAmber);
            std::string header = army.name + "  -  " + std::to_string(army.strength) + " companies  -  " + army.general;
            if (army.strength >= kMaxArmyStrength) {
                header += "  (full)";
            }
            draw_text(g_fonts.sans, header, Vector2{px + 34.0f, content_y + 1.0f}, 12.0f, kSand, 0.3f);
            const float unit_card_h = ui.unit_cards[0].height > 0.0f ? ui.unit_cards[0].height : 0.0f;
            (void)unit_card_h;
            for (int slot = 0; slot < 4; ++slot) {
                const int type = ui.unit_page * 4 + slot;
                if (type >= static_cast<int>(world.company_defs.size())) {
                    continue;
                }
                const Rectangle card = ui.unit_cards[slot];
                const int count = type < static_cast<int>(army.companies.size()) ? army.companies[static_cast<std::size_t>(type)] : 0;
                const bool hovered = point_in(card, mouse);
                draw_panel(card, Color{28, 21, 15, 235}, hovered ? kAmberBright : Fade(kAmber, 0.55f), 0.08f);
                const Rectangle art{card.x + 4.0f, card.y + 4.0f, card.width - 8.0f, card.height - 8.0f};
                draw_unit_card(company_battle_type(world, type), art, hovered ? kAmberBright : Fade(kAmber, 0.45f),
                               count > 0 || !retrain_tab ? 1.0f : 0.55f);
                if (!retrain_tab) {
                    const Rectangle button = ui.recruit_buttons[slot];
                    const int cost = ui.recruit_costs[slot];
                    const bool can_here = owned_here && recruitment_enabled_at(world, selected, player);
                    const bool affordable = world.factions[static_cast<std::size_t>(player)].treasury >= cost;
                    const bool enabled = can_here && affordable && army.strength < kMaxArmyStrength;
                    const bool button_hovered = enabled && point_in(button, mouse);
                    draw_ui_label_button(button, UiIcon::Coin, "RECRUIT " + std::to_string(cost), button_hovered, enabled);
                }
            }
            if (retrain_tab) {
                const bool standard = army.companies == default_composition(army.strength, world.company_defs);
                const bool enabled = !standard && owned_here && recruitment_enabled_at(world, selected, player) &&
                                     world.factions[static_cast<std::size_t>(player)].treasury >= kRetrainCost;
                draw_ui_label_button(ui.retrain_button, UiIcon::Retrain,
                                     standard ? std::string("STANDARD ROSTER") : "RETRAIN  " + std::to_string(kRetrainCost),
                                     enabled && point_in(ui.retrain_button, mouse), enabled, true);
            } else if (ui.show_muster_button) {
                draw_ui_label_button(ui.muster_button, UiIcon::Recruit, "MUSTER  " + std::to_string(kMusterCost),
                                     point_in(ui.muster_button, mouse), true);
            }
            if (ui.show_army_button) {
                draw_ui_label_button(ui.army_button, UiIcon::Roster, "SELECT ARMY", point_in(ui.army_button, mouse), true);
            }
            if (ui.unit_page_count > 1) {
                const std::string page = "PAGE " + std::to_string(ui.unit_page + 1) + " / " + std::to_string(ui.unit_page_count) +
                                         "   [ ]";
                const Vector2 page_size = measure(g_fonts.sans, page, 10.5f, 0.3f);
            draw_text(g_fonts.sans, page, Vector2{px + (pw - page_size.x) * 0.5f, py + ui.province_panel.height - 30.0f}, 10.5f,
                      kSandDim, 0.3f);
            }
        } else {
            draw_text_centered(g_fonts.sans, "No army is standing in this province.", px + pw * 0.5f, content_y + 80.0f, 14.0f,
                               kSandDim, 0.3f);
            if (!retrain_tab && ui.show_muster_button) {
                draw_ui_label_button(ui.muster_button, UiIcon::Recruit, "MUSTER  " + std::to_string(kMusterCost),
                                     point_in(ui.muster_button, mouse), true);
            }
        }
    }
}


bool run_unit_detail_overlay(const World& world, int type, int province, int army_index) {
    if (type < 0 || type >= static_cast<int>(world.company_defs.size())) {
        return false;
    }
    const CompanyDef& def = world.company_defs[static_cast<std::size_t>(type)];
    int count = 0;
    std::string army_name = "No army";
    int strength = 0;
    if (army_index >= 0 && army_index < static_cast<int>(world.armies.size())) {
        const Army& army = world.armies[static_cast<std::size_t>(army_index)];
        army_name = army.name;
        strength = army.strength;
        count = type < static_cast<int>(army.companies.size()) ? army.companies[static_cast<std::size_t>(type)] : 0;
    }
    bool first_frame = true;
    bool closed_by_click = false;
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) ||
                             IsKeyPressed(KEY_SPACE))) {
            break;
        }
        first_frame = false;
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const float panel_w = std::min(960.0f, static_cast<float>(width) - 40.0f);
        const float panel_h = std::min(680.0f, static_cast<float>(height) - 40.0f);
        const Rectangle panel{static_cast<float>(width) * 0.5f - panel_w * 0.5f,
                              static_cast<float>(height) * 0.5f - panel_h * 0.5f, panel_w, panel_h};
        const bool compact = panel_h < 600.0f;
        const Rectangle close_button{panel.x + panel.width - 168.0f, panel.y + panel.height - 44.0f, 138.0f, 28.0f};
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && point_in(close_button, mouse)) {
            play_click();
            closed_by_click = true;
            break;
        }
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        DrawRectangle(0, 0, width, height, Color{4, 7, 8, 214});
        // A light parchment scroll with wooden rollers, deliberately unlike
        // the dark settlement panel: this is the "read the unit" screen.
        draw_parchment_panel(panel);
        DrawRectangleRounded(Rectangle{panel.x - 14.0f, panel.y - 10.0f, panel.width + 28.0f, 22.0f}, 0.5f, 10, kSepiaInk);
        DrawRectangleRounded(Rectangle{panel.x - 14.0f, panel.y - 10.0f, panel.width + 28.0f, 16.0f}, 0.5f, 10, Color{84, 58, 35, 255});
        DrawRectangleRounded(Rectangle{panel.x - 14.0f, panel.y + panel.height - 10.0f, panel.width + 28.0f, 22.0f}, 0.5f, 10, kSepiaInk);
        DrawRectangleRounded(Rectangle{panel.x - 14.0f, panel.y + panel.height - 10.0f, panel.width + 28.0f, 16.0f}, 0.5f, 10, Color{84, 58, 35, 255});
        draw_text_centered(g_fonts.serif, def.name + " Company", panel.x + panel.width * 0.5f, panel.y + (compact ? 12.0f : 20.0f),
                           compact ? 29.0f : 36.0f, kSepiaInk, 0.6f);
        draw_text_centered(g_fonts.sans, def.unit_name + "  -  " + army_name, panel.x + panel.width * 0.5f,
                           panel.y + (compact ? 48.0f : 64.0f), 13.0f, kSepiaDim, 0.4f);
        draw_ornamental_divider(panel.x + panel.width * 0.5f, panel.y + (compact ? 68.0f : 88.0f),
                                std::min(560.0f, panel.width - 120.0f));
        const float image_top = panel.y + (compact ? 82.0f : 106.0f);
        const float image_h = panel_h - (compact ? 196.0f : 232.0f);
        const float image_w = std::min(340.0f, image_h * 0.70f);
        const Rectangle image_frame{panel.x + 38.0f, image_top, image_w, image_h};
        DrawRectangleRec(image_frame, Color{22, 16, 11, 255});
        draw_unit_card(company_battle_type(world, type), Rectangle{image_frame.x + 5.0f, image_frame.y + 5.0f,
                                                                  image_frame.width - 10.0f, image_frame.height - 10.0f},
                       Fade(kSepiaGold, 0.9f));
        DrawRectangleLinesEx(image_frame, 2.0f, kSepiaGold);

        const float col_x = image_frame.x + image_frame.width + 38.0f;
        const float col_w = panel.x + panel.width - col_x - 38.0f;
        draw_text(g_fonts.serif, "Company details", Vector2{col_x, image_top + 2.0f}, 19.0f, kSepiaInk, 0.4f);
        const std::vector<std::pair<std::string, std::string>> rows = {
            {"Soldiers", std::to_string(count * 10) + "  (" + std::to_string(count) + " companies in this army)"},
            {"Army strength", std::to_string(strength) + " companies"},
            {"Recruit cost", std::to_string(def.recruit_cost) + " gold per company"},
            {"Melee attack", format_stat(def.melee_dps)},
            {"Missile attack", format_stat(def.ranged_dps)},
            {"Range", format_stat(def.range)},
            {"Morale", std::to_string(static_cast<int>(std::lround(def.morale)))},
            {"Speed", format_stat(def.speed)},
            {"Charge bonus", format_stat(def.charge)},
            {"Battle type", def.battle_type},
        };
        float row_y = image_top + 38.0f;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if ((i % 2) == 0) {
                DrawRectangleRec(Rectangle{col_x - 6.0f, row_y - 2.0f, col_w + 12.0f, 25.0f}, Fade(kSepiaGold, 0.16f));
            }
            draw_text(g_fonts.sans_bold, rows[i].first, Vector2{col_x, row_y}, 14.5f, kSepiaInk, 0.3f);
            const Vector2 value_size = measure(g_fonts.sans, rows[i].second, 14.5f, 0.2f);
            draw_text(g_fonts.sans, rows[i].second, Vector2{panel.x + panel.width - 40.0f - value_size.x, row_y}, 14.5f,
                      kSepiaInk, 0.2f);
            row_y += 29.0f;
        }
        const float desc_y = row_y + 12.0f;
        draw_text(g_fonts.serif, "Description", Vector2{col_x, desc_y}, 18.0f, kSepiaInk, 0.4f);
        const std::string text = def.description.empty()
            ? "A company of " + def.name + " serving in the Italian wars. Its qualities are set by the campaign's data."
            : def.description;
        draw_wrapped_text(g_fonts.sans, text, Vector2{col_x, desc_y + 30.0f}, col_w, 14.0f, kSepiaInk, 0.25f, 4.0f);
        draw_text(g_fonts.sans, "Click CLOSE, Esc or Enter to return", Vector2{panel.x + 40.0f, panel.y + panel.height - 38.0f},
                  11.0f, kSepiaDim, 0.3f);
        draw_ui_label_button(close_button, UiIcon::Scroll, "CLOSE", point_in(close_button, mouse), true);
        EndDrawing();
    }
    return closed_by_click;
}

bool run_shortcuts_overlay() {
    struct ShortcutRow {
        const char* key;
        const char* text;
    };
    static const ShortcutRow rows[] = {
        {"Left click", "Select a province, settlement, army or tile; click an enemy to attack"},
        {"Left click", "With an army selected, click a land tile to march; a neighbouring region is always reachable"},
        {"Right drag", "Orbit the campaign camera"},
        {"Mouse wheel", "Zoom the campaign camera in and out"},
        {"W A S D", "Pan the campaign camera (arrow keys also pan)"},
        {"1 2 3 4", "Settlement tabs: Build, Recruit, Repair, Retrain"},
        {"[  ]", "Previous / next page of building or unit cards"},
        {"B", "Open the full building works catalogue for the selected province"},
        {"C", "Open the family tree"},
        {"V", "Open the faction map and campaign legend"},
        {"R", "Inspect the selected army roster"},
        {"F5 / F9", "Save / load the campaign"},
        {"F1", "Open or close this scroll"},
        {"F", "Fight the current battle"},
        {"A", "Auto-resolve the current battle"},
        {"B / S", "Bombard walls / begin a siege, when offered"},
        {"Esc", "Cancel the current order, close an overlay or leave a battle"},
        {"M", "Mute or unmute music and sound"},
        {"Hourglass", "End Turn (compact dark button, bottom-right): finish the season; the AI powers then take their moves"},
        {"Heraldic crests", "Each power has a crest; beyond the four base crests a monogram is used"},
        {"Settlement tabs", "Build lists the whole building catalogue (new builds and upgrades); Repair lists built buildings and fortifications below full strength"},
        {"Recruit / Retrain", "Recruit adds a company to the selected army; Retrain rebalances it to the standard companies for its strength (25 gold)"},
    };
    const int row_count = static_cast<int>(sizeof(rows) / sizeof(rows[0]));
    int scroll = 0;
    bool first_frame = true;
    bool closed_by_click = false;
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame && (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER))) {
            break;
        }
        first_frame = false;
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            scroll -= static_cast<int>(wheel * 2.0f);
        }
        if (IsKeyPressed(KEY_UP)) scroll -= 1;
        if (IsKeyPressed(KEY_DOWN)) scroll += 1;
        const float panel_w = std::min(900.0f, static_cast<float>(width) - 40.0f);
        const float panel_h = std::min(620.0f, static_cast<float>(height) - 40.0f);
        const Rectangle panel{static_cast<float>(width) * 0.5f - panel_w * 0.5f,
                              static_cast<float>(height) * 0.5f - panel_h * 0.5f, panel_w, panel_h};
        const bool compact = panel_h < 560.0f;
        const float list_top = panel.y + (compact ? 78.0f : 104.0f);
        const float list_bottom = panel.y + panel.height - 48.0f;
        const float row_h = compact ? 26.0f : 29.0f;
        const int visible = std::max(1, static_cast<int>((list_bottom - list_top) / row_h));
        scroll = std::clamp(scroll, 0, std::max(0, row_count - visible));
        const Rectangle close_button{panel.x + panel.width - 156.0f, panel.y + panel.height - 40.0f, 132.0f, 26.0f};
        const Rectangle scroll_track{panel.x + panel.width - 30.0f, list_top, 12.0f, list_bottom - list_top};
        if (row_count > visible && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && point_in(scroll_track, mouse)) {
            const float t = std::clamp((mouse.y - list_top) / std::max(1.0f, list_bottom - list_top), 0.0f, 1.0f);
            scroll = static_cast<int>(std::lround(t * static_cast<float>(std::max(0, row_count - visible))));
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && point_in(close_button, mouse)) {
            play_click();
            closed_by_click = true;
            break;
        }
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        DrawRectangle(0, 0, width, height, Color{4, 7, 8, 214});
        draw_wood_panel(panel, kOldGold, true, 52.0f, 0.22f);
        draw_text_centered_shadow(g_fonts.display, "FIELD MANUAL", static_cast<float>(width) * 0.5f,
                                  panel.y + (compact ? 12.0f : 18.0f), compact ? 28.0f : 38.0f, kSand, 2.0f, 2.0f);
        draw_text_centered(g_fonts.sans, "Keyboard and campaign controls  -  wheel, Up / Down or the bar scrolls  -  F1 or Esc closes",
                           static_cast<float>(width) * 0.5f, panel.y + (compact ? 48.0f : 64.0f), 12.5f, kSandDim, 0.4f);
        draw_ornamental_divider(static_cast<float>(width) * 0.5f, panel.y + (compact ? 66.0f : 82.0f), std::min(520.0f, panel.width - 120.0f));
        for (int i = 0; i < visible; ++i) {
            const int row = scroll + i;
            if (row >= row_count) {
                break;
            }
            const float y = list_top + static_cast<float>(i) * row_h;
            if ((i % 2) == 0) {
                DrawRectangleRec(Rectangle{panel.x + 36.0f, y - 2.0f, panel.width - 72.0f, row_h - 2.0f},
                                 Fade(Color{18, 13, 9, 255}, 0.38f));
            }
            const Vector2 key_size = measure(g_fonts.sans_bold, rows[row].key, 11.0f, 0.4f);
            const Rectangle key_rect{panel.x + 52.0f, y + (row_h - 22.0f) * 0.5f, std::max(84.0f, key_size.x + 20.0f), 22.0f};
            DrawRectangleRounded(key_rect, 0.22f, 6, Color{48, 36, 22, 255});
            DrawRectangleRoundedLinesEx(key_rect, 0.22f, 6, 1.0f, Fade(kAmber, 0.75f));
            draw_text_centered(g_fonts.sans_bold, rows[row].key, key_rect.x + key_rect.width * 0.5f,
                               key_rect.y + (key_rect.height - key_size.y) * 0.5f, 11.0f, kAmberBright, 0.4f);
            const float text_x = std::max(key_rect.x + key_rect.width + 18.0f, panel.x + 180.0f);
            draw_text(g_fonts.sans, rows[row].text, Vector2{text_x, y + (row_h - 16.0f) * 0.5f}, 12.5f, kSand, 0.25f);
        }
        if (row_count > visible) {
            const Rectangle track{panel.x + panel.width - 30.0f, list_top, 12.0f, list_bottom - list_top};
            DrawRectangleRounded(track, 0.5f, 6, Color{20, 15, 10, 220});
            const float thumb_h = std::max(28.0f, track.height * static_cast<float>(visible) / static_cast<float>(row_count));
            const float thumb_y = track.y + (track.height - thumb_h) * static_cast<float>(scroll) /
                                                static_cast<float>(std::max(1, row_count - visible));
            DrawRectangleRounded(Rectangle{track.x + 2.0f, thumb_y, track.width - 4.0f, thumb_h}, 0.5f, 6, Fade(kAmber, 0.85f));
            draw_text(g_fonts.sans, std::to_string(scroll + 1) + " - " + std::to_string(std::min(row_count, scroll + visible)) +
                       " of " + std::to_string(row_count), Vector2{panel.x + 24.0f, panel.y + panel.height - 30.0f}, 11.0f,
                       kSandDim, 0.3f);
        }
        draw_ui_label_button(close_button, UiIcon::Scroll, "CLOSE  (ESC)", point_in(close_button, mouse), true);
        EndDrawing();
    }
    return closed_by_click;
}

void draw_province_panel(const World& world, const UiState& ui, int selected, int selected_army) {
    if (!ui.show_province_panel || selected < 0 || selected >= static_cast<int>(world.provinces.size())) {
        return;
    }
    const Province& province = world.provinces[static_cast<std::size_t>(selected)];
    const Faction& owner = world.factions[static_cast<std::size_t>(province.owner)];
    const Color owner_color = to_color(owner.color);

    draw_parchment_panel(ui.province_panel);
    DrawRectangle(ui.province_panel.x + 2.0f, ui.province_panel.y + 2.0f, 6.0f, ui.province_panel.height - 4.0f, owner_color);
    DrawRectangle(ui.province_panel.x + 8.0f, ui.province_panel.y + 2.0f, 1.0f, ui.province_panel.height - 4.0f,
                  Fade(kSepiaInk, 0.55f));

    const float x = ui.province_panel.x + 24.0f;
    const float y = ui.province_panel.y + 12.0f;
    draw_text(g_fonts.sans_bold, province.name, Vector2{x, y}, 12.0f, kSepiaDim, 1.6f);
    draw_text(g_fonts.serif, province.settlement, Vector2{x, y + 15.0f}, 34.0f, kSepiaInk, 0.3f);

    const std::string owner_label = owner.name;
    const Vector2 owner_size = measure(g_fonts.sans, owner_label, 16.0f, 0.3f);
    const Rectangle owner_pill{ui.province_panel.x + ui.province_panel.width - owner_size.x - 48.0f, y + 9.0f,
                               owner_size.x + 32.0f, 32.0f};
    DrawRectangleRounded(owner_pill, 0.5f, 8, kWalnut);
    DrawRectangleRoundedLinesEx(owner_pill, 0.5f, 8, 1.2f, mix_color(owner_color, kOldGold, 0.35f));
    DrawCircleV(Vector2{owner_pill.x + 12.0f, owner_pill.y + 16.0f}, 4.5f, owner_color);
    draw_text(g_fonts.sans, owner_label, Vector2{owner_pill.x + 23.0f, owner_pill.y + 5.0f}, 16.0f, kSand, 0.3f);

    draw_ornamental_divider(ui.province_panel.x + ui.province_panel.width * 0.5f, ui.province_panel.y + 66.0f,
                            ui.province_panel.width - 78.0f);

    const float stat_y = ui.province_panel.y + 83.0f;
    auto stat = [&](float at_x, const std::string& label, const std::string& value, Color color) {
        draw_text(g_fonts.sans_bold, label, Vector2{at_x, stat_y}, 12.0f, kSepiaDim, 1.1f);
        draw_text(g_fonts.sans_bold, value, Vector2{at_x, stat_y + 17.0f}, 25.0f, color, 0.2f);
    };
    stat(x, "INCOME", "+" + std::to_string(province.income), kSepiaGold);
    stat(x + 96.0f, "GARRISON", std::to_string(province.garrison), kSepiaInk);
    stat(x + 204.0f, "STATUS", province.capital ? "CAPITAL" : "PROVINCE", kSepiaGold);

    const Army* army = nullptr;
    const int army_index = army_in_province_for_ui(world, selected, selected_army);
    if (army_index >= 0) {
        army = &world.armies[static_cast<std::size_t>(army_index)];
    }
    if (army != nullptr) {
        const bool is_selected = army_index == selected_army;
        std::string line = (is_selected ? "Selected: " : "Army: ") + army->name + "  -  " +
                           std::to_string(army->strength) + "  |  moves " + std::to_string(army->movement);
        if (army->siege_target >= 0 && army->siege_target < static_cast<int>(world.provinces.size())) {
            line += "  |  Siege: " + world.provinces[static_cast<std::size_t>(army->siege_target)].name;
        }
        draw_text(g_fonts.sans, line, Vector2{x, ui.province_panel.y + 133.0f}, army->siege_target >= 0 ? 15.0f : 16.0f,
                  is_selected ? kSepiaGold : kSepiaDim, 0.2f);
        if (army != nullptr) {
            const std::string general_line = "General: " + army->general + "  -  Command " +
                                             std::to_string(effective_command(world, *army));
            draw_text(g_fonts.sans, general_line, Vector2{x, ui.province_panel.y + 152.0f}, 14.5f, kSepiaGold, 0.2f);
            const std::string traits = army->traits.empty() ? "none" : join_names(army->traits, ", ");
            const std::string ancillaries = army->ancillaries.empty() ? "none" : join_names(army->ancillaries, ", ");
            draw_text(g_fonts.sans, "Traits: " + traits, Vector2{x, ui.province_panel.y + 171.0f}, 13.5f,
                      kSepiaDim, 0.2f);
            draw_text(g_fonts.sans, "Ancillaries: " + ancillaries, Vector2{x, ui.province_panel.y + 189.0f}, 13.5f,
                      kSepiaDim, 0.2f);
            std::string companies = "Companies: ";
            for (int i = 0; i < static_cast<int>(world.company_defs.size()); ++i) {
                if (i != 0) {
                    companies += ", ";
                }
                companies += std::string(company_name(world, i)) + " " +
                             std::to_string(army->companies[static_cast<std::size_t>(i)]);
            }
            {
                const float max_width = ui.province_panel.width - 48.0f;
                auto fits = [&](const std::string& value) { return measure(g_fonts.sans, value, 13.0f, 0.2f).x <= max_width; };
                if (!fits(companies)) {
                    std::string clipped = companies;
                    while (clipped.size() > 4 && !fits(clipped + "...")) {
                        clipped.pop_back();
                    }
                    companies = clipped + "...";
                }
            }
            draw_text(g_fonts.sans, companies, Vector2{x, ui.province_panel.y + 207.0f}, 13.0f, kSepiaDim, 0.2f);
        }
    } else {
        draw_text(g_fonts.sans, "No army in the field", Vector2{x, ui.province_panel.y + 133.0f}, 16.0f, kSepiaDim, 0.2f);
    }
    std::string buildings = "Buildings: ";
    for (int type = 0; type < static_cast<int>(world.building_defs.size()); ++type) {
        if (type > 0) {
            buildings += ", ";
        }
        buildings += world.building_defs[static_cast<std::size_t>(type)].name + " " +
                     std::to_string(building_level(world, province, type));
    }
    if (province.build_type >= 0) {
        buildings += "  |  " + std::string(building_name(world, province.build_type)) + " " +
                     std::to_string(province.build_target) + " (" + std::to_string(province.build_turns) + "t)";
    }
    if (!province.river.empty()) {
        buildings += "  |  River " + province.river + " (+1 def)";
    }
    {
        // The panel is 418 wide; fit a large catalogue by ellipsizing the line
        // rather than letting it draw beyond the parchment.
        const float max_width = ui.province_panel.width - 48.0f;
        auto fits = [&](const std::string& value) { return measure(g_fonts.sans, value, 13.0f, 0.2f).x <= max_width; };
        if (!fits(buildings)) {
            std::string clipped = buildings;
            while (clipped.size() > 4 && !fits(clipped + "...")) {
                clipped.pop_back();
            }
            buildings = clipped + "...";
        }
    }
    draw_text(g_fonts.sans, buildings, Vector2{x, ui.province_panel.y + 225.0f},
              fit_text_size(g_fonts.sans, buildings, 13.0f, ui.province_panel.width - 48.0f, 0.2f, 10.0f),
              kSepiaDim, 0.2f);
}

void draw_province_actions(const World& world, const UiState& ui, Vector2 mouse) {
    if (ui.show_army_button) {
        draw_action_button(ui.army_button, "SELECT ARMY", point_in(ui.army_button, mouse), false);
    }
    if (ui.show_muster_button) {
        draw_action_button(ui.muster_button, "MUSTER  -" + std::to_string(kMusterCost), point_in(ui.muster_button, mouse), true);
    }
    if (ui.show_recruit_row) {
        for (int i = 0; i < 4; ++i) {
            const int type = ui.recruit_page * 4 + i;
            if (type >= static_cast<int>(world.company_defs.size())) {
                break;
            }
            const std::string recruit_label = world.company_defs[static_cast<std::size_t>(type)].short_name + " " +
                                              std::to_string(ui.recruit_costs[i]);
            const float recruit_size = fit_text_size(g_fonts.sans_bold, recruit_label, 15.0f,
                                                     ui.recruit_buttons[i].width - 12.0f, 0.2f, 8.0f);
            draw_action_button(ui.recruit_buttons[i], recruit_label, point_in(ui.recruit_buttons[i], mouse), false,
                               recruit_size);
        }
        if (ui.recruit_page_count > 1) {
            draw_text(g_fonts.sans_bold,
                      "COMPANY PAGE " + std::to_string(ui.recruit_page + 1) + "/" +
                          std::to_string(ui.recruit_page_count) + "   [ ]",
                      Vector2{ui.recruit_buttons[0].x, ui.recruit_buttons[0].y - 18.0f}, 11.5f, kSepiaInk, 0.4f);
        }
    }
}

void draw_controls_hint(float width, float height) {
    if (width < 1280) {
        return;
    }
    const std::string hint = "Click your army tile   |   Click a destination to march / attack   |   RMB drag orbit   |   Wheel zoom   |   WASD pan   |   B build   |   C family   |   V map   |   R roster   |   F5 save   |   F9 load   |   M mute";
    const Vector2 size = measure(g_fonts.sans, hint, 12.0f, 0.4f);
    const float x = width * 0.5f - size.x * 0.5f;
    const float y = height - 28.0f;
    const Rectangle bar{x - 14.0f, y - 7.0f, size.x + 28.0f, 26.0f};
    draw_texture_rect(bar, g_art.wood, Color{20, 15, 11, 220}, Color{255, 245, 230, 255});
    DrawRectangleRec(bar, Fade(Color{5, 8, 9, 255}, 0.30f));
    DrawRectangleLinesEx(bar, 1.0f, Fade(kOldGold, 0.55f));
    draw_text(g_fonts.sans, hint, Vector2{x, y}, 13.5f, Fade(kSand, 0.95f), 0.4f);
}

void draw_toast(const std::string& text, float alpha) {
    if (alpha <= 0.0f || text.empty()) {
        return;
    }
    const float width = static_cast<float>(GetScreenWidth());
    const Vector2 size = measure(g_fonts.sans_bold, text, 15.0f, 0.5f);
    Rectangle rect{width * 0.5f - size.x * 0.5f - 24.0f, 92.0f, size.x + 48.0f, 42.0f};
    draw_texture_rect(rect, g_art.wood, Color{20, 15, 11, 238}, Color{255, 245, 230, 255});
    DrawRectangleRec(rect, Fade(Color{5, 8, 9, 255}, 0.25f * alpha));
    DrawRectangleLinesEx(rect, 1.5f, Fade(kOldGold, 0.85f * alpha));
    DrawRectangleLinesEx(Rectangle{rect.x + 4.0f, rect.y + 4.0f, rect.width - 8.0f, rect.height - 8.0f}, 1.0f,
                         Fade(kOldGold, 0.30f * alpha));
    draw_text(g_fonts.sans_bold, text, Vector2{rect.x + 24.0f, rect.y + 12.0f}, 15.0f, Fade(kSand, alpha), 0.6f);
}

void draw_game_over(const World& world, const UiState& ui, Vector2 mouse) {
    if (!ui.game_over) {
        return;
    }
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const bool victory = world.result == GameResult::Victory;
    const Color accent = victory ? kAmberBright : Color{214, 98, 74, 255};

    DrawRectangle(0, 0, width, height, Color{4, 7, 8, 196});
    const Rectangle panel{static_cast<float>(width) * 0.5f - 390.0f, static_cast<float>(height) * 0.5f - 190.0f, 780.0f, 300.0f};
    draw_wood_panel(panel, accent, true, 56.0f, 0.24f);
    DrawRectangle(panel.x + 24.0f, panel.y + 3.0f, panel.width - 48.0f, 2.0f, accent);

    draw_text_centered(g_fonts.sans_bold, "THE ITALIAN WARS", static_cast<float>(width) * 0.5f, panel.y + 27.0f, 16.0f, kSandDim, 2.4f);
    draw_text_centered_shadow(g_fonts.display, victory ? "VICTORY" : "DEFEAT", static_cast<float>(width) * 0.5f, panel.y + 62.0f, 64.0f, accent, 3.4f, 2.0f);
    draw_ornamental_divider(static_cast<float>(width) * 0.5f, panel.y + 136.0f, 420.0f);
    draw_text_centered(g_fonts.sans_bold, std::to_string(world.year) + "  -  " + season_name(world.season),
                       static_cast<float>(width) * 0.5f, panel.y + 154.0f, 16.0f, kSandDim, 0.8f);
    draw_text_centered(g_fonts.sans, world.result_reason, static_cast<float>(width) * 0.5f, panel.y + 186.0f, 19.0f, kSand, 0.3f);
    draw_action_button(ui.restart_button, "NEW CAMPAIGN", point_in(ui.restart_button, mouse), true);
}



bool character_is_family_root(const Character& character) {
    return character.father_id < 0 && character.mother_id < 0 && (character.can_command || !character.children.empty());
}

void draw_family_node(Rectangle rect, const Character& member, int age, bool commander, const std::string& army_name) {
    const float dim = member.alive ? 1.0f : 0.52f;
    DrawRectangleRec(rect, commander ? Color{247, 230, 190, 255} : Fade(kVellum, dim));
    DrawRectangleLinesEx(rect, commander ? 2.0f : 1.0f,
                         commander ? kAmberBright : Fade(kSepiaGold, member.alive ? 1.0f : 0.55f));
    if (commander) {
        DrawRectangleLinesEx(Rectangle{rect.x + 3.0f, rect.y + 3.0f, rect.width - 6.0f, rect.height - 6.0f}, 1.0f,
                             Fade(kSepiaGold, 0.65f));
    }
    const bool compact = rect.height < 70.0f;
    const float portrait_w = compact ? 30.0f : 40.0f;
    const float portrait_h = compact ? 38.0f : 51.0f;
    draw_character_portrait(member, Rectangle{rect.x + 6.0f, rect.y + (compact ? 7.0f : 9.0f), portrait_w, portrait_h},
                            commander ? kAmberBright : Fade(kSepiaGold, 0.9f));
    const float text_x = rect.x + (compact ? 43.0f : 54.0f);
    const float name_size = fit_text_size(g_fonts.sans_bold, member.name, compact ? 13.0f : 16.5f,
                                          rect.width - (text_x - rect.x) - 6.0f, 0.2f, 8.5f);
    const float detail_size = compact ? 10.0f : 13.0f;
    const float small_size = compact ? 9.0f : 11.0f;
    draw_text(g_fonts.sans_bold, member.name, Vector2{text_x, rect.y + (compact ? 5.0f : 6.0f)}, name_size,
              Fade(kSepiaInk, dim), 0.2f);
    std::string second;
    if (!member.alive) {
        second = "Died " + std::to_string(member.death_year);
    } else {
        second = "Age " + std::to_string(age);
        if (member.can_command) {
            second += "  -  Command " + std::to_string(member.command);
        }
    }
    draw_text(g_fonts.sans, second, Vector2{text_x, rect.y + (compact ? 21.0f : 28.0f)}, detail_size,
              Fade(kSepiaDim, dim), 0.2f);
    const bool eligible = member.alive && !member.female && member.can_command && age >= 18;
    if (commander) {
        draw_text(g_fonts.sans, army_name, Vector2{text_x, rect.y + (compact ? 36.0f : 50.0f)}, small_size,
                  kSepiaGold, 0.2f);
    } else if (eligible) {
        draw_text(g_fonts.sans, "available", Vector2{text_x, rect.y + (compact ? 36.0f : 50.0f)}, small_size,
                  Fade(kSepiaDim, 0.8f), 0.2f);
    }
}

void draw_family_overlay(const World& world, int selected_faction, int power_page) {
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, width, height, Color{4, 7, 8, 214});
    const float panel_w = std::min(static_cast<float>(width) - 80.0f, 1380.0f);
    const float panel_h = std::min(static_cast<float>(height) - 90.0f, 790.0f);
    const Rectangle panel{(static_cast<float>(width) - panel_w) * 0.5f, (static_cast<float>(height) - panel_h) * 0.5f,
                          panel_w, panel_h};
    draw_wood_panel(panel, kOldGold, true, 58.0f, 0.22f);
    const bool compact = panel_h < 650.0f;
    draw_text_centered_shadow(g_fonts.display,
                              world.map_id == "italy_1508" ? "THE FAMILY TREES OF ITALY" : "THE FAMILY TREES",
                              static_cast<float>(width) * 0.5f, panel.y + (compact ? 14.0f : 20.0f),
                              compact ? 29.0f : 38.0f, kSand, 2.0f, 2.0f);
    const std::string subtitle = world.factions[static_cast<std::size_t>(selected_faction)].name + "  -  " +
                                 std::to_string(world.year);
    draw_text_centered(g_fonts.sans, subtitle, static_cast<float>(width) * 0.5f,
                       panel.y + (compact ? 50.0f : 66.0f), compact ? 16.0f : 19.0f, kAmber, 0.8f);

    // Tabs: up to eight powers per page, 1-8 within the page; [ ] / Left /
    // Right page through larger catalogues.
    const int family_power_count = std::max(1, static_cast<int>(world.factions.size()));
    const int family_page_count = std::max(1, (family_power_count + 7) / 8);
    const int family_page = std::clamp(power_page, 0, family_page_count - 1);
    const int first_power = family_page * 8;
    const int page_powers = std::min(8, family_power_count - first_power);
    const float tab_y = panel.y + (compact ? 75.0f : 96.0f);
    const float tab_width = (panel.width - 120.0f) / static_cast<float>(page_powers);
    for (int slot = 0; slot < page_powers; ++slot) {
        const int i = first_power + slot;
        const float center_x = panel.x + 60.0f + tab_width * (static_cast<float>(slot) + 0.5f);
        const std::string label = std::to_string(slot + 1) + "  " + world.factions[static_cast<std::size_t>(i)].name;
        const bool active = i == selected_faction;
        const float label_size = fit_text_size(g_fonts.sans_bold, label, compact ? 15.0f : 18.0f,
                                               tab_width - 14.0f, 1.0f, 8.0f);
        draw_text_centered(g_fonts.sans_bold, label, center_x, tab_y, label_size,
                           active ? kAmberBright : Fade(kSand, 0.65f), 1.0f);
        if (active) {
            const float line_half = std::min(46.0f, tab_width * 0.38f);
            DrawLineEx(Vector2{center_x - line_half, tab_y + (compact ? 20.0f : 24.0f)},
                       Vector2{center_x + line_half, tab_y + (compact ? 20.0f : 24.0f)}, 2.0f, kAmberBright);
        }
    }

    const float content_x = panel.x + 40.0f;
    const float content_y = panel.y + (compact ? 108.0f : 138.0f);
    const float content_w = panel.width - 80.0f;
    const float content_h = panel.height - (compact ? 142.0f : 178.0f);
    std::vector<const Character*> roots;
    for (const Character& member : world.characters) {
        if (member.faction == selected_faction && character_is_family_root(member)) {
            roots.push_back(&member);
        }
    }
    const int columns = 2;
    const int rows = std::max(1, (static_cast<int>(roots.size()) + columns - 1) / columns);
    const float cell_w = content_w / static_cast<float>(columns);
    const float cell_h = content_h / static_cast<float>(rows);
    const float node_h = compact ? 54.0f : 76.0f;
    const float node_w = std::min(290.0f, (cell_w - 48.0f) * 0.5f);
    const float gap = 20.0f;
    const float child_top = node_h + (compact ? 26.0f : 32.0f);
    const float child_row_stride = node_h + (compact ? 6.0f : 10.0f);

    for (int i = 0; i < static_cast<int>(roots.size()); ++i) {
        const Character& root = *roots[static_cast<std::size_t>(i)];
        const int col = i % columns;
        const int row = i / columns;
        const float x0 = content_x + static_cast<float>(col) * cell_w + 12.0f;
        const float y0 = content_y + static_cast<float>(row) * cell_h + 10.0f;
        const Character* spouse = character_by_id(world, root.spouse_id);
        Rectangle root_rect{x0, y0, node_w, node_h};
        Rectangle spouse_rect{x0 + node_w + gap, y0, node_w, node_h};
        std::vector<Rectangle> child_rects;
        for (std::size_t child_index = 0; child_index < root.children.size(); ++child_index) {
            const int child_row = static_cast<int>(child_index / 2);
            const int child_col = static_cast<int>(child_index % 2);
            child_rects.push_back(Rectangle{x0 + static_cast<float>(child_col) * (node_w + 14.0f),
                                            y0 + child_top + static_cast<float>(child_row) * child_row_stride,
                                            node_w, node_h});
        }
        const Color link = Fade(kOldGold, 0.70f);
        if (spouse != nullptr) {
            DrawLineEx(Vector2{root_rect.x + node_w, root_rect.y + node_h * 0.5f},
                       Vector2{spouse_rect.x, spouse_rect.y + node_h * 0.5f}, 1.4f, link);
        }
        if (!child_rects.empty()) {
            const float bus_y = y0 + node_h + (compact ? 13.0f : 16.0f);
            const float root_center = root_rect.x + node_w * 0.5f;
            const float spouse_center = spouse_rect.x + node_w * 0.5f;
            if (spouse != nullptr) {
                DrawLineEx(Vector2{root_center, root_rect.y + node_h}, Vector2{root_center, bus_y}, 1.2f, link);
                DrawLineEx(Vector2{spouse_center, spouse_rect.y + node_h}, Vector2{spouse_center, bus_y}, 1.2f, link);
                DrawLineEx(Vector2{root_center, bus_y}, Vector2{spouse_center, bus_y}, 1.2f, link);
            } else {
                DrawLineEx(Vector2{root_center, root_rect.y + node_h}, Vector2{root_center, bus_y}, 1.2f, link);
            }
            for (const Rectangle& child_rect : child_rects) {
                const float child_center = child_rect.x + node_w * 0.5f;
                DrawLineEx(Vector2{child_center, child_rect.y}, Vector2{child_center, bus_y}, 1.2f, link);
            }
        }
        auto commander_name = [&](const Character& member) {
            for (const Army& army : world.armies) {
                if (army.strength > 0 && army.general_id == member.id) {
                    return army.name;
                }
            }
            return std::string();
        };
        const std::string root_army = commander_name(root);
        draw_family_node(root_rect, root, character_age(world, root), !root_army.empty(), root_army);
        if (spouse != nullptr) {
            const std::string spouse_army = commander_name(*spouse);
            draw_family_node(spouse_rect, *spouse, character_age(world, *spouse), !spouse_army.empty(), spouse_army);
        }
        for (std::size_t child_index = 0; child_index < root.children.size(); ++child_index) {
            const Character* child = character_by_id(world, root.children[child_index]);
            if (child == nullptr) {
                continue;
            }
            const std::string child_army = commander_name(*child);
            draw_family_node(child_rects[child_index], *child, character_age(world, *child), !child_army.empty(),
                             child_army);
        }
    }

    std::string footer = "1-" + std::to_string(page_powers) + " switch power";
    if (family_page_count > 1) {
        footer += "   |   [ ] or Left / Right page " + std::to_string(family_page + 1) + " / " + std::to_string(family_page_count);
    }
    footer += "   |   C or Esc close   |   gold frame = commands an army";
    draw_text_centered(g_fonts.sans, footer, static_cast<float>(width) * 0.5f,
                       panel.y + panel.height - (compact ? 26.0f : 36.0f), compact ? 13.0f : 15.0f, kSandDim, 0.4f);
}

void run_family_overlay(const World& world, int initial_faction) {
    const int family_power_count = std::max(1, static_cast<int>(world.factions.size()));
    const int family_page_count = std::max(1, (family_power_count + 7) / 8);
    int selected = std::clamp(initial_faction, 0, family_power_count - 1);
    int power_page = selected / 8;
    bool first_frame = true;
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame && (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_C))) {
            break;
        }
        const bool had_focus = !first_frame;
        first_frame = false;
        const int family_keys[8] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR,
                                    KEY_FIVE, KEY_SIX, KEY_SEVEN, KEY_EIGHT};
        for (int i = 0; i < 8; ++i) {
            const int power = power_page * 8 + i;
            if (power < family_power_count && IsKeyPressed(family_keys[i])) {
                selected = power;
            }
        }
        if (had_focus && (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_LEFT))) {
            power_page = std::max(0, power_page - 1);
            selected = power_page * 8;
        }
        if (had_focus && (IsKeyPressed(KEY_RIGHT_BRACKET) || IsKeyPressed(KEY_RIGHT))) {
            power_page = std::min(family_page_count - 1, power_page + 1);
            selected = power_page * 8;
        }
        if (selected / 8 != power_page) {
            power_page = selected / 8;
        }
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        draw_family_overlay(world, selected, power_page);
        EndDrawing();
    }
}

void run_army_roster_overlay(const World& world, int army_index) {
    if (army_index < 0 || army_index >= static_cast<int>(world.armies.size())) {
        return;
    }
    const Army& army = world.armies[static_cast<std::size_t>(army_index)];
    const Character* general = army.general_id >= 0 ? character_by_id(world, army.general_id) : nullptr;
    const Faction& faction =
        world.factions[static_cast<std::size_t>(std::clamp(army.faction, 0, static_cast<int>(world.factions.size()) - 1))];
    bool first_frame = true;
    int roster_page = 0;
    const int roster_page_count = std::max(1, (static_cast<int>(world.company_defs.size()) + 3) / 4);
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame && (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ESCAPE))) {
            break;
        }
        first_frame = false;
        if (IsKeyPressed(KEY_LEFT_BRACKET)) {
            roster_page = std::max(0, roster_page - 1);
        }
        if (IsKeyPressed(KEY_RIGHT_BRACKET)) {
            roster_page = std::min(roster_page_count - 1, roster_page + 1);
        }
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        DrawRectangle(0, 0, width, height, Color{4, 7, 8, 214});
        const float panel_w = std::min(static_cast<float>(width) - 80.0f, 1180.0f);
        const float panel_h = std::min(static_cast<float>(height) - 90.0f, 720.0f);
        const Rectangle panel{(static_cast<float>(width) - panel_w) * 0.5f,
                              (static_cast<float>(height) - panel_h) * 0.5f, panel_w, panel_h};
        draw_wood_panel(panel, kOldGold, true, 56.0f, 0.22f);
        draw_text_centered_shadow(g_fonts.display, "THE ARMY ROSTER", static_cast<float>(width) * 0.5f,
                                  panel.y + 18.0f, panel_h < 600.0f ? 30.0f : 38.0f, kSand, 2.0f, 2.0f);
        const std::string subtitle = army.name + "   -   " + faction.name + "   -   " +
                                     std::to_string(army.strength * 10) + " men   -   moves " +
                                     std::to_string(army.movement);
        draw_text_centered(g_fonts.sans, subtitle, static_cast<float>(width) * 0.5f, panel.y + 64.0f,
                           panel_h < 600.0f ? 15.0f : 19.0f, kAmber, 0.7f);

        const float content_y = panel.y + 100.0f;
        const float content_h = panel.height - 152.0f;
        const float left_w = std::clamp(panel.width * 0.27f, 230.0f, 310.0f);
        const Rectangle left_rect{panel.x + 32.0f, content_y, left_w, content_h};
        draw_parchment_panel(left_rect);
        const float portrait_w = std::min(132.0f, left_rect.width - 36.0f);
        const float portrait_h = portrait_w * 1.25f;
        if (general != nullptr) {
            draw_character_portrait(*general, Rectangle{left_rect.x + (left_rect.width - portrait_w) * 0.5f,
                                                        left_rect.y + 16.0f, portrait_w, portrait_h},
                                    Fade(to_color(faction.color), 0.9f));
            const float general_name_size = fit_text_size(g_fonts.serif, general->name,
                                                          left_rect.width < 270.0f ? 19.0f : 24.0f,
                                                          left_rect.width - 32.0f, 0.2f, 9.5f);
            draw_text(g_fonts.serif, general->name, Vector2{left_rect.x + 16.0f, left_rect.y + 24.0f + portrait_h},
                      general_name_size, kSepiaInk, 0.2f);
            draw_text(g_fonts.sans_bold, "General  -  Command " + std::to_string(effective_command(world, army)),
                      Vector2{left_rect.x + 16.0f, left_rect.y + 44.0f + portrait_h},
                      left_rect.width < 270.0f ? 12.5f : 14.5f, kSepiaGold, 0.3f);
        } else {
            DrawRectangleRec(Rectangle{left_rect.x + (left_rect.width - portrait_w) * 0.5f, left_rect.y + 16.0f,
                                       portrait_w, portrait_h}, Color{176, 150, 108, 255});
            draw_text_centered(g_fonts.serif, "?", left_rect.x + left_rect.width * 0.5f,
                               left_rect.y + 16.0f + portrait_h * 0.32f, portrait_h * 0.35f, kSepiaInk);
            draw_text(g_fonts.serif, "No commander", Vector2{left_rect.x + 16.0f, left_rect.y + 24.0f + portrait_h},
                      fit_text_size(g_fonts.serif, "No commander", left_rect.width < 270.0f ? 19.0f : 24.0f,
                                    left_rect.width - 32.0f, 0.2f, 9.5f), kSepiaInk, 0.2f);
        }
        float trait_y = left_rect.y + 70.0f + portrait_h;
        draw_text(g_fonts.sans_bold, "TRAITS", Vector2{left_rect.x + 16.0f, trait_y}, 11.0f, kSepiaDim, 1.2f);
        trait_y += 17.0f;
        if (army.traits.empty()) {
            draw_text(g_fonts.sans, "none", Vector2{left_rect.x + 16.0f, trait_y}, 13.0f, kSepiaDim, 0.2f);
            trait_y += 17.0f;
        } else {
            for (const std::string& trait : army.traits) {
                draw_text(g_fonts.sans, trait, Vector2{left_rect.x + 16.0f, trait_y}, 13.0f, kSepiaDim, 0.2f);
                trait_y += 17.0f;
            }
        }
        trait_y += 6.0f;
        draw_text(g_fonts.sans_bold, "ANCILLARIES", Vector2{left_rect.x + 16.0f, trait_y}, 11.0f, kSepiaDim, 1.2f);
        trait_y += 17.0f;
        if (army.ancillaries.empty()) {
            draw_text(g_fonts.sans, "none", Vector2{left_rect.x + 16.0f, trait_y}, 13.0f, kSepiaDim, 0.2f);
        } else {
            for (const std::string& ancillary : army.ancillaries) {
                draw_text(g_fonts.sans, ancillary, Vector2{left_rect.x + 16.0f, trait_y}, 13.0f, kSepiaDim, 0.2f);
                trait_y += 17.0f;
            }
        }

        const float right_x = left_rect.x + left_w + 24.0f;
        const float right_w = panel.x + panel.width - 32.0f - right_x;
        const float gap = 12.0f;
        const float card_w = (right_w - gap * 3.0f) / 4.0f;
        const float card_h = content_h;
        const int first_company = roster_page * 4;
        const int visible_companies = std::min(4, static_cast<int>(world.company_defs.size()) - first_company);
        for (int slot = 0; slot < visible_companies; ++slot) {
            const int type = first_company + slot;
            const Rectangle card{right_x + static_cast<float>(slot) * (card_w + gap), content_y, card_w, card_h};
            const int count = army.companies[static_cast<std::size_t>(type)];
            DrawRectangleRec(card, kVellum);
            DrawRectangleLinesEx(card, 1.4f, kSepiaGold);
            DrawRectangleRec(Rectangle{card.x, card.y, card.width, 4.0f}, count > 0 ? kSepiaGold : Fade(kSepiaDim, 0.45f));
            const float art_pad = 9.0f;
            const float art_w = card.width - art_pad * 2.0f;
            const float art_h = art_w * 112.0f / 160.0f;
            const float art_h_limited = std::min(art_h, card.height * 0.52f);
            const float art_w_limited = art_h_limited * 160.0f / 112.0f;
            draw_unit_card(company_battle_type(world, type),
                           Rectangle{card.x + (card.width - art_w_limited) * 0.5f, card.y + 14.0f, art_w_limited,
                                     art_h_limited},
                           Fade(kSepiaGold, 0.85f), count > 0 ? 1.0f : 0.55f);
            float text_y = card.y + 22.0f + art_h_limited;
            const std::string name = world.company_defs[static_cast<std::size_t>(type)].name;
            const float name_size = fit_text_size(g_fonts.serif, name, card.width < 165.0f ? 18.0f : 22.0f,
                                                  card.width - 20.0f, 0.2f, 9.0f);
            draw_text(g_fonts.serif, name, Vector2{card.x + 10.0f, text_y}, name_size,
                      count > 0 ? kSepiaInk : Fade(kSepiaDim, 0.7f), 0.2f);
            text_y += card.width < 165.0f ? 24.0f : 29.0f;
            draw_text(g_fonts.sans_bold, std::to_string(count) + " companies", Vector2{card.x + 10.0f, text_y},
                      card.width < 165.0f ? 12.0f : 14.5f, count > 0 ? kSepiaGold : kSepiaDim, 0.2f);
            text_y += card.width < 165.0f ? 17.0f : 21.0f;
            draw_text(g_fonts.sans, std::to_string(count * 10) + " men", Vector2{card.x + 10.0f, text_y},
                      card.width < 165.0f ? 11.5f : 13.5f, kSepiaDim, 0.2f);
            text_y += card.width < 165.0f ? 20.0f : 24.0f;
            const CompanyDef& def = world.company_defs[static_cast<std::size_t>(type)];
            char stat_line[64];
            std::snprintf(stat_line, sizeof(stat_line), "Melee %.1f  -  Range %.0f", def.melee_dps, def.range);
            draw_text(g_fonts.sans, stat_line, Vector2{card.x + 10.0f, text_y}, card.width < 165.0f ? 10.5f : 12.5f,
                      kSepiaDim, 0.2f);
            text_y += card.width < 165.0f ? 16.0f : 19.0f;
            std::snprintf(stat_line, sizeof(stat_line), "Morale %.0f  -  Charge %.1f", def.morale, def.charge);
            draw_text(g_fonts.sans, stat_line, Vector2{card.x + 10.0f, text_y}, card.width < 165.0f ? 10.5f : 12.5f,
                      kSepiaDim, 0.2f);
        }
        if (roster_page_count > 1) {
            draw_text_centered(g_fonts.sans_bold,
                               "Page " + std::to_string(roster_page + 1) + " / " + std::to_string(roster_page_count) + "   [ ]",
                               static_cast<float>(width) * 0.5f, panel.y + 82.0f, panel_h < 600.0f ? 12.0f : 14.0f,
                               kAmber, 0.5f);
        }
        draw_text_centered(g_fonts.sans, "R or Esc close   |   [ ] page   |   unit cards show every company type in this army",
                           static_cast<float>(width) * 0.5f, panel.y + panel.height - 26.0f,
                           panel_h < 600.0f ? 13.0f : 15.0f, kSandDim, 0.3f);
        EndDrawing();
    }
}

struct BuildOverlayLayout {
    Rectangle panel = {};
    std::vector<Rectangle> cards;
    std::vector<Rectangle> buttons;
    float status_y = 0.0f;
    int first = 0;
    int page = 0;
    int page_count = 1;
};

BuildOverlayLayout build_overlay_layout(int width, int height, int building_count, int page) {
    BuildOverlayLayout layout;
    const float panel_w = std::min(static_cast<float>(width) - 80.0f, 1120.0f);
    const float panel_h = std::min(static_cast<float>(height) - 90.0f, 700.0f);
    layout.panel = Rectangle{(static_cast<float>(width) - panel_w) * 0.5f,
                             (static_cast<float>(height) - panel_h) * 0.5f, panel_w, panel_h};
    const int per_page = 3;
    layout.page_count = std::max(1, (building_count + per_page - 1) / per_page);
    layout.page = std::clamp(page, 0, layout.page_count - 1);
    layout.first = layout.page * per_page;
    const int visible = std::min(per_page, building_count - layout.first);
    const float card_x = layout.panel.x + 40.0f;
    const float card_w = layout.panel.width - 80.0f;
    const float content_y = layout.panel.y + 112.0f;
    const float row_h = (layout.panel.height - 168.0f) / 3.0f;
    layout.cards.resize(static_cast<std::size_t>(std::max(0, visible)));
    layout.buttons.resize(static_cast<std::size_t>(std::max(0, visible)));
    for (int i = 0; i < visible; ++i) {
        const float y = content_y + static_cast<float>(i) * row_h;
        layout.cards[static_cast<std::size_t>(i)] = Rectangle{card_x, y, card_w, row_h - 14.0f};
        layout.buttons[static_cast<std::size_t>(i)] =
            Rectangle{card_x + card_w - 252.0f, y + (row_h - 14.0f - 38.0f) * 0.5f, 232.0f, 38.0f};
    }
    layout.status_y = layout.panel.y + layout.panel.height - 30.0f;
    return layout;
}

void run_build_overlay(World& world, int province, int faction) {
    std::string status = "Choose a building. One project per province; it finishes at the end of the season.";
    bool first_frame = true;
    int page = 0;
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame && (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_ESCAPE))) {
            break;
        }
        first_frame = false;
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const int building_count = static_cast<int>(world.building_defs.size());
        if (!first_frame && IsKeyPressed(KEY_LEFT)) {
            page = std::max(0, page - 1);
        }
        if (!first_frame && IsKeyPressed(KEY_RIGHT)) {
            page = std::min(std::max(0, (building_count + 2) / 3 - 1), page + 1);
        }
        const BuildOverlayLayout layout = build_overlay_layout(width, height, building_count, page);
        page = layout.page;
        Province& p = world.provinces[static_cast<std::size_t>(province)];
        Faction& f = world.factions[static_cast<std::size_t>(faction)];
        for (int row = 0; row < static_cast<int>(layout.buttons.size()); ++row) {
            if (point_in(layout.buttons[static_cast<std::size_t>(row)], mouse) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                play_click();
                status = start_build(world, province, faction, layout.first + row);
            }
        }
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        DrawRectangle(0, 0, width, height, Color{4, 7, 8, 214});
        draw_wood_panel(layout.panel, kOldGold, true, 58.0f, 0.22f);
        const bool compact = layout.panel.height < 620.0f;
        draw_text_centered_shadow(g_fonts.display, "THE WORKSHOPS OF ITALY", static_cast<float>(width) * 0.5f,
                                  layout.panel.y + (compact ? 14.0f : 20.0f), compact ? 31.0f : 42.0f, kSand, 2.0f, 2.0f);
        const std::string subtitle = p.settlement + "  -  " + p.name + "     Treasury " + std::to_string(f.treasury) +
                                     "     Income +" + std::to_string(province_income(world, province)) + " / turn";
        draw_text_centered(g_fonts.sans, subtitle, static_cast<float>(width) * 0.5f,
                           layout.panel.y + (compact ? 50.0f : 66.0f), compact ? 18.0f : 21.0f, kAmber, 0.8f);
        if (p.build_type >= 0) {
            const std::string project = "Under construction: " + std::string(building_name(world, p.build_type)) + " " +
                                        std::to_string(p.build_target) + "  -  " +
                                        std::to_string(p.build_turns) + " turn(s) left";
            draw_text_centered(g_fonts.sans_bold, project, static_cast<float>(width) * 0.5f,
                               layout.panel.y + (compact ? 78.0f : 93.0f), compact ? 16.0f : 18.0f, kSand, 0.5f);
        } else {
            draw_text_centered(g_fonts.sans, "No project in progress", static_cast<float>(width) * 0.5f,
                               layout.panel.y + (compact ? 78.0f : 93.0f), compact ? 16.0f : 18.0f, kSandDim, 0.5f);
        }
        static const Color accent_colors[] = {kSepiaGold, kSepiaInk, kAmber, Color{96, 122, 96, 255},
                                              Color{118, 96, 138, 255}, Color{86, 118, 138, 255}};
        for (int row = 0; row < static_cast<int>(layout.cards.size()); ++row) {
            const int type = layout.first + row;
            const BuildingDef& def = world.building_defs[static_cast<std::size_t>(type)];
            const Rectangle card = layout.cards[static_cast<std::size_t>(row)];
            const int level = building_level(world, p, type);
            const int max_level = building_max_level(world, type);
            const bool building_this = p.build_type == type;
            const Color accent = accent_colors[static_cast<std::size_t>(type) % (sizeof(accent_colors) / sizeof(accent_colors[0]))];
            DrawRectangleRec(card, building_this ? Color{243, 226, 185, 255} : kVellum);
            DrawRectangleLinesEx(card, building_this ? 2.0f : 1.2f, building_this ? kAmberBright : kSepiaGold);
            DrawRectangleRec(Rectangle{card.x, card.y, 5.0f, card.height}, accent);
            const float art_h = std::min(card.height - 28.0f, 106.0f);
            const float art_w = art_h * 160.0f / 112.0f;
            const Rectangle art{card.x + 16.0f, card.y + (card.height - art_h) * 0.5f, art_w, art_h};
            draw_building_card(type, art, Fade(kSepiaGold, 0.85f));
            const float text_x = art.x + art_w + 16.0f;
            const float name_size = fit_text_size(g_fonts.display, def.name, compact ? 26.0f : 35.0f,
                                                  card.x + card.width - 470.0f - text_x, 0.4f, 18.0f);
            draw_text(g_fonts.display, def.name, Vector2{text_x, card.y + 6.0f}, name_size, kSepiaInk, 0.4f);
            draw_text(g_fonts.sans_bold, "Level " + std::to_string(level) + " / " + std::to_string(max_level),
                      Vector2{card.x + card.width - 460.0f, card.y + (compact ? 18.0f : 24.0f)},
                      compact ? 15.0f : 18.0f, kSepiaGold, 0.4f);
            std::string effect;
            auto append_effect = [&effect](const std::string& part) {
                if (!effect.empty()) {
                    effect += "  -  ";
                }
                effect += part;
            };
            if (def.income_per_level > 0) {
                append_effect("Income +" + std::to_string(level * def.income_per_level) + " per turn");
            }
            if (def.defence_per_level > 0) {
                append_effect("Defence +" + std::to_string(level * def.defence_per_level) +
                              " (defender companies in battle)");
            }
            if (def.fortification_per_level > 0) {
                append_effect("Fortification " + std::to_string(level * def.fortification_per_level) +
                              " (walls to breach before a siege can starve the garrison)");
            }
            if (def.recruitment_unlock_level > 0) {
                append_effect(level >= def.recruitment_unlock_level ? "Recruitment enabled here"
                                                                    : "Recruitment unlocks at level " +
                                                                          std::to_string(def.recruitment_unlock_level));
            }
            if (def.recruitment_discount_per_level > 0) {
                append_effect("Company discount " +
                              std::to_string(std::max(0, level - 1) * def.recruitment_discount_per_level) + " gold");
            }
            if (effect.empty()) {
                effect = "No direct effect.";
            }
            const std::string next = level >= max_level
                ? std::string("Maximum level")
                : "Next: " + std::to_string(building_cost(world, type, level + 1)) + " gold, " +
                      std::to_string(building_turns(world, type, level + 1)) + " turn(s)";
            draw_text(g_fonts.sans, effect, Vector2{text_x, card.y + (compact ? 44.0f : 56.0f)},
                      fit_text_size(g_fonts.sans, effect, compact ? 14.5f : 18.0f,
                                    card.x + card.width - text_x - 16.0f, 0.2f, 10.0f),
                      kSepiaDim, 0.2f);
            draw_text(g_fonts.sans, next, Vector2{text_x, card.y + (compact ? 68.0f : 84.0f)},
                      compact ? 14.0f : 17.0f, kSepiaDim, 0.2f);
            std::string button_label;
            if (building_this) {
                button_label = "BUILDING " + std::to_string(p.build_target) + " (" + std::to_string(p.build_turns) + "t)";
            } else if (p.build_type >= 0) {
                button_label = "BUSY";
            } else if (level >= max_level) {
                button_label = "MAX LEVEL";
            } else {
                button_label = "BUILD " + std::to_string(building_cost(world, type, level + 1)) + " (" +
                               std::to_string(building_turns(world, type, level + 1)) + "t)";
            }
            const bool clickable = !building_this && p.build_type < 0 && level < max_level;
            draw_action_button(layout.buttons[static_cast<std::size_t>(row)], button_label,
                               clickable && point_in(layout.buttons[static_cast<std::size_t>(row)], mouse), clickable,
                               compact ? 14.5f : 17.0f);
        }
        if (layout.page_count > 1) {
            draw_text(g_fonts.sans_bold, "Page " + std::to_string(layout.page + 1) + " / " +
                                             std::to_string(layout.page_count) + "  (Left / Right)",
                      Vector2{layout.panel.x + layout.panel.width - 260.0f, layout.panel.y + (compact ? 16.0f : 26.0f)},
                      compact ? 14.0f : 16.0f, kAmber, 0.5f);
        }
        draw_text_centered(g_fonts.sans, status, static_cast<float>(width) * 0.5f, layout.status_y,
                           compact ? 15.0f : 18.0f, kSepiaDim, 0.3f);
        draw_text_centered(g_fonts.sans,
                           "B or Esc close   |   one project per province   |   building effects come from scenario data",
                           static_cast<float>(width) * 0.5f, layout.panel.y + layout.panel.height - (compact ? 48.0f : 56.0f),
                           compact ? 13.0f : 15.5f, kSandDim, 0.3f);
        EndDrawing();
    }
}

struct BattleScreenInfo {
    std::string title;
    std::string attacker_name;
    std::string defender_name;
    std::string attacker_general;
    std::string defender_general;
    std::string attacker_faction;
    std::string defender_faction;
    int attacker_faction_id = 0;
    int defender_faction_id = 1;
    Color attacker_color = WHITE;
    Color defender_color = WHITE;
};

Color battle_ground_color(const Battlefield& field, int cx, int cz) {
    const float world_z = ((static_cast<float>(cz) + 0.5f) / static_cast<float>(field.cells) * 2.0f - 1.0f) *
                          field.half_extent;
    if (field.river && std::fabs(world_z - field.river_z) < field.river_half_width) {
        return Color{40, 93, 114, 255};
    }
    const int stride = field.cells + 1;
    const float h = (field.elevation[static_cast<std::size_t>(cz * stride + cx)] +
                     field.elevation[static_cast<std::size_t>(cz * stride + cx + 1)] +
                     field.elevation[static_cast<std::size_t>((cz + 1) * stride + cx)] +
                     field.elevation[static_cast<std::size_t>((cz + 1) * stride + cx + 1)]) * 0.25f;
    Color base = mix_color(Color{82, 104, 61, 255}, Color{126, 119, 83, 255}, std::clamp((h - 1.0f) / 2.6f, 0.0f, 1.0f));
    base = mix_color(base, Color{148, 132, 93, 255}, std::clamp((h - 2.6f) / 2.0f, 0.0f, 1.0f) * 0.55f);
    const float variation = 0.92f + 0.08f * std::sin(static_cast<float>(cx) * 0.43f + static_cast<float>(cz) * 0.57f);
    return shade(base, variation);
}

Model build_battle_terrain(const Battlefield& field, Shader shader) {
    const int cells = field.cells;
    const std::size_t triangle_count = static_cast<std::size_t>(cells) * cells * 2;
    std::vector<float> vertices;
    std::vector<float> normals;
    std::vector<unsigned char> colors;
    vertices.reserve(triangle_count * 9);
    normals.reserve(triangle_count * 9);
    colors.reserve(triangle_count * 12);

    const float cell_size = (field.half_extent * 2.0f) / static_cast<float>(cells);
    const int stride = cells + 1;
    auto height = [&](int ix, int iz) -> float {
        ix = std::clamp(ix, 0, cells);
        iz = std::clamp(iz, 0, cells);
        return field.elevation[static_cast<std::size_t>(iz * stride + ix)];
    };
    auto normal_at = [&](int ix, int iz) -> Vector3 {
        const float left = height(ix - 1, iz);
        const float right = height(ix + 1, iz);
        const float up = height(ix, iz - 1);
        const float down = height(ix, iz + 1);
        return Vector3Normalize(Vector3{-(right - left) / (2.0f * cell_size), 1.0f, -(down - up) / (2.0f * cell_size)});
    };
    auto push_vertex = [&](int ix, int iz, Color color) {
        const Vector3 n = normal_at(ix, iz);
        vertices.push_back(-field.half_extent + static_cast<float>(ix) * cell_size);
        vertices.push_back(height(ix, iz));
        vertices.push_back(-field.half_extent + static_cast<float>(iz) * cell_size);
        normals.push_back(n.x);
        normals.push_back(n.y);
        normals.push_back(n.z);
        colors.push_back(color.r);
        colors.push_back(color.g);
        colors.push_back(color.b);
        colors.push_back(255);
    };

    for (int cz = 0; cz < cells; ++cz) {
        for (int cx = 0; cx < cells; ++cx) {
            const Color color = battle_ground_color(field, cx, cz);
            push_vertex(cx, cz, color);
            push_vertex(cx, cz + 1, color);
            push_vertex(cx + 1, cz, color);
            push_vertex(cx + 1, cz, color);
            push_vertex(cx, cz + 1, color);
            push_vertex(cx + 1, cz + 1, color);
        }
    }

    Mesh mesh = {};
    mesh.vertexCount = static_cast<int>(vertices.size() / 3);
    mesh.triangleCount = static_cast<int>(triangle_count);
    mesh.vertices = static_cast<float*>(MemAlloc(vertices.size() * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(normals.size() * sizeof(float)));
    mesh.colors = static_cast<unsigned char*>(MemAlloc(colors.size() * sizeof(unsigned char)));
    std::memcpy(mesh.vertices, vertices.data(), vertices.size() * sizeof(float));
    std::memcpy(mesh.normals, normals.data(), normals.size() * sizeof(float));
    std::memcpy(mesh.colors, colors.data(), colors.size() * sizeof(unsigned char));
    UploadMesh(&mesh, false);

    Model model = LoadModelFromMesh(mesh);
    model.materials[0].shader = shader;
    return model;
}

void draw_battle_unit(const Battle& battle, const BattleUnit& unit, Color color, bool selected, const CameraRig& rig, int crest_faction) {
    const float base = battle.field.height_at(unit.x, unit.z);
    if (selected) {
        DrawCircle3D(Vector3{unit.x, base + 0.15f, unit.z}, 3.1f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, kAmberBright);
        DrawCircle3D(Vector3{unit.x, base + 0.18f, unit.z}, 3.45f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, Fade(kAmber, 0.55f));
    }

    const bool cavalry = unit.type == BattleUnitType::Cavalry;
    const int files = cavalry ? 2 : 4;
    const int ranks = cavalry ? 2 : 3;
    const float spacing = cavalry ? 1.55f : 0.88f;
    const float forward_x = std::sin(unit.facing);
    const float forward_z = std::cos(unit.facing);
    const float right_x = std::cos(unit.facing);
    const float right_z = -std::sin(unit.facing);
    const Color body = mix_color(shade(color, 0.82f), Color{150, 146, 128, 255}, 0.12f);
    const Color steel = Color{164, 168, 164, 255};
    const Color wood = Color{92, 71, 46, 255};

    for (int rank = 0; rank < ranks; ++rank) {
        for (int file = 0; file < files; ++file) {
            const float across = (static_cast<float>(file) - static_cast<float>(files - 1) * 0.5f) * spacing;
            const float deep = (static_cast<float>(rank) - static_cast<float>(ranks - 1) * 0.5f) * spacing;
            const float px = unit.x + right_x * across + forward_x * deep;
            const float pz = unit.z + right_z * across + forward_z * deep;
            const float py = battle.field.height_at(px, pz);
            if (cavalry) {
                // A low-poly horse and rider: enough to read as cavalry at
                // battle distance without needing imported models.
                DrawCylinderEx(Vector3{px - forward_x * 0.75f, py + 0.62f, pz - forward_z * 0.75f},
                               Vector3{px + forward_x * 0.75f, py + 0.62f, pz + forward_z * 0.75f},
                               0.26f, 0.24f, 6, Color{74, 57, 43, 255});
                DrawSphere(Vector3{px + forward_x * 0.9f, py + 0.66f, pz + forward_z * 0.9f}, 0.22f, Color{78, 60, 44, 255});
                DrawCylinderEx(Vector3{px, py + 0.82f, pz}, Vector3{px, py + 1.54f, pz}, 0.17f, 0.14f, 6, body);
                DrawSphere(Vector3{px, py + 1.72f, pz}, 0.16f, Color{205, 174, 137, 255});
                DrawCylinderEx(Vector3{px - 0.05f, py + 1.20f, pz}, Vector3{px + forward_x * 1.65f, py + 1.95f, pz + forward_z * 1.65f},
                               0.035f, 0.025f, 4, steel);
            } else {
                DrawCylinderEx(Vector3{px, py + 0.06f, pz}, Vector3{px, py + 0.86f, pz}, 0.16f, 0.13f, 6, body);
                DrawSphere(Vector3{px, py + 1.03f, pz}, 0.16f, Color{205, 174, 137, 255});
                if (unit.type == BattleUnitType::Pikes) {
                    DrawCylinderEx(Vector3{px + right_x * 0.22f, py + 0.60f, pz + right_z * 0.22f},
                                   Vector3{px + right_x * 0.22f + forward_x * 1.85f, py + 2.55f, pz + right_z * 0.22f + forward_z * 1.85f},
                                   0.045f, 0.022f, 4, wood);
                    DrawSphere(Vector3{px + right_x * 0.22f + forward_x * 1.85f, py + 2.55f,
                                       pz + right_z * 0.22f + forward_z * 1.85f}, 0.055f, steel);
                } else if (unit.type == BattleUnitType::Swords) {
                    DrawCube(Vector3{px - right_x * 0.30f, py + 0.62f, pz - right_z * 0.30f}, 0.22f, 0.52f, 0.10f, steel);
                    DrawCylinderEx(Vector3{px + right_x * 0.18f, py + 0.70f, pz + right_z * 0.18f},
                                   Vector3{px + right_x * 0.18f + forward_x * 0.65f, py + 1.35f,
                                           pz + right_z * 0.18f + forward_z * 0.65f}, 0.035f, 0.022f, 4, steel);
                } else if (unit.type == BattleUnitType::Crossbows) {
                    DrawCylinderEx(Vector3{px - right_x * 0.38f, py + 0.66f, pz - right_z * 0.38f},
                                   Vector3{px + right_x * 0.38f, py + 0.72f, pz + right_z * 0.38f}, 0.035f, 0.035f, 4, wood);
                    DrawCylinderEx(Vector3{px, py + 0.66f, pz}, Vector3{px + forward_x * 0.75f, py + 0.86f, pz + forward_z * 0.75f},
                                   0.035f, 0.025f, 4, wood);
                }
            }
        }
    }

    const Vector3 banner_base{unit.x - forward_x * 1.2f, base + 0.1f, unit.z - forward_z * 1.2f};
    DrawCylinderEx(banner_base, Vector3{banner_base.x, banner_base.y + 4.5f, banner_base.z}, 0.055f, 0.035f, 5,
                   Color{48, 40, 30, 255});
    DrawCube(Vector3{banner_base.x - 0.52f, banner_base.y + 3.9f, banner_base.z}, 1.02f, 0.66f, 0.06f, color);
    if (crest_faction >= 0 && crest_faction < 4 && IsTextureValid(g_art.crests[crest_faction])) {
        DrawBillboard(rig.camera, g_art.crests[crest_faction], Vector3{banner_base.x, banner_base.y + 5.2f, banner_base.z}, 1.5f, WHITE);
    }
}

int battle_pick_unit_screen(const Battle& battle, const CameraRig& rig, Vector2 mouse, float radius) {
    int best = -1;
    float best_distance = radius * radius;
    for (const BattleUnit& unit : battle.units) {
        if (unit.destroyed) {
            continue;
        }
        const float ground = battle.field.height_at(unit.x, unit.z);
        const Vector2 body = GetWorldToScreen(Vector3{unit.x, ground + 1.4f, unit.z}, rig.camera);
        const Vector2 label = GetWorldToScreen(Vector3{unit.x, ground + 3.4f, unit.z}, rig.camera);
        const float body_distance = (body.x - mouse.x) * (body.x - mouse.x) + (body.y - mouse.y) * (body.y - mouse.y);
        const float label_distance = (label.x - mouse.x) * (label.x - mouse.x) + (label.y - mouse.y) * (label.y - mouse.y);
        const float d = std::min(body_distance, label_distance);
        if (d < best_distance) {
            best_distance = d;
            best = unit.id;
        }
    }
    return best;
}

bool battle_pick_ground(const Battle& battle, const CameraRig& rig, Vector2 mouse, float& out_x, float& out_z) {
    const Ray ray = GetScreenToWorldRay(mouse, rig.camera);
    for (float distance = 0.0f; distance < 260.0f; distance += 0.25f) {
        const Vector3 point = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
        const float ground = battle.field.height_at(point.x, point.z);
        if (point.y <= ground + 0.25f) {
            if (point.x < -battle.field.half_extent || point.x > battle.field.half_extent ||
                point.z < -battle.field.half_extent || point.z > battle.field.half_extent) {
                return false;
            }
            out_x = point.x;
            out_z = point.z;
            return true;
        }
        if (point.y < -8.0f) {
            break;
        }
    }
    return false;
}

void draw_battle_labels(const Battle& battle, const CameraRig& rig, int selected, const BattleScreenInfo& info) {
    struct Label {
        int unit = -1;
        Vector2 anchor{};
        Rectangle rect{};
        bool selected = false;
        Color color = WHITE;
        int priority = 0;
    };
    std::vector<Label> candidates;
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    for (const BattleUnit& unit : battle.units) {
        if (unit.destroyed) {
            continue;
        }
        const float ground = battle.field.height_at(unit.x, unit.z);
        const Vector2 anchor = GetWorldToScreen(Vector3{unit.x, ground + 3.4f, unit.z}, rig.camera);
        if (anchor.x < -100.0f || anchor.x > width + 100.0f || anchor.y < 80.0f || anchor.y > height + 60.0f) {
            continue;
        }
        const Color color = unit.side == BattleSide::Player ? info.attacker_color : info.defender_color;
        std::string text = unit.name + "  " + std::to_string(static_cast<int>(std::lround(unit.men)));
        if (unit.routing) {
            text += "  ROUTING";
        }
        const Vector2 size = measure(g_fonts.sans_bold, text, 15.0f, 0.3f);
        Label label;
        label.unit = unit.id;
        label.anchor = anchor;
        label.selected = unit.id == selected;
        label.color = color;
        label.priority = (unit.id == selected ? 1000 : (unit.side == BattleSide::Player ? 300 : 200)) - unit.id;
        label.rect.width = size.x + 24.0f;
        label.rect.height = 31.0f;
        candidates.push_back(label);
    }
    std::sort(candidates.begin(), candidates.end(), [](const Label& a, const Label& b) {
        return a.priority > b.priority;
    });
    std::vector<Label> placed;
    for (Label label : candidates) {
        const float base_x = label.anchor.x - label.rect.width * 0.5f;
        const float base_y = label.anchor.y - label.rect.height * 0.5f;
        const float offsets[] = {0.0f, -30.0f, 30.0f, -58.0f, 58.0f, -86.0f, 86.0f};
        bool found = false;
        for (float dy : offsets) {
            Rectangle rect{base_x, base_y + dy, label.rect.width, label.rect.height};
            rect.x = std::clamp(rect.x, 8.0f, static_cast<float>(width) - rect.width - 8.0f);
            rect.y = std::clamp(rect.y, 84.0f, static_cast<float>(height) - rect.height - 8.0f);
            Rectangle padded{rect.x - 5.0f, rect.y - 4.0f, rect.width + 10.0f, rect.height + 10.0f};
            bool collides = false;
            for (const Label& other : placed) {
                if (CheckCollisionRecs(padded, other.rect)) {
                    collides = true;
                    break;
                }
            }
            if (!collides) {
                label.rect = rect;
                found = true;
                break;
            }
        }
        if (!found) {
            label.rect.x = std::clamp(base_x, 8.0f, static_cast<float>(width) - label.rect.width - 8.0f);
            label.rect.y = std::clamp(base_y, 84.0f, static_cast<float>(height) - label.rect.height - 8.0f);
        }
        placed.push_back(label);
    }
    std::sort(placed.begin(), placed.end(), [](const Label& a, const Label& b) {
        return a.priority < b.priority;
    });
    for (const Label& label : placed) {
        const BattleUnit& unit = battle.units[static_cast<std::size_t>(label.unit)];
        const Color border = label.selected ? kAmberBright : Fade(label.color, 0.72f);
        const Color fill = label.selected ? kAmber : Color{27, 20, 14, 236};
        draw_panel(label.rect, fill, border, 0.30f);
        const std::string text = unit.name + "  " + std::to_string(static_cast<int>(std::lround(unit.men))) +
                                 (unit.routing ? "  ROUTING" : "");
        draw_text(g_fonts.sans_bold, text, Vector2{label.rect.x + 11.0f, label.rect.y + 6.0f}, 15.0f,
                  label.selected ? kInkText : kSand, 0.3f);
        const float fraction = unit.initial_men > 0.0f ? std::clamp(unit.men / unit.initial_men, 0.0f, 1.0f) : 0.0f;
        DrawRectangleRec(Rectangle{label.rect.x + 5.0f, label.rect.y + label.rect.height - 4.0f, label.rect.width - 10.0f, 2.5f},
                         Color{22, 28, 26, 255});
        DrawRectangleRec(Rectangle{label.rect.x + 5.0f, label.rect.y + label.rect.height - 4.0f, (label.rect.width - 10.0f) * fraction, 2.5f},
                         label.selected ? kInkText : label.color);
    }
}

Rectangle battle_continue_button(int width, int height) {
    return Rectangle{static_cast<float>(width) * 0.5f - 112.0f, static_cast<float>(height) * 0.5f + 64.0f, 224.0f, 50.0f};
}

void draw_battle_top_bar(const Battle& battle, const BattleScreenInfo& info, int width) {
    draw_wood_bar(width, 76);

    const Vector2 crest_center{38.0f, 38.0f};
    if (!draw_crest(info.attacker_faction_id, crest_center.x, crest_center.y, 48.0f)) {
        DrawCircleV(crest_center, 21.0f, Color{9, 14, 16, 255});
        DrawCircleV(crest_center, 18.0f, info.attacker_color);
        DrawRing(crest_center, 19.0f, 21.5f, 0.0f, 360.0f, 48, kAmber);
        draw_text_centered(g_fonts.serif, info.attacker_faction.empty() ? "?" : std::string(1, info.attacker_faction[0]),
                           crest_center.x, crest_center.y - 14.0f, 23.0f, kInkText);
    }

    draw_text(g_fonts.serif, "THE ITALIAN WARS", Vector2{72.0f, 8.0f}, 23.0f, kSand, 1.8f);
    draw_text(g_fonts.sans, info.title, Vector2{74.0f, 45.0f}, 16.0f, kAmber, 1.0f);

    if (width >= 1280) {
        const std::string matchup = info.attacker_faction + "  vs  " + info.defender_faction;
        draw_text_centered(g_fonts.serif, matchup, static_cast<float>(width) * 0.5f, 10.0f, 21.0f, kSand, 1.0f);
        const std::string forces = info.attacker_name + "  vs  " + info.defender_name;
        draw_text_centered(g_fonts.sans, forces, static_cast<float>(width) * 0.5f, 43.0f, 15.0f, kSandDim, 0.5f);
        if (!info.attacker_general.empty()) {
            const std::string generals_line = "General " + info.attacker_general + "  vs  " +
                                              (info.defender_general.empty() ? "the garrison" : info.defender_general);
            draw_text_centered(g_fonts.sans, generals_line, static_cast<float>(width) * 0.5f, 59.0f, 12.5f,
                               Fade(kSand, 0.78f), 0.4f);
        }
    }

    const int seconds = static_cast<int>(battle.elapsed);
    const int limit = static_cast<int>(battle.time_limit);
    char time_buffer[32];
    std::snprintf(time_buffer, sizeof(time_buffer), "%02d:%02d / %02d:%02d", seconds / 60, seconds % 60, limit / 60, limit % 60);
    draw_text(g_fonts.sans_bold, "TIME", Vector2{static_cast<float>(width) - 155.0f, 12.0f}, 13.0f, kSand, 1.2f);
    draw_text(g_fonts.sans_bold, time_buffer, Vector2{static_cast<float>(width) - 155.0f, 28.0f}, 23.0f, kSand, 0.3f);
    const int player_men = static_cast<int>(std::lround(battle_side_men(battle, BattleSide::Player)));
    const int enemy_men = static_cast<int>(std::lround(battle_side_men(battle, BattleSide::Enemy)));
    const std::string men_line = "MEN  " + std::to_string(player_men) + "  -  " + std::to_string(enemy_men);
    draw_text(g_fonts.sans, men_line, Vector2{static_cast<float>(width) - 155.0f, 54.0f}, 13.0f, kSandDim, 0.3f);

    // Small side markers under the matchup make the colours legible even
    // when the player's colour is close to the terrain.
    if (width >= 1280) {
        const float center = static_cast<float>(width) * 0.5f;
        DrawCircleV(Vector2{center - 116.0f, 21.0f}, 4.0f, info.attacker_color);
        DrawCircleV(Vector2{center + 116.0f, 21.0f}, 4.0f, info.defender_color);
    }
}

void draw_battle_selected_panel(const Battle& battle, int selected, int height) {
    const Rectangle panel{24.0f, static_cast<float>(height) - 198.0f, 390.0f, 174.0f};
    draw_parchment_panel(panel);
    const float x = panel.x + 24.0f;
    const float y = panel.y + 14.0f;
    if (selected < 0 || selected >= static_cast<int>(battle.units.size())) {
        draw_text(g_fonts.sans_bold, "NO UNIT SELECTED", Vector2{x, y}, 12.0f, kSepiaDim, 1.2f);
        draw_text(g_fonts.serif, "Choose a company", Vector2{x, y + 18.0f}, 28.0f, kSepiaInk, 0.3f);
        draw_text(g_fonts.sans, "Click one of your units, then right-click", Vector2{x, y + 62.0f}, 15.5f, kSepiaDim, 0.2f);
        draw_text(g_fonts.sans, "the ground to move or an enemy to attack.", Vector2{x, y + 83.0f}, 15.5f, kSepiaDim, 0.2f);
        draw_text(g_fonts.sans, "SPACE pauses or resumes the battle.", Vector2{x, y + 110.0f}, 15.5f, kSepiaGold, 0.2f);
        return;
    }
    const BattleUnit& unit = battle.units[static_cast<std::size_t>(selected)];
    const Color side = unit.side == BattleSide::Player ? Color{42, 65, 104, 255} : Color{112, 42, 34, 255};
    const Rectangle unit_card_rect{panel.x + panel.width - 110.0f, panel.y + 22.0f, 96.0f, 67.0f};
    draw_unit_card(static_cast<int>(unit.type), unit_card_rect, Fade(side, 0.9f));
    draw_text(g_fonts.sans_bold, unit.side == BattleSide::Player ? "YOUR COMPANY" : "ENEMY COMPANY", Vector2{x, y}, 12.0f, side, 1.2f);
    draw_text(g_fonts.serif, unit.name, Vector2{x, y + 16.0f},
              fit_text_size(g_fonts.serif, unit.name, 29.0f, unit_card_rect.x - x - 8.0f, 0.3f, 16.0f),
              kSepiaInk, 0.3f);
    const std::string company_label =
        unit.company >= 0 && unit.company < static_cast<int>(battle.company_defs.size())
            ? battle.company_defs[static_cast<std::size_t>(unit.company)].name : std::string("Unit");
    const std::string line = company_label + "   -   " +
                             std::to_string(static_cast<int>(std::lround(unit.men))) + " / " +
                             std::to_string(static_cast<int>(std::lround(unit.initial_men))) + " men";
    draw_text(g_fonts.sans, line, Vector2{x, y + 57.0f},
              fit_text_size(g_fonts.sans, line, 16.0f, unit_card_rect.x - x - 8.0f, 0.2f, 10.0f),
              kSepiaDim, 0.2f);
    draw_text(g_fonts.sans_bold, "MORALE", Vector2{x, y + 85.0f}, 12.0f, kSepiaDim, 1.0f);
    DrawRectangleRec(Rectangle{x + 66.0f, y + 87.0f, 180.0f, 8.0f}, Color{66, 50, 34, 255});
    DrawRectangleRec(Rectangle{x + 66.0f, y + 87.0f, 180.0f * std::clamp(unit.morale / 100.0f, 0.0f, 1.0f), 8.0f},
                     unit.morale > 30.0f ? kSepiaGold : Color{168, 60, 42, 255});
    const std::string status = unit.routing ? "ROUTING" : (unit.destroyed ? "DESTROYED" : (unit.target_unit >= 0 ? "IN COMBAT" : (unit.has_move_order ? "MARCHING" : "HOLDING")));
    draw_text(g_fonts.sans_bold, status, Vector2{x, y + 111.0f}, 14.0f, unit.routing ? Color{156, 48, 32, 255} : kSepiaGold, 0.6f);
    draw_text(g_fonts.sans, "Right-click ground to move, an enemy to attack.", Vector2{x, y + 137.0f}, 14.0f, kSepiaDim, 0.2f);
}

void draw_battle_controls_hint(int width, int height) {
    if (width < 1280) {
        return;
    }
    const std::string hint = "LMB select   |   RMB move / attack   |   Q all attack   |   MMB orbit   |   Wheel zoom   |   WASD pan   |   Space pause   |   M mute";
    const Vector2 size = measure(g_fonts.sans, hint, 12.0f, 0.35f);
    const float x = static_cast<float>(width) * 0.5f - size.x * 0.5f;
    const float y = static_cast<float>(height) - 28.0f;
    const Rectangle bar{x - 14.0f, y - 7.0f, size.x + 28.0f, 26.0f};
    draw_texture_rect(bar, g_art.wood, Color{20, 15, 11, 220}, Color{255, 245, 230, 255});
    DrawRectangleRec(bar, Fade(Color{5, 8, 9, 255}, 0.30f));
    DrawRectangleLinesEx(bar, 1.0f, Fade(kOldGold, 0.55f));
    draw_text(g_fonts.sans, hint, Vector2{x, y}, 13.5f, Fade(kSand, 0.95f), 0.35f);
}

void draw_battle_result(const Battle& battle, const BattleScreenInfo& info, Vector2 mouse) {
    if (battle.outcome == BattleOutcome::Ongoing) {
        return;
    }
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const bool victory = battle.outcome == BattleOutcome::Victory;
    const Color accent = victory ? kAmberBright : Color{214, 98, 74, 255};
    DrawRectangle(0, 0, width, height, Color{4, 7, 8, 196});
    const Rectangle panel{static_cast<float>(width) * 0.5f - 390.0f, static_cast<float>(height) * 0.5f - 190.0f, 780.0f, 300.0f};
    draw_wood_panel(panel, accent, true, 56.0f, 0.24f);
    DrawRectangle(panel.x + 24.0f, panel.y + 3.0f, panel.width - 48.0f, 2.0f, accent);
    draw_text_centered(g_fonts.sans_bold, "THE ITALIAN WARS", static_cast<float>(width) * 0.5f, panel.y + 27.0f, 16.0f, kSandDim, 2.4f);
    draw_text_centered_shadow(g_fonts.display, victory ? "VICTORY" : "DEFEAT", static_cast<float>(width) * 0.5f, panel.y + 62.0f, 64.0f, accent, 3.4f, 2.0f);
    draw_ornamental_divider(static_cast<float>(width) * 0.5f, panel.y + 136.0f, 420.0f);
    draw_text_centered(g_fonts.sans_bold, info.title, static_cast<float>(width) * 0.5f, panel.y + 154.0f, 14.0f, kSandDim, 0.8f);
    const float player_survival = battle_side_survival(battle, BattleSide::Player);
    const float enemy_survival = battle_side_survival(battle, BattleSide::Enemy);
    const std::string losses = info.attacker_faction + " kept " +
                               std::to_string(static_cast<int>(std::lround(player_survival * 100.0f))) + "%   -   " +
                               info.defender_faction + " kept " +
                               std::to_string(static_cast<int>(std::lround(enemy_survival * 100.0f))) + "%";
    draw_text_centered(g_fonts.sans, losses, static_cast<float>(width) * 0.5f, panel.y + 180.0f, 17.0f, kSand, 0.3f);
    const std::string sub = victory ? "The field is yours. Continue to the campaign."
                                    : "The attack has failed. Continue to the campaign.";
    draw_text_centered(g_fonts.sans, sub, static_cast<float>(width) * 0.5f, panel.y + 205.0f, 15.0f, kSandDim, 0.2f);
    draw_action_button(battle_continue_button(width, height), "CONTINUE", point_in(battle_continue_button(width, height), mouse), true);
}

void run_battle_screen(Battle& battle, const BattleScreenInfo& info) {
    Model terrain = build_battle_terrain(battle.field, g_scene.terrain_shader);
    CameraRig rig;
    rig.target = Vector3{0.0f, 2.0f, 0.0f};
    rig.yaw = 0.0f;
    rig.pitch = 0.80f;
    rig.distance = 68.0f;
    rig.camera.projection = CAMERA_PERSPECTIVE;

    play_music(MusicTrack::Battle);
    play_horn();
    int selected = -1;
    bool paused = true;
    bool started = false;
    const Color sky_top = kWaterTop;
    const Color sky_bottom = kWaterBottom;
    const Color fog_color = {96, 101, 86, 255};

    while (!WindowShouldClose()) {
        update_audio();
        if (IsKeyPressed(KEY_M)) {
            toggle_mute();
        }
        const float dt = GetFrameTime();
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const Rectangle top_bar{0.0f, 0.0f, static_cast<float>(width), 76.0f};
        const Rectangle panel{24.0f, static_cast<float>(height) - 198.0f, 390.0f, 174.0f};
        const bool over_ui = CheckCollisionPointRec(mouse, top_bar) || CheckCollisionPointRec(mouse, panel);
        const bool finished = battle.outcome != BattleOutcome::Ongoing;

        if (selected >= 0) {
            const BattleUnit& unit = battle.units[static_cast<std::size_t>(selected)];
            if (unit.destroyed || unit.routing) {
                selected = -1;
            }
        }

        update_camera(rig);
        if (finished) {
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && point_in(battle_continue_button(width, height), mouse)) {
                break;
            }
        } else {
            if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
                const Vector2 delta = GetMouseDelta();
                rig.yaw -= delta.x * 0.005f;
                rig.pitch += delta.y * 0.004f;
            }
            const float wheel = GetMouseWheelMove();
            if (!over_ui && wheel != 0.0f) {
                rig.distance *= std::pow(0.88f, wheel);
            }
            pan_camera(rig, dt);
            if (IsKeyPressed(KEY_SPACE)) {
                paused = !paused;
                started = true;
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                selected = -1;
            }
            if (IsKeyPressed(KEY_Q)) {
                for (BattleUnit& unit : battle.units) {
                    if (unit.side == BattleSide::Player && !unit.destroyed && !unit.routing) {
                        battle_order_attack_nearest(battle, unit.id);
                    }
                }
            }
            if (IsKeyPressed(KEY_TAB)) {
                const int count = static_cast<int>(battle.units.size());
                for (int step = 1; step <= count; ++step) {
                    const int candidate = (selected + step + count) % count;
                    const BattleUnit& unit = battle.units[static_cast<std::size_t>(candidate)];
                    if (unit.side == BattleSide::Player && !unit.destroyed && !unit.routing) {
                        selected = candidate;
                        break;
                    }
                }
            }

            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && !over_ui) {
                const int clicked = battle_pick_unit_screen(battle, rig, mouse, 44.0f);
                if (clicked >= 0) {
                    const BattleUnit& unit = battle.units[static_cast<std::size_t>(clicked)];
                    if (unit.side == BattleSide::Player) {
                        selected = clicked;
                    } else if (selected >= 0) {
                        battle_order_attack(battle, selected, clicked);
                    }
                } else {
                    selected = -1;
                }
            }
            if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT) && !over_ui && selected >= 0) {
                const int clicked = battle_pick_unit_screen(battle, rig, mouse, 44.0f);
                if (clicked >= 0 && battle.units[static_cast<std::size_t>(clicked)].side == BattleSide::Enemy) {
                    battle_order_attack(battle, selected, clicked);
                } else {
                    float gx = 0.0f;
                    float gz = 0.0f;
                    if (battle_pick_ground(battle, rig, mouse, gx, gz)) {
                        battle_order_move(battle, selected, gx, gz);
                    }
                }
            }
            if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT) && !over_ui && selected < 0) {
                // A right-click with nothing selected does nothing; LMB is
                // the selection gesture.
            }
        }
        update_camera(rig);
        if (!paused && !finished) {
            update_battle(battle, dt);
        }

        BeginDrawing();
        ClearBackground(kWaterTop);
        draw_sky(rig, width, height);
        BeginMode3D(rig.camera);
        update_shader_common(rig, fog_color, false, 0, 0);
        DrawModel(terrain, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
        for (const BattleUnit& unit : battle.units) {
            if (unit.destroyed) {
                continue;
            }
            const Color color = unit.side == BattleSide::Player ? info.attacker_color : info.defender_color;
            draw_battle_unit(battle, unit, color, unit.id == selected, rig, unit.side == BattleSide::Player ? info.attacker_faction_id : info.defender_faction_id);
        }
        EndMode3D();

        draw_battle_labels(battle, rig, selected, info);
        draw_battle_top_bar(battle, info, width);
        draw_battle_selected_panel(battle, selected, height);
        draw_battle_controls_hint(width, height);

        if (!finished && paused) {
            draw_toast(started ? "PAUSED  -  SPACE TO RESUME" : "PAUSED  -  SPACE TO BEGIN", 1.0f);
        } else if (!finished && !paused) {
            // No banner while the battle runs.
        }
        draw_battle_result(battle, info, mouse);
        EndDrawing();

        if (!finished) {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        } else {
            SetMouseCursor(point_in(battle_continue_button(width, height), mouse) ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        }
    }

    UnloadModel(terrain);
}

}  // namespace


struct PendingAttack {
    bool active = false;
    bool field = false;       // true = field battle against target_army on a tile
    int army = -1;
    int target = -1;          // target province (settlement attack or defender's province)
    int target_army = -1;     // defender army (settlement defender or field defender)
    int tile_x = -1;
    int tile_z = -1;
};

struct AttackModalLayout {
    Rectangle fight = {};
    Rectangle auto_resolve = {};
    Rectangle bombard = {};
    Rectangle besiege = {};
    Rectangle cancel = {};
    bool can_bombard = false;
};

AttackModalLayout attack_modal_layout(int width, int height, bool can_bombard) {
    AttackModalLayout layout;
    layout.can_bombard = can_bombard;
    const float center_x = static_cast<float>(width) * 0.5f;
    const float center_y = static_cast<float>(height) * 0.5f;
    layout.fight = Rectangle{center_x - 292.0f, center_y + 48.0f, 256.0f, 50.0f};
    layout.auto_resolve = Rectangle{center_x + 36.0f, center_y + 48.0f, 256.0f, 50.0f};
    if (can_bombard) {
        layout.bombard = Rectangle{center_x - 238.0f, center_y + 116.0f, 230.0f, 42.0f};
        layout.besiege = Rectangle{center_x + 8.0f, center_y + 116.0f, 230.0f, 42.0f};
        layout.cancel = Rectangle{center_x - 70.0f, center_y + 170.0f, 140.0f, 36.0f};
    } else {
        layout.cancel = Rectangle{center_x - 70.0f, center_y + 116.0f, 140.0f, 36.0f};
    }
    return layout;
}

struct PlayerBattleResult {
    bool fought = false;
    bool won = false;
    std::string message;
};

PlayerBattleResult fight_player_battle(World& world, int army_index, int target_province) {
    PlayerBattleResult result;
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    const Province& target = world.provinces[static_cast<std::size_t>(target_province)];
    const int target_tile_x = settlement_tile_x(world, target_province);
    const int target_tile_z = settlement_tile_z(world, target_province);
    const int defender_army = army_at_tile(world, target_tile_x, target_tile_z);
    BattleScreenInfo info;
    info.title = "BATTLE FOR " + target.name;
    info.attacker_name = army.name;
    info.defender_name = defender_army >= 0 ? world.armies[static_cast<std::size_t>(defender_army)].name
                                           : "Garrison of " + target.settlement;
    info.attacker_general = army.general;
    info.defender_general = defender_army >= 0 ? world.armies[static_cast<std::size_t>(defender_army)].general
                                               : "the garrison";
    info.attacker_faction = world.factions[static_cast<std::size_t>(army.faction)].name;
    info.defender_faction = world.factions[static_cast<std::size_t>(target.owner)].name;
    info.attacker_color = to_color(world.factions[static_cast<std::size_t>(army.faction)].color);
    info.defender_color = to_color(world.factions[static_cast<std::size_t>(target.owner)].color);
    info.attacker_faction_id = army.faction;
    info.defender_faction_id = target.owner;

    BattleSetup setup;
    setup.company_defs = world.company_defs;
    setup.attacker_strength = army.strength;
    setup.defender_strength = defense_strength_at_tile(world, target_province, target_tile_x, target_tile_z);
    setup.attacker_command = effective_command(world, army);
    setup.defender_command = defender_army >= 0 ? effective_command(world, world.armies[static_cast<std::size_t>(defender_army)]) : 0;
    setup.attacker_morale_bonus = battle_morale_bonus(world, army);
    setup.defender_morale_bonus = defender_army >= 0
        ? battle_morale_bonus(world, world.armies[static_cast<std::size_t>(defender_army)]) : 0;
    setup.defender_site_morale_bonus = river_morale_bonus(world, target_province);
    setup.attacker_companies = army.companies;
    setup.site_elevation = campaign_battle_site_tile(world, target_tile_x, target_tile_z);
    setup.site_river = !target.river.empty();
    setup.defender_companies = defender_army >= 0
        ? world.armies[static_cast<std::size_t>(defender_army)].companies : std::vector<int>{};
    add_companies(setup.defender_companies, default_composition(target.garrison, world.company_defs));
    add_companies(setup.defender_companies, default_composition(walls_bonus(world, target), world.company_defs));
    add_companies(setup.defender_companies, default_composition(river_defence_bonus(world, target_province), world.company_defs));
    setup.seed = static_cast<std::uint32_t>(world.year * 131 + world.turn * 17 + world.season * 31 +
                                           target_province * 101 + army_index * 7 + army.strength * 13);
    Battle battle = make_battle(setup);
    run_battle_screen(battle, info);
    if (battle.outcome == BattleOutcome::Ongoing) {
        return result;
    }
    result.fought = true;
    result.won = battle.outcome == BattleOutcome::Victory;
    result.message = apply_province_battle_result_tile(world, army_index, target_province, result.won,
                                                       battle_side_survival(battle, BattleSide::Player),
                                                       battle_side_survival(battle, BattleSide::Enemy));
    return result;
}

PlayerBattleResult fight_player_field_battle(World& world, int army_index, int defender_army_index) {
    PlayerBattleResult result;
    if (army_index < 0 || defender_army_index < 0 || army_index >= static_cast<int>(world.armies.size()) ||
        defender_army_index >= static_cast<int>(world.armies.size())) {
        return result;
    }
    Army& army = world.armies[static_cast<std::size_t>(army_index)];
    Army& enemy = world.armies[static_cast<std::size_t>(defender_army_index)];
    if (army.strength <= 0 || enemy.strength <= 0) {
        return result;
    }
    const Province& province = world.provinces[static_cast<std::size_t>(enemy.province)];
    const int tile_x = enemy.tile_x;
    const int tile_z = enemy.tile_z;
    BattleScreenInfo info;
    info.title = "FIELD BATTLE IN " + province.name;
    info.attacker_name = army.name;
    info.defender_name = enemy.name;
    info.attacker_general = army.general;
    info.defender_general = enemy.general;
    info.attacker_faction = world.factions[static_cast<std::size_t>(army.faction)].name;
    info.defender_faction = world.factions[static_cast<std::size_t>(enemy.faction)].name;
    info.attacker_color = to_color(world.factions[static_cast<std::size_t>(army.faction)].color);
    info.defender_color = to_color(world.factions[static_cast<std::size_t>(enemy.faction)].color);
    info.attacker_faction_id = army.faction;
    info.defender_faction_id = enemy.faction;

    BattleSetup setup;
    setup.company_defs = world.company_defs;
    const std::vector<int> attacker_group = field_battle_group(world, army_index, enemy.province);
    const std::vector<int> defender_group = field_battle_group(world, defender_army_index, enemy.province);
    gather_field_side(world, attacker_group, setup.attacker_strength, setup.attacker_command,
                      setup.attacker_morale_bonus, setup.attacker_companies);
    gather_field_side(world, defender_group, setup.defender_strength, setup.defender_command,
                      setup.defender_morale_bonus, setup.defender_companies);
    info.attacker_name = group_battle_name(world, army_index, attacker_group);
    info.defender_name = group_battle_name(world, defender_army_index, defender_group);
    setup.site_elevation = campaign_battle_site_tile(world, tile_x, tile_z);
    setup.site_river = !province.river.empty();
    setup.defender_site_morale_bonus = river_morale_bonus(world, enemy.province);
    add_companies(setup.defender_companies, default_composition(river_defence_bonus(world, enemy.province), world.company_defs));
    setup.seed = static_cast<std::uint32_t>(world.year * 131 + world.turn * 17 + world.season * 31 +
                                           enemy.province * 101 + army_index * 7 + enemy.province * 3 + tile_x * 5 +
                                           tile_z * 7);
    Battle battle = make_battle(setup);
    run_battle_screen(battle, info);
    if (battle.outcome == BattleOutcome::Ongoing) {
        return result;
    }
    result.fought = true;
    result.won = battle.outcome == BattleOutcome::Victory;
    result.message = apply_field_battle_result(world, army_index, defender_army_index, result.won,
                                               battle_side_survival(battle, BattleSide::Player),
                                               battle_side_survival(battle, BattleSide::Enemy));
    return result;
}

PlayerBattleResult fight_defense_battle(World& world, int attacker_index, int target_province) {
    PlayerBattleResult result;
    if (attacker_index < 0 || attacker_index >= static_cast<int>(world.armies.size()) || target_province < 0 ||
        target_province >= static_cast<int>(world.provinces.size())) {
        return result;
    }
    Army& enemy = world.armies[static_cast<std::size_t>(attacker_index)];
    Province& province = world.provinces[static_cast<std::size_t>(target_province)];
    const int tile_x = settlement_tile_x(world, target_province);
    const int tile_z = settlement_tile_z(world, target_province);
    const int defender_index = army_at_tile(world, tile_x, tile_z);
    if (enemy.strength <= 0 || province.owner != world.player_faction) {
        return result;
    }
    const Army* defender = (defender_index >= 0 && world.armies[static_cast<std::size_t>(defender_index)].faction == province.owner)
                               ? &world.armies[static_cast<std::size_t>(defender_index)] : nullptr;
    BattleScreenInfo info;
    info.title = "DEFENSE OF " + province.name;
    info.attacker_name = defender != nullptr ? defender->name : "Garrison of " + province.settlement;
    info.defender_name = enemy.name;
    info.attacker_general = defender != nullptr ? defender->general : "the garrison";
    info.defender_general = enemy.general;
    info.attacker_faction = world.factions[static_cast<std::size_t>(province.owner)].name;
    info.defender_faction = world.factions[static_cast<std::size_t>(enemy.faction)].name;
    info.attacker_color = to_color(world.factions[static_cast<std::size_t>(province.owner)].color);
    info.defender_color = to_color(world.factions[static_cast<std::size_t>(enemy.faction)].color);
    info.attacker_faction_id = province.owner;
    info.defender_faction_id = enemy.faction;

    BattleSetup setup;
    setup.company_defs = world.company_defs;
    setup.attacker_strength = defense_strength_at_tile(world, target_province, tile_x, tile_z);
    setup.attacker_companies = defender != nullptr ? defender->companies : std::vector<int>{};
    add_companies(setup.attacker_companies, default_composition(province.garrison, world.company_defs));
    add_companies(setup.attacker_companies, default_composition(walls_bonus(world, province), world.company_defs));
    add_companies(setup.attacker_companies, default_composition(river_defence_bonus(world, target_province), world.company_defs));
    setup.defender_strength = enemy.strength;
    setup.defender_companies = enemy.companies;
    setup.attacker_command = defender != nullptr ? effective_command(world, *defender) : 0;
    setup.defender_command = effective_command(world, enemy);
    setup.attacker_morale_bonus = defender != nullptr ? battle_morale_bonus(world, *defender) : 0;
    setup.defender_morale_bonus = battle_morale_bonus(world, enemy);
    setup.attacker_site_morale_bonus = river_morale_bonus(world, target_province);
    setup.site_elevation = campaign_battle_site_tile(world, tile_x, tile_z);
    setup.site_river = !province.river.empty();
    setup.seed = static_cast<std::uint32_t>(world.year * 131 + world.turn * 17 + world.season * 31 +
                                           target_province * 101 + attacker_index * 7 + enemy.strength * 13);
    Battle battle = make_battle(setup);
    run_battle_screen(battle, info);
    if (battle.outcome == BattleOutcome::Ongoing) {
        return result;
    }
    result.fought = true;
    result.won = battle.outcome == BattleOutcome::Victory;
    result.message = apply_defense_battle_result(world, attacker_index, target_province, result.won,
                                                 battle_side_survival(battle, BattleSide::Enemy),
                                                 battle_side_survival(battle, BattleSide::Player));
    return result;
}

PlayerBattleResult fight_field_defense_battle(World& world, int attacker_index, int defender_army_index) {
    PlayerBattleResult result;
    if (attacker_index < 0 || attacker_index >= static_cast<int>(world.armies.size()) || defender_army_index < 0 ||
        defender_army_index >= static_cast<int>(world.armies.size()) || attacker_index == defender_army_index) {
        return result;
    }
    Army& enemy = world.armies[static_cast<std::size_t>(attacker_index)];
    Army& defender = world.armies[static_cast<std::size_t>(defender_army_index)];
    if (enemy.strength <= 0 || defender.strength <= 0 || defender.faction != world.player_faction) {
        return result;
    }
    const int province_id = defender.province;
    const Province& province = world.provinces[static_cast<std::size_t>(province_id)];
    const int tile_x = defender.tile_x;
    const int tile_z = defender.tile_z;
    BattleScreenInfo info;
    info.title = "FIELD DEFENSE IN " + province.name;
    info.attacker_name = defender.name;
    info.defender_name = enemy.name;
    info.attacker_general = defender.general;
    info.defender_general = enemy.general;
    info.attacker_faction = world.factions[static_cast<std::size_t>(defender.faction)].name;
    info.defender_faction = world.factions[static_cast<std::size_t>(enemy.faction)].name;
    info.attacker_color = to_color(world.factions[static_cast<std::size_t>(defender.faction)].color);
    info.defender_color = to_color(world.factions[static_cast<std::size_t>(enemy.faction)].color);
    info.attacker_faction_id = defender.faction;
    info.defender_faction_id = enemy.faction;

    BattleSetup setup;
    setup.company_defs = world.company_defs;
    const std::vector<int> defender_group = field_battle_group(world, defender_army_index, province_id);
    const std::vector<int> attacker_group = field_battle_group(world, attacker_index, province_id);
    gather_field_side(world, defender_group, setup.attacker_strength, setup.attacker_command,
                      setup.attacker_morale_bonus, setup.attacker_companies);
    gather_field_side(world, attacker_group, setup.defender_strength, setup.defender_command,
                      setup.defender_morale_bonus, setup.defender_companies);
    info.attacker_name = group_battle_name(world, defender_army_index, defender_group);
    info.defender_name = group_battle_name(world, attacker_index, attacker_group);
    setup.attacker_site_morale_bonus = river_morale_bonus(world, province_id);
    add_companies(setup.attacker_companies, default_composition(river_defence_bonus(world, province_id), world.company_defs));
    setup.site_elevation = campaign_battle_site_tile(world, tile_x, tile_z);
    setup.site_river = !province.river.empty();
    setup.seed = static_cast<std::uint32_t>(world.year * 131 + world.turn * 17 + world.season * 31 +
                                           province_id * 101 + attacker_index * 7 + enemy.strength * 13 + tile_x * 5);
    Battle battle = make_battle(setup);
    run_battle_screen(battle, info);
    if (battle.outcome == BattleOutcome::Ongoing) {
        return result;
    }
    result.fought = true;
    result.won = battle.outcome == BattleOutcome::Victory;
    result.message = apply_field_battle_result(world, attacker_index, defender_army_index, !result.won,
                                               battle_side_survival(battle, BattleSide::Enemy),
                                               battle_side_survival(battle, BattleSide::Player));
    return result;
}

bool run_defense_prompt(const World& world, const PendingDefense& pending, bool& chose_fight) {
    const Province& target = world.provinces[static_cast<std::size_t>(pending.province)];
    const Army& enemy = world.armies[static_cast<std::size_t>(pending.attacker)];
    const int tile_x = pending.field ? pending.tile_x : settlement_tile_x(world, pending.province);
    const int tile_z = pending.field ? pending.tile_z : settlement_tile_z(world, pending.province);
    int defender_index = pending.field ? pending.defender_army : army_at_tile(world, tile_x, tile_z);
    if (defender_index < 0 || defender_index >= static_cast<int>(world.armies.size()) ||
        world.armies[static_cast<std::size_t>(defender_index)].strength <= 0 ||
        world.armies[static_cast<std::size_t>(defender_index)].faction != world.player_faction) {
        defender_index = -1;
    }
    const Army* defender = defender_index >= 0 ? &world.armies[static_cast<std::size_t>(defender_index)] : nullptr;
    const std::vector<int> field_attackers =
        pending.field ? field_battle_group(world, pending.attacker, pending.province) : std::vector<int>{};
    const std::vector<int> field_defenders =
        pending.field && defender_index >= 0 ? field_battle_group(world, defender_index, pending.province) : std::vector<int>{};
    const int defender_strength = pending.field
        ? (defender_index >= 0 ? field_battle_group_strength(world, defender_index, pending.province) : 0)
        : defense_strength_at_tile(world, pending.province, tile_x, tile_z);
    const int enemy_strength_show = pending.field ? field_battle_group_strength(world, pending.attacker, pending.province)
                                                  : enemy.strength;
    const int enemy_command_show = pending.field ? group_command(world, field_attackers, pending.attacker)
                                                 : effective_command(world, enemy);
    const int defender_command_show = pending.field && defender_index >= 0
        ? group_command(world, field_defenders, defender_index)
        : (defender != nullptr ? effective_command(world, *defender) : 0);
    bool first_frame = true;
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame) {
            if (IsKeyPressed(KEY_F)) {
                chose_fight = true;
                return true;
            }
            if (IsKeyPressed(KEY_A)) {
                chose_fight = false;
                return true;
            }
        }
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const AttackModalLayout layout = attack_modal_layout(width, height, false);
        if (!first_frame && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (point_in(layout.fight, mouse)) {
                chose_fight = true;
                play_click();
                return true;
            }
            if (point_in(layout.auto_resolve, mouse)) {
                chose_fight = false;
                play_click();
                return true;
            }
        }
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        DrawRectangle(0, 0, width, height, Color{4, 7, 8, 190});
        const Rectangle panel{static_cast<float>(width) * 0.5f - 410.0f, static_cast<float>(height) * 0.5f - 185.0f,
                              820.0f, 370.0f};
        draw_wood_panel(panel, kOldGold, true, 56.0f, 0.24f);
        DrawRectangle(panel.x + 24.0f, panel.y + 3.0f, panel.width - 48.0f, 2.0f, kAmberBright);
        draw_text_centered(g_fonts.sans_bold, "THE ITALIAN WARS", static_cast<float>(width) * 0.5f, panel.y + 23.0f,
                           15.0f, kSandDim, 2.4f);
        const std::string title = "DEFENSE OF " + (pending.field && defender != nullptr ? defender->name : target.name);
        draw_text_centered_shadow(g_fonts.display, title, static_cast<float>(width) * 0.5f, panel.y + 52.0f, 42.0f,
                                  kSand, 1.6f, 2.0f);
        draw_ornamental_divider(static_cast<float>(width) * 0.5f, panel.y + 106.0f, 460.0f);
        const std::string attacker_name_ui =
            pending.field ? group_battle_name(world, pending.attacker, field_attackers) : enemy.name;
        const std::string defender_name = pending.field && defender_index >= 0
            ? group_battle_name(world, defender_index, field_defenders)
            : (defender != nullptr ? defender->name
                                   : (pending.field ? std::string("No defender") : "Garrison of " + target.settlement));
        const std::string armies_line = attacker_name_ui + "  (" + std::to_string(enemy_strength_show) + ")   vs   " +
                                        defender_name + "  (" + std::to_string(defender_strength) + ")";
        draw_text_centered(g_fonts.sans, armies_line, static_cast<float>(width) * 0.5f, panel.y + 124.0f, 18.0f,
                           kSand, 0.3f);
        const std::string defender_general = defender != nullptr
            ? defender->general + " (Command " + std::to_string(defender_command_show) + ")"
            : std::string("no commander (Command 0)");
        const std::string generals_line = enemy.general + " (Command " + std::to_string(enemy_command_show) +
                                          ")   attacks   " + defender_general;
        draw_text_centered(g_fonts.sans, generals_line, static_cast<float>(width) * 0.5f, panel.y + 148.0f,
                           fit_text_size(g_fonts.sans, generals_line, 15.0f, panel.width - 260.0f, 0.3f, 10.0f),
                           kAmber, 0.3f);
        const Character* enemy_character = character_by_id(world, enemy.general_id);
        const Character* defender_character = defender != nullptr ? character_by_id(world, defender->general_id) : nullptr;
        if (enemy_character != nullptr) {
            draw_character_portrait(*enemy_character, Rectangle{panel.x + 42.0f, panel.y + 108.0f, 66.0f, 84.0f},
                                    Fade(to_color(world.factions[static_cast<std::size_t>(enemy.faction)].color), 0.85f));
        }
        if (defender_character != nullptr) {
            const int portrait_faction = defender != nullptr ? defender->faction : target.owner;
            draw_character_portrait(*defender_character,
                                    Rectangle{panel.x + panel.width - 108.0f, panel.y + 108.0f, 66.0f, 84.0f},
                                    Fade(to_color(world.factions[static_cast<std::size_t>(portrait_faction)].color), 0.85f));
        }
        draw_text_centered(g_fonts.sans,
                           pending.field ? "The enemy army is attacking your army in the field. Fight it or let the captains settle it."
                                         : "The enemy is attacking this settlement. Fight the field or let the captains settle it.",
                           static_cast<float>(width) * 0.5f, panel.y + 168.0f, 14.0f, kSandDim, 0.2f);
        draw_text_centered(g_fonts.sans_bold, "A 3D BATTLE TAKES A FEW MINUTES AND YOUR ORDERS MATTER.",
                           static_cast<float>(width) * 0.5f, panel.y + 190.0f, 14.0f, kAmber, 1.0f);
        if (!target.river.empty()) {
            const std::string river_text = pending.field
                ? "River " + target.river + ": +1 defender company and +4 morale in a fought battle"
                : "River " + target.river + ": +1 defence in auto-resolve; +1 defender company and +4 morale in battle";
            draw_text_centered(g_fonts.sans_bold, river_text, static_cast<float>(width) * 0.5f, panel.y + 210.0f,
                               fit_text_size(g_fonts.sans_bold, river_text, 13.0f, panel.width - 80.0f, 0.4f, 9.5f),
                               Color{126, 188, 204, 255}, 0.4f);
        }
        draw_action_button(layout.fight, "FIGHT BATTLE", point_in(layout.fight, mouse), true);
        draw_action_button(layout.auto_resolve, "AUTO-RESOLVE", point_in(layout.auto_resolve, mouse), false);
        draw_text_centered(g_fonts.sans, "F  fight   |   A  auto-resolve", static_cast<float>(width) * 0.5f,
                           panel.y + 370.0f - 28.0f, 14.0f, kSandDim, 0.3f);
        EndDrawing();
        first_frame = false;
    }
    return false;
}

std::string run_defense_phase(World& world) {
    std::string last_message;
    const std::vector<PendingDefense> pending = world.pending_defenses;
    for (const PendingDefense& defense : pending) {
        if (defense.attacker < 0 || defense.attacker >= static_cast<int>(world.armies.size()) ||
            defense.province < 0 || defense.province >= static_cast<int>(world.provinces.size())) {
            continue;
        }
        if (world.armies[static_cast<std::size_t>(defense.attacker)].strength <= 0) {
            continue;
        }
        if (defense.field) {
            if (defense.defender_army < 0 || defense.defender_army >= static_cast<int>(world.armies.size()) ||
                defense.defender_army == defense.attacker ||
                world.armies[static_cast<std::size_t>(defense.defender_army)].strength <= 0 ||
                world.armies[static_cast<std::size_t>(defense.defender_army)].faction != world.player_faction ||
                world.armies[static_cast<std::size_t>(defense.attacker)].faction == world.player_faction) {
                continue;
            }
            const Army& defender = world.armies[static_cast<std::size_t>(defense.defender_army)];
            const int defender_province = province_at_tile(world, defense.tile_x, defense.tile_z);
            if (defender_province < 0 || defender.tile_x != defense.tile_x || defender.tile_z != defense.tile_z ||
                defender_province != defense.province ||
                (defense.tile_x == settlement_tile_x(world, defender_province) &&
                 defense.tile_z == settlement_tile_z(world, defender_province))) {
                continue;
            }
        } else if (world.provinces[static_cast<std::size_t>(defense.province)].owner != world.player_faction) {
            continue;
        }
        bool fight = false;
        if (!run_defense_prompt(world, defense, fight)) {
            break;
        }
        std::string message;
        if (fight) {
            const PlayerBattleResult result = defense.field
                ? fight_field_defense_battle(world, defense.attacker, defense.defender_army)
                : fight_defense_battle(world, defense.attacker, defense.province);
            if (!result.fought) {
                continue;
            }
            message = result.message;
        } else {
            message = defense.field
                ? resolve_field_battle(world, defense.attacker, defense.defender_army)
                : resolve_province_attack_tile(world, defense.attacker, defense.province);
        }
        if (!message.empty()) {
            world.last_events.push_back(message);
            last_message = message;
        }
        if (world.result != GameResult::Ongoing) {
            break;
        }
    }
    world.pending_defenses.clear();
    return last_message;
}

void draw_attack_modal(const World& world, const PendingAttack& pending, const AttackModalLayout& layout, Vector2 mouse) {
    if (!pending.active) {
        return;
    }
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const Army& army = world.armies[static_cast<std::size_t>(pending.army)];
    const Province& target = world.provinces[static_cast<std::size_t>(pending.target)];
    int defender_army = pending.target_army;
    if (defender_army < 0 || defender_army >= static_cast<int>(world.armies.size()) || world.armies[static_cast<std::size_t>(defender_army)].strength <= 0) {
        defender_army = pending.field ? -1 : army_at_tile(world, pending.tile_x, pending.tile_z);
    }
    std::string defender_name = defender_army >= 0 ? world.armies[static_cast<std::size_t>(defender_army)].name
                                                   : (pending.field ? std::string("No defender") : "Garrison of " + target.settlement);
    const bool can_bombard = layout.can_bombard && !pending.field;
    const std::vector<int> field_attackers =
        pending.field ? field_battle_group(world, pending.army, pending.target) : std::vector<int>{};
    const std::vector<int> field_defenders =
        pending.field && defender_army >= 0 ? field_battle_group(world, defender_army, pending.target) : std::vector<int>{};
    std::string attacker_name = army.name;
    int attacker_strength = army.strength;
    int attacker_show_command = effective_command(world, army);
    int defender_show_command = defender_army >= 0
        ? effective_command(world, world.armies[static_cast<std::size_t>(defender_army)]) : 0;
    int target_defence = pending.field
        ? (defender_army >= 0 ? world.armies[static_cast<std::size_t>(defender_army)].strength : 0)
        : defense_strength_at_tile(world, pending.target, pending.tile_x, pending.tile_z);
    if (pending.field) {
        attacker_name = group_battle_name(world, pending.army, field_attackers);
        attacker_strength = field_battle_group_strength(world, pending.army, pending.target);
        attacker_show_command = group_command(world, field_attackers, pending.army);
        if (defender_army >= 0) {
            defender_name = group_battle_name(world, defender_army, field_defenders);
            target_defence = field_battle_group_strength(world, defender_army, pending.target);
            defender_show_command = group_command(world, field_defenders, defender_army);
        }
    }

    DrawRectangle(0, 0, width, height, Color{4, 7, 8, 190});
    const float panel_h = can_bombard ? 480.0f : 370.0f;
    const Rectangle panel{static_cast<float>(width) * 0.5f - 410.0f,
                          static_cast<float>(height) * 0.5f - panel_h * 0.5f, 820.0f, panel_h};
    draw_wood_panel(panel, kOldGold, true, 56.0f, 0.24f);
    DrawRectangle(panel.x + 24.0f, panel.y + 3.0f, panel.width - 48.0f, 2.0f, kAmberBright);
    draw_text_centered(g_fonts.sans_bold, "THE ITALIAN WARS", static_cast<float>(width) * 0.5f, panel.y + 23.0f, 15.0f, kSandDim, 2.4f);
    const std::string battle_title = (pending.field ? std::string("FIELD BATTLE IN ")
                                                     : std::string(can_bombard ? "SIEGE OF " : "BATTLE FOR ")) +
                                     target.name;
    draw_text_centered_shadow(g_fonts.display, battle_title,
                              static_cast<float>(width) * 0.5f, panel.y + 52.0f, 42.0f, kSand, 1.6f, 2.0f);
    draw_ornamental_divider(static_cast<float>(width) * 0.5f, panel.y + 106.0f, 460.0f);
    const std::string armies_line = attacker_name + "  (" + std::to_string(attacker_strength) + ")   vs   " +
                                    defender_name + "  (" + std::to_string(target_defence) + ")";
    draw_text_centered(g_fonts.sans, armies_line, static_cast<float>(width) * 0.5f, panel.y + 124.0f, 18.0f, kSand, 0.3f);
    const std::string defender_general = defender_army >= 0
        ? world.armies[static_cast<std::size_t>(defender_army)].general + " (Command " +
              std::to_string(defender_show_command) + ")"
        : std::string("no commander (Command 0)");
    const std::string generals_line = "General " + army.general + " (Command " +
                                      std::to_string(attacker_show_command) + ")   vs   " + defender_general;
    draw_text_centered(g_fonts.sans, generals_line, static_cast<float>(width) * 0.5f, panel.y + 148.0f,
                       fit_text_size(g_fonts.sans, generals_line, 15.0f, panel.width - 260.0f, 0.3f, 10.0f),
                       kAmber, 0.3f);
    const Character* attacker_character = character_by_id(world, army.general_id);
    const Character* defender_character =
        defender_army >= 0 ? character_by_id(world, world.armies[static_cast<std::size_t>(defender_army)].general_id)
                           : nullptr;
    if (attacker_character != nullptr) {
        draw_character_portrait(*attacker_character,
                                Rectangle{panel.x + 42.0f, panel.y + 108.0f, 66.0f, 84.0f},
                                Fade(to_color(world.factions[static_cast<std::size_t>(army.faction)].color), 0.85f));
    }
    if (defender_character != nullptr) {
        draw_character_portrait(*defender_character,
                                Rectangle{panel.x + panel.width - 108.0f, panel.y + 108.0f, 66.0f, 84.0f},
                                Fade(to_color(world.factions[static_cast<std::size_t>(target.owner)].color), 0.85f));
    }
    if (can_bombard) {
        const std::string walls_line = "Fortification " + std::to_string(fortification_level(world, target)) + "  (+" +
                                       std::to_string(walls_bonus(world, target)) +
                                       " defence)  -  bombard to breach, or storm now";
        draw_text_centered(g_fonts.sans_bold, walls_line, static_cast<float>(width) * 0.5f, panel.y + 188.0f,
                           14.0f, kAmber, 0.4f);
        draw_text_centered(g_fonts.sans, "Bombard: spend the move to lower the walls now.  Besiege: invest and reduce them each season.",
                           static_cast<float>(width) * 0.5f, panel.y + 210.0f, 13.0f, kSandDim, 0.2f);
    } else {
        draw_text_centered(g_fonts.sans,
                           pending.field ? "Fight the companies on the field, or let the captains settle it."
                                         : "Fight the companies in real time, or let the captains settle it.",
                           static_cast<float>(width) * 0.5f, panel.y + 168.0f, 14.0f, kSandDim, 0.2f);
        draw_text_centered(g_fonts.sans_bold, "A 3D BATTLE TAKES A FEW MINUTES AND YOUR ORDERS MATTER.",
                           static_cast<float>(width) * 0.5f, panel.y + 190.0f, 14.0f, kAmber, 1.0f);
    }
    if (!target.river.empty()) {
        const std::string river_text = pending.field
            ? "River " + target.river + ": +1 defender company and +4 morale in a fought battle"
            : "River " + target.river + ": +1 defence in auto-resolve; +1 defender company and +4 morale in battle";
        draw_text_centered(g_fonts.sans_bold, river_text, static_cast<float>(width) * 0.5f,
                           panel.y + (can_bombard ? 232.0f : 210.0f),
                           fit_text_size(g_fonts.sans_bold, river_text, 13.0f, panel.width - 80.0f, 0.4f, 9.5f),
                           Color{126, 188, 204, 255}, 0.4f);
    }
    draw_action_button(layout.fight, pending.field ? "FIGHT BATTLE" : "STORM / FIGHT", point_in(layout.fight, mouse), true);
    draw_action_button(layout.auto_resolve, "AUTO-RESOLVE", point_in(layout.auto_resolve, mouse), false);
    if (can_bombard) {
        draw_action_button(layout.bombard, "BOMBARD WALLS", point_in(layout.bombard, mouse), false);
        draw_action_button(layout.besiege, "BESIEGE", point_in(layout.besiege, mouse), false);
    }
    draw_action_button(layout.cancel, "CANCEL", point_in(layout.cancel, mouse), false);
    draw_text_centered(g_fonts.sans,
                       can_bombard ? "F  fight   |   A  auto-resolve   |   B  bombard   |   S  besiege   |   Esc  cancel"
                                   : "F  fight   |   A  auto-resolve   |   Esc  cancel",
                       static_cast<float>(width) * 0.5f, panel.y + panel_h - 28.0f, 14.0f, kSandDim, 0.3f);
}


Texture2D build_faction_map_texture(int map_w, int map_h, const std::vector<float>& elevation,
                                    const std::vector<int>& province_cells, const std::vector<int>& owners,
                                    const std::vector<Rgb>& colors, int selected, bool dim_others) {
    Image image = GenImageColor(map_w, map_h, Color{13, 30, 37, 255});
    const Color sea = Color{15, 35, 43, 255};
    for (int y = 0; y < map_h; ++y) {
        for (int x = 0; x < map_w; ++x) {
            const std::size_t index = static_cast<std::size_t>(y * map_w + x);
            const int province = province_cells[index];
            const std::size_t elevation_index = static_cast<std::size_t>(y * (map_w + 1) + x);
            const float depth = elevation_index < elevation.size() ? elevation[elevation_index] : 0.4f;
            if (province < 0 || province >= static_cast<int>(owners.size())) {
                Color c = mix_color(sea, Color{8, 18, 24, 255}, 0.35f + 0.35f * (1.0f - depth));
                ImageDrawPixel(&image, x, y, c);
                continue;
            }
            const int owner = owners[static_cast<std::size_t>(province)];
            Color color = to_color(colors.empty() ? Rgb{90, 90, 90}
                                                  : colors[static_cast<std::size_t>(std::clamp(owner, 0, static_cast<int>(colors.size()) - 1))]);
            color = shade(color, 0.62f + 0.42f * std::clamp(depth, 0.0f, 1.0f));
            if (selected >= 0 && dim_others && owner != selected) {
                color = mix_color(color, Color{17, 21, 22, 255}, 0.62f);
            }
            bool border = false;
            if (x + 1 < map_w && province_cells[index + 1] != province_cells[index]) border = true;
            if (y + 1 < map_h && province_cells[index + static_cast<std::size_t>(map_w)] != province_cells[index]) border = true;
            if (border) {
                color = shade(color, 0.55f);
            }
            ImageDrawPixel(&image, x, y, color);
        }
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    if (IsTextureValid(texture)) {
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    return texture;
}

std::vector<int> scenario_map_owners(const ScenarioDef& scenario) {
    std::vector<int> owners;
    owners.reserve(scenario.provinces.size());
    for (const ProvinceDef& province : scenario.provinces) {
        owners.push_back(province.owner);
    }
    return owners;
}

std::vector<Rgb> scenario_map_colors(const ScenarioDef& scenario) {
    std::vector<Rgb> colors;
    colors.reserve(scenario.powers.size());
    for (const PowerDef& power : scenario.powers) {
        colors.push_back(power.color);
    }
    return colors;
}

struct MapTextureCache {
    Texture2D texture{};
    std::string key;
};

MapTextureCache g_start_map_cache;

Texture2D start_map_texture(const ScenarioDef& scenario, int selected) {
    std::ostringstream key;
    key << scenario.id << "|" << selected;
    for (const ProvinceDef& province : scenario.provinces) {
        key << "|" << province.owner << "," << province.seed_x << "," << province.seed_y;
    }
    for (const PowerDef& power : scenario.powers) {
        key << "|" << power.color.r << "," << power.color.g << "," << power.color.b;
    }
    if (key.str() != g_start_map_cache.key) {
        if (IsTextureValid(g_start_map_cache.texture)) {
            UnloadTexture(g_start_map_cache.texture);
        }
        g_start_map_cache.texture = build_faction_map_texture(
            scenario.map.width, scenario.map.height, scenario.map.elevation, scenario.map.province_cells,
            scenario_map_owners(scenario), scenario_map_colors(scenario), selected, true);
        g_start_map_cache.key = key.str();
    }
    return g_start_map_cache.texture;
}

void draw_map_rivers(Rectangle map, bool labels, int map_w, int map_h, const std::vector<RiverDef>& rivers) {
    for (const RiverDef& river : rivers) {
        if (river.points.size() < 2) {
            continue;
        }
        std::vector<Vector2> points;
        points.reserve(river.points.size());
        for (const std::pair<float, float>& point : river.points) {
            points.push_back(Vector2{map.x + point.first / static_cast<float>(map_w) * map.width,
                                     map.y + point.second / static_cast<float>(map_h) * map.height});
        }
        for (std::size_t i = 0; i + 1 < points.size(); ++i) {
            DrawLineEx(points[i], points[i + 1], std::max(1.8f, map.width / 180.0f), Color{18, 48, 62, 235});
        }
        for (std::size_t i = 0; i + 1 < points.size(); ++i) {
            DrawLineEx(points[i], points[i + 1], std::max(1.0f, map.width / 330.0f), Color{93, 166, 190, 255});
        }
        if (labels && map.width >= 330.0f && points.size() >= 2) {
            const Vector2 mid = points[points.size() / 2];
            draw_text_centered_shadow(g_fonts.sans_bold, river.name, mid.x, mid.y - 9.0f,
                                      map.width >= 500.0f ? 11.0f : 9.5f, Color{171, 216, 224, 255}, 0.2f, 1.0f);
        }
    }
}

Vector2 seed_on_map(Rectangle map, int seed_x, int seed_y, int map_w, int map_h) {
    return Vector2{map.x + (static_cast<float>(seed_x) + 0.5f) * map.width / static_cast<float>(map_w),
                   map.y + (static_cast<float>(seed_y) + 0.5f) * map.height / static_cast<float>(map_h)};
}

void draw_map_settlement_label(Rectangle map, const ProvinceDef& province, const std::string& text, Color color,
                               float size, bool goal, int map_w, int map_h) {
    const Vector2 point = seed_on_map(map, province.seed_x, province.seed_y, map_w, map_h);
    if (goal) {
        DrawRing(point, 5.0f, 7.5f, 0.0f, 360.0f, 24, kAmberBright);
        DrawRing(point, 7.5f, 9.0f, 0.0f, 360.0f, 24, Fade(kInk, 0.8f));
    } else {
        DrawCircleV(point, 4.2f, color);
        DrawRing(point, 4.2f, 6.0f, 0.0f, 360.0f, 24, Fade(kInk, 0.85f));
    }
    const float center_x = std::clamp(point.x, map.x + 34.0f, map.x + map.width - 34.0f);
    const float label_y = point.y + (goal ? 10.0f : 6.0f);
    draw_text_centered_shadow(g_fonts.sans_bold, text, center_x, label_y, size, color, 0.2f, 1.0f);
}

void draw_legend_row(float x, float y, Color color, const std::string& label, bool selected, float size) {
    const Color text_color = selected ? kAmberBright : kSand;
    DrawRectangleRec(Rectangle{x, y + 2.0f, 13.0f, 13.0f}, color);
    DrawRectangleLinesEx(Rectangle{x, y + 2.0f, 13.0f, 13.0f}, 1.0f, Fade(kInk, 0.75f));
    draw_text(g_fonts.sans_bold, label, Vector2{x + 20.0f, y}, size, text_color, 0.2f);
}

void draw_faction_map_panel(Rectangle panel, const ScenarioDef& scenario, const World* world, int selected,
                            bool campaign, Texture2D map_texture) {
    draw_wood_panel(panel, kOldGold, true, 26.0f, 0.16f);
    const float pad = 16.0f;
    const float title_h = campaign ? 48.0f : 34.0f;
    const bool narrow = panel.width < panel.height * 1.12f;
    const int narrow_legend_rows = (std::max(1, static_cast<int>(scenario.powers.size())) + 1) / 2;
    const float map_size = narrow
        ? std::min(panel.width - pad * 2.0f,
                   panel.height - 175.0f - static_cast<float>(std::max(0, narrow_legend_rows - 2)) * 16.0f)
        : std::min(panel.height - title_h - pad * 1.5f, panel.width - 270.0f);
    Rectangle map;
    float info_x = 0.0f;
    float info_y = 0.0f;
    float info_w = 0.0f;
    if (narrow) {
        map = Rectangle{panel.x + (panel.width - map_size) * 0.5f, panel.y + title_h + 2.0f, map_size, map_size};
        info_x = panel.x + pad;
        info_y = map.y + map_size + 8.0f;
        info_w = panel.width - pad * 2.0f;
    } else {
        map = Rectangle{panel.x + pad, panel.y + title_h + 2.0f, map_size, map_size};
        info_x = map.x + map_size + 16.0f;
        info_y = map.y;
        info_w = panel.x + panel.width - pad - info_x;
    }
    draw_text_centered_shadow(g_fonts.display, campaign ? "FACTION MAP" : "WHERE THE POWERS STAND",
                              panel.x + panel.width * 0.5f, panel.y + (campaign ? 2.0f : 6.0f),
                              campaign ? 25.0f : 22.0f, Color{238, 221, 181, 255}, 1.6f, 1.5f);
    if (campaign) {
        draw_text_centered(g_fonts.sans, "Italy, " + std::to_string(scenario.year) +
                                              " — provinces coloured by their current owner",
                          panel.x + panel.width * 0.5f, panel.y + 32.0f, 11.5f, kSandDim, 0.2f);
    }
    draw_texture_rect(map, map_texture, Color{15, 32, 38, 255});
    DrawRectangleLinesEx(map, 1.5f, Fade(kOldGold, 0.85f));
    DrawRectangleLinesEx(Rectangle{map.x + 3.0f, map.y + 3.0f, map.width - 6.0f, map.height - 6.0f}, 1.0f,
                         Fade(kOldGold, 0.35f));
    draw_map_rivers(map, false, scenario.map.width, scenario.map.height, scenario.map.rivers);

    const PowerDef& chosen =
        scenario.powers[static_cast<std::size_t>(std::clamp(selected, 0, static_cast<int>(scenario.powers.size()) - 1))];
    const float label_size = narrow ? 9.5f : (map_size > 500.0f ? 12.0f : 10.5f);
    if (campaign) {
        const int player = world != nullptr ? world->player_faction : selected;
        for (int i = 0; i < static_cast<int>(scenario.provinces.size()); ++i) {
            const ProvinceDef& province = scenario.provinces[static_cast<std::size_t>(i)];
            const bool is_player_capital = province.owner == player && world != nullptr &&
                                          world->factions[static_cast<std::size_t>(player)].capital_province == i;
            draw_map_settlement_label(map, province, province.settlement, is_player_capital ? kAmberBright : kSand,
                                      label_size, is_player_capital, scenario.map.width, scenario.map.height);
        }
    } else {
        for (int i = 0; i < static_cast<int>(scenario.provinces.size()); ++i) {
            const ProvinceDef& province = scenario.provinces[static_cast<std::size_t>(i)];
            if (province.owner == selected) {
                draw_map_settlement_label(map, province, province.settlement, kSand, label_size, false,
                                          scenario.map.width, scenario.map.height);
            }
        }
        for (int p = 0; p < static_cast<int>(scenario.powers.size()); ++p) {
            if (p == selected) continue;
            const int capital = scenario.powers[static_cast<std::size_t>(p)].capital_province;
            if (capital >= 0 && capital < static_cast<int>(scenario.provinces.size())) {
                draw_map_settlement_label(map, scenario.provinces[static_cast<std::size_t>(capital)],
                                          scenario.provinces[static_cast<std::size_t>(capital)].settlement, kAmberBright,
                                          label_size, true, scenario.map.width, scenario.map.height);
            }
        }
    }

    const float name_size = narrow ? 18.0f : 25.0f;
    const float body_size = narrow ? 11.0f : 14.0f;
    const float row = narrow ? 14.0f : 19.0f;
    draw_text(g_fonts.serif, chosen.name, Vector2{info_x, info_y}, name_size,
              to_color(chosen.color), 0.2f);
    draw_text(g_fonts.sans, "Seat: " + chosen.seat, Vector2{info_x, info_y + row * 1.35f}, body_size,
              to_color(chosen.color), 0.2f);
    std::string start_list;
    for (int i = 0; i < static_cast<int>(scenario.provinces.size()); ++i) {
        const ProvinceDef& province = scenario.provinces[static_cast<std::size_t>(i)];
        if (province.owner == selected) {
            if (!start_list.empty()) start_list += ", ";
            start_list += province.settlement;
        }
    }
    draw_text(g_fonts.sans, "Start: " + start_list, Vector2{info_x, info_y + row * 2.7f}, body_size, kSand, 0.2f);
    std::string goal_list;
    int goal_total = 0;
    for (int p = 0; p < static_cast<int>(scenario.powers.size()); ++p) {
        if (p == selected) continue;
        const int capital = scenario.powers[static_cast<std::size_t>(p)].capital_province;
        if (capital >= 0 && capital < static_cast<int>(scenario.provinces.size())) {
            if (goal_total < 6) {
                if (!goal_list.empty()) goal_list += ", ";
                goal_list += scenario.provinces[static_cast<std::size_t>(capital)].settlement;
            }
            ++goal_total;
        }
    }
    if (goal_total > 6) {
        goal_list += " and " + std::to_string(goal_total - 6) + " more";
    }
    const std::string goal_text = "Goal: hold " + goal_list;
    draw_text(g_fonts.sans, goal_text,
              Vector2{info_x, info_y + row * 4.0f}, fit_text_size(g_fonts.sans, goal_text, body_size, info_w, 0.2f, 9.0f),
              kSandDim, 0.2f);

    float legend_y = info_y + row * 5.30f;
    if (!campaign && !narrow) {
        std::string selected_rivers;
        for (int i = 0; i < static_cast<int>(scenario.provinces.size()); ++i) {
            const ProvinceDef& province = scenario.provinces[static_cast<std::size_t>(i)];
            if (province.owner == selected && !province.river.empty() &&
                selected_rivers.find(province.river) == std::string::npos) {
                if (!selected_rivers.empty()) selected_rivers += ", ";
                selected_rivers += province.river;
            }
        }
        draw_text(g_fonts.sans, "Rivers: " + (selected_rivers.empty() ? std::string("none") : selected_rivers),
                  Vector2{info_x, info_y + row * 4.0f + (row < 18.0f ? 15.0f : 20.0f)}, body_size,
                  Color{126, 188, 204, 255}, 0.2f);
        legend_y = info_y + row * 6.65f;
    }
    draw_text(g_fonts.sans_bold, campaign ? "POWERS" : "LEGEND", Vector2{info_x, legend_y}, narrow ? 10.0f : 12.0f,
              kSandDim, 0.8f);
    const int power_count = static_cast<int>(scenario.powers.size());
    if (narrow) {
        for (int p = 0; p < power_count; ++p) {
            const float x = info_x + static_cast<float>(p % 2) * (info_w * 0.5f);
            const float y = legend_y + 17.0f + static_cast<float>(p / 2) * 16.0f;
            const std::string name = fit_text_size(g_fonts.sans, scenario.powers[static_cast<std::size_t>(p)].name,
                                                   10.0f, info_w * 0.5f - 22.0f, 0.2f, 7.0f) > 0.0f
                                         ? scenario.powers[static_cast<std::size_t>(p)].name
                                         : scenario.powers[static_cast<std::size_t>(p)].name;
            draw_legend_row(x, y, to_color(scenario.powers[static_cast<std::size_t>(p)].color), name, p == selected,
                            10.0f);
        }
    } else {
        const int max_legend_rows = std::max(1, static_cast<int>((panel.y + panel.height - 70.0f - legend_y - 22.0f) / 21.0f));
        const int shown_powers = std::min(power_count, max_legend_rows);
        for (int p = 0; p < shown_powers; ++p) {
            const float y = legend_y + 22.0f + static_cast<float>(p) * 21.0f;
            std::string label = scenario.powers[static_cast<std::size_t>(p)].name;
            if (campaign && world != nullptr) {
                int count = 0;
                for (const Province& province : world->provinces) {
                    if (province.owner == p) ++count;
                }
                label += "  —  " + std::to_string(count) + " provinces  ·  " +
                         std::to_string(world->factions[static_cast<std::size_t>(p)].treasury) + " gold";
            }
            draw_legend_row(info_x, y, to_color(scenario.powers[static_cast<std::size_t>(p)].color), label,
                            p == (campaign ? (world != nullptr ? world->player_faction : selected) : selected), 11.5f);
        }
        if (power_count > shown_powers) {
            const float y = legend_y + 22.0f + static_cast<float>(shown_powers) * 21.0f;
            draw_text(g_fonts.sans, "+ " + std::to_string(power_count - shown_powers) + " more powers (see the choose-power pages)",
                      Vector2{info_x, y}, 11.5f, kSandDim, 0.2f);
        }
        if (campaign) {
            std::string river_line = "Rivers: ";
            for (std::size_t r = 0; r < scenario.map.rivers.size(); ++r) {
                if (r != 0) river_line += ", ";
                river_line += scenario.map.rivers[r].name;
            }
            draw_wrapped_text(g_fonts.sans, river_line, Vector2{info_x, legend_y + 22.0f + static_cast<float>(power_count) * 21.0f + 12.0f},
                              info_w, 11.5f, Color{126, 188, 204, 255}, 0.2f, 3.0f);
        }
    }
    if (campaign) {
        draw_text_centered(g_fonts.sans, "V or Esc close   |   provinces are coloured by their current owner",
                           panel.x + panel.width * 0.5f, panel.y + panel.height - 24.0f, 12.5f, kSandDim, 0.3f);
    }
}

void run_faction_map_overlay(const World& world, const ScenarioDef& scenario) {
    std::vector<int> owners;
    owners.reserve(world.provinces.size());
    for (const Province& province : world.provinces) {
        owners.push_back(province.owner);
    }
    std::vector<Rgb> colors;
    colors.reserve(world.factions.size());
    for (const Faction& faction : world.factions) {
        colors.push_back(faction.color);
    }
    Texture2D map_texture = build_faction_map_texture(world.map_w, world.map_h, world.elevation, world.province, owners,
                                                      colors, -1, false);
    bool first_frame = true;
    while (!WindowShouldClose()) {
        update_audio();
        if (!first_frame && (IsKeyPressed(KEY_V) || IsKeyPressed(KEY_ESCAPE))) {
            break;
        }
        first_frame = false;
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        DrawRectangle(0, 0, width, height, Fade(kInk, 0.86f));
        const Rectangle panel{width * 0.06f, height * 0.07f, width * 0.88f, height * 0.86f};
        draw_faction_map_panel(panel, scenario, &world, world.player_faction, true, map_texture);
        EndDrawing();
    }
    if (IsTextureValid(map_texture)) {
        UnloadTexture(map_texture);
    }
}

struct StartLayout {
    std::vector<Rectangle> cards;
    Rectangle begin = {};
    Rectangle map = {};
    int first_power = 0;
    int page = 0;
    int page_count = 1;
    int per_page = 4;
    bool compact = false;
    float offset = 0.0f;
};

StartLayout start_layout(int width, int height, int power_count, int page) {
    StartLayout layout;
    power_count = std::max(1, power_count);
    layout.per_page = 4;
    layout.page_count = std::max(1, (power_count + layout.per_page - 1) / layout.per_page);
    layout.page = std::clamp(page, 0, layout.page_count - 1);
    layout.first_power = layout.page * layout.per_page;
    const int page_cards = std::min(layout.per_page, power_count - layout.first_power);
    const int rows = layout.page_count > 1 ? 2 : (power_count + 1) / 2;
    // Two-column power selection: the cards on the left and a locator map on
    // the right. Four powers keep the original 2x2 geometry; larger catalogs
    // add rows and shrink each card to fit.
    if (width >= 1280 && height >= 760) {
        layout.compact = false;
        const float margin = 40.0f;
        const float top = std::max(216.0f, static_cast<float>(height) * 0.225f);
        const float content_bottom = static_cast<float>(height) - 150.0f;
        const float content_h = content_bottom - top;
        const float gap = 18.0f;
        const float left_w = std::clamp(static_cast<float>(width) * 0.42f, 560.0f, 780.0f);
        const float card_w = (left_w - gap) * 0.5f;
        const float card_h = (content_h - gap * static_cast<float>(rows - 1)) / static_cast<float>(rows);
        layout.cards.resize(static_cast<std::size_t>(page_cards));
        for (int i = 0; i < page_cards; ++i) {
            const int column = i % 2;
            const int row = i / 2;
            layout.cards[static_cast<std::size_t>(i)] =
                Rectangle{margin + static_cast<float>(column) * (card_w + gap),
                          top + static_cast<float>(row) * (card_h + gap), card_w, card_h};
        }
        layout.map = Rectangle{margin + left_w + 28.0f, top,
                               static_cast<float>(width) - margin * 2.0f - left_w - 28.0f, content_h};
        layout.begin = Rectangle{static_cast<float>(width) * 0.5f - 140.0f, static_cast<float>(height) - 130.0f,
                                 280.0f, 48.0f};
    } else {
        layout.compact = true;
        const float margin = 20.0f;
        const float top = 118.0f;
        const float content_bottom = static_cast<float>(height) - 110.0f;
        const float content_h = content_bottom - top;
        const float gap = 12.0f;
        const float left_w = std::clamp(static_cast<float>(width) * 0.60f, 560.0f, 660.0f);
        const float card_w = (left_w - gap) * 0.5f;
        const float card_h = (content_h - gap * static_cast<float>(rows - 1)) / static_cast<float>(rows);
        layout.cards.resize(static_cast<std::size_t>(page_cards));
        for (int i = 0; i < page_cards; ++i) {
            const int column = i % 2;
            const int row = i / 2;
            layout.cards[static_cast<std::size_t>(i)] =
                Rectangle{margin + static_cast<float>(column) * (card_w + gap),
                          top + static_cast<float>(row) * (card_h + gap), card_w, card_h};
        }
        layout.map = Rectangle{margin + left_w + 14.0f, top,
                               static_cast<float>(width) - margin * 2.0f - left_w - 14.0f, content_h};
        layout.begin = Rectangle{static_cast<float>(width) * 0.5f - 130.0f, static_cast<float>(height) - 70.0f,
                                 260.0f, 46.0f};
    }
    return layout;
}

void draw_start_screen(int selected, const StartLayout& layout, Vector2 mouse, const ScenarioDef& scenario) {
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    draw_title_backdrop(width, height);
    DrawRectangle(0, 0, width, 3, Fade(kOldGold, 0.80f));

    const bool tall = height >= 1000;
    const float title_size = layout.compact ? 40.0f : (tall ? 72.0f : 62.0f);
    const float title_y = layout.compact ? 22.0f : (tall ? 64.0f : 42.0f);
    std::string campaign_title = scenario.title;
    for (char& c : campaign_title) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    const float fitted_title = fit_text_size(g_fonts.display, campaign_title, title_size,
                                             static_cast<float>(width) - 80.0f, layout.compact ? 2.0f : 4.0f, 16.0f);
    draw_text_centered_shadow(g_fonts.display, campaign_title, static_cast<float>(width) * 0.5f, title_y, fitted_title,
                              Color{238, 221, 181, 255}, layout.compact ? 2.0f : 4.0f, layout.compact ? 1.5f : 2.6f);
    const float subtitle_y = layout.compact ? 72.0f : title_y + (tall ? 98.0f : 88.0f);
    std::string region_title = scenario.map.id == "italy_1508" ? std::string("ITALY") : scenario.map.id;
    for (char& c : region_title) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    for (char& c : region_title) {
        if (c == '_') c = ' ';
    }
    draw_text_centered(g_fonts.serif, region_title + ", " + std::to_string(scenario.year), static_cast<float>(width) * 0.5f,
                       subtitle_y, layout.compact ? 16.0f : (tall ? 24.0f : 21.0f), kAmber,
                       layout.compact ? 2.4f : 3.8f);
    draw_text_centered(g_fonts.sans_bold, "CHOOSE A POWER", static_cast<float>(width) * 0.5f,
                       layout.compact ? 108.0f : subtitle_y + 40.0f,
                       layout.compact ? 14.0f : 17.0f, kSand, 2.2f);
    if (layout.page_count > 1) {
        const int first_shown = layout.first_power + 1;
        const int last_shown = layout.first_power + static_cast<int>(layout.cards.size());
        const std::string pager = "POWERS " + std::to_string(first_shown) + " - " + std::to_string(last_shown) + " of " +
                                  std::to_string(scenario.powers.size()) + "   [ ] or Left / Right to page";
        draw_text_centered(g_fonts.sans, pager, static_cast<float>(width) * 0.5f,
                           layout.compact ? 130.0f : subtitle_y + 64.0f, 11.5f, kAmber, 0.5f);
    }

    for (int i = 0; i < static_cast<int>(layout.cards.size()); ++i) {
        const int power_index = layout.first_power + i;
        if (power_index >= static_cast<int>(scenario.powers.size())) {
            break;
        }
        const PowerDef& card = scenario.powers[static_cast<std::size_t>(power_index)];
        const Rectangle rect = layout.cards[static_cast<std::size_t>(i)];
        const bool chosen = power_index == selected;
        const bool hovered = point_in(rect, mouse);
        const Color faction = to_color(card.color);
        const Color border = chosen ? kAmberBright : (hovered ? kOldGold : Color{105, 82, 51, 255});
        draw_wood_panel(rect, border, true, layout.compact ? 26.0f : 34.0f, chosen ? 0.06f : 0.24f);
        DrawRectangle(rect.x + 6.0f, rect.y + 6.0f, rect.width - 12.0f, 5.0f, faction);
        DrawRectangle(rect.x + 6.0f, rect.y + 11.0f, rect.width - 12.0f, 1.0f, Fade(kOldGold, 0.70f));

        const bool small = rect.height < 300.0f;
        const bool show_seat = rect.height >= 110.0f;
        const bool show_tagline1 = rect.height >= 140.0f;
        const bool show_tagline2 = rect.height >= 150.0f;
        const bool show_tagline3 = rect.height >= 185.0f;
        const bool ultra = !show_seat;
        const float crest_x = rect.x + (small ? 32.0f : 42.0f);
        const float crest_y = rect.y + (small ? 42.0f : 54.0f);
        const float crest_r = small ? 16.0f : 22.0f;
        if (!draw_crest(power_index, crest_x, crest_y, small ? 50.0f : 68.0f)) {
            DrawCircleV(Vector2{crest_x, crest_y}, crest_r, faction);
            DrawRing(Vector2{crest_x, crest_y}, crest_r + 1.0f, crest_r + 3.5f, 0.0f, 360.0f, 40,
                     chosen ? kAmberBright : Fade(faction, 0.8f));
            draw_text_centered(g_fonts.serif, card.name.substr(0, 1), crest_x, crest_y - crest_r * 0.62f,
                               small ? 19.0f : 26.0f, kInkText);
        }

        const float text_x = rect.x + (small ? 64.0f : 84.0f);
        draw_text(g_fonts.serif, card.name, Vector2{text_x, rect.y + (small ? 18.0f : 24.0f)},
                  small ? 21.0f : 27.0f, chosen ? kAmberBright : kSand, 0.3f);
        if (show_seat) {
            draw_text(g_fonts.sans, std::string("Seat: ") + card.seat,
                      Vector2{text_x, rect.y + (small ? 48.0f : 64.0f)},
                      small ? 12.0f : 15.0f, faction, 0.4f);
        }

        const float desc_y = rect.y + (small ? 76.0f : 104.0f);
        const float line_gap = small ? 16.0f : 23.0f;
        const float desc_size = small ? 12.5f : 15.5f;
        if (show_tagline1) {
            draw_text(g_fonts.sans, card.taglines[0], Vector2{rect.x + 22.0f, desc_y}, desc_size, kSand, 0.2f);
        }
        if (show_tagline2) {
            draw_text(g_fonts.sans, card.taglines[1], Vector2{rect.x + 22.0f, desc_y + line_gap}, desc_size, kSandDim, 0.2f);
        }
        if (show_tagline3) {
            draw_text(g_fonts.sans, card.taglines[2], Vector2{rect.x + 22.0f, desc_y + line_gap * 2.0f}, desc_size, kSandDim, 0.2f);
        }

        if (!small) {
            draw_ornamental_divider(rect.x + rect.width * 0.5f, desc_y + line_gap * 2.0f + 12.0f, rect.width - 54.0f);
        }
        const std::string detail = "Army " + std::to_string(card.starting_strength) + "   |   " +
                                   std::to_string(card.starting_provinces) + " provinces";
        draw_text(g_fonts.sans, detail,
                  Vector2{ultra ? text_x : rect.x + 22.0f, rect.y + rect.height - (small ? 46.0f : 52.0f)},
                  small ? 11.5f : 14.0f, kSandDim, 0.2f);
        draw_text(g_fonts.sans_bold, chosen ? "CHOSEN" : "CLICK TO CHOOSE",
                  Vector2{rect.x + (small ? 38.0f : 44.0f), rect.y + rect.height - (small ? 24.0f : 30.0f)},
                  small ? 10.5f : 12.5f, chosen ? kAmberBright : Fade(kSandDim, 0.8f), 1.0f);

        if (chosen) {
            DrawRectangleLinesEx(Rectangle{rect.x + 1.0f, rect.y + 1.0f, rect.width - 2.0f, rect.height - 2.0f}, 2.0f, kAmberBright);
        }
    }

    const Texture2D map_texture = start_map_texture(scenario, selected);
    draw_faction_map_panel(layout.map, scenario, nullptr, selected, false, map_texture);

    const bool begin_hovered = point_in(layout.begin, mouse);
    const Color begin_fill = begin_hovered ? kAmberBright : kAmber;
    DrawRectangleRounded(Rectangle{layout.begin.x, layout.begin.y + 3.0f, layout.begin.width, layout.begin.height}, 0.22f, 8, Fade(Color{0, 0, 0, 255}, 0.30f));
    DrawRectangleRounded(layout.begin, 0.22f, 8, begin_fill);
    DrawRectangleRoundedLinesEx(layout.begin, 0.22f, 8, 1.2f, begin_hovered ? kSand : Fade(kAmberBright, 0.65f));
    DrawLineEx(Vector2{layout.begin.x + 22.0f, layout.begin.y + 7.0f},
               Vector2{layout.begin.x + layout.begin.width - 22.0f, layout.begin.y + 7.0f}, 1.0f, Fade(kSand, 0.55f));
    const float begin_size = layout.compact ? 18.0f : 23.0f;
    const Vector2 begin_extent = measure(g_fonts.sans_bold, "BEGIN CAMPAIGN", begin_size, 1.8f);
    draw_text_centered(g_fonts.sans_bold, "BEGIN CAMPAIGN", layout.begin.x + layout.begin.width * 0.5f,
                       layout.begin.y + (layout.begin.height - begin_extent.y) * 0.5f, begin_size, kInkText, 1.8f);

    std::string footer = "1 - 4 choose on this page   |   [ ] or Left / Right page   |   Enter begin   |   Esc quit   |   M mute   |   W more works   -   original game, original assets   v" +
                         current_version();
    Color footer_color = Fade(kSandDim, 0.85f);
    const UpdateStatus update = update_status();
    if (update.state == UpdateState::Downloading) {
        footer = "Downloading update v" + update.version + "...";
    } else if (update.state == UpdateState::Ready) {
        footer = "Update v" + update.version + " downloaded - press U to restart and install";
        footer_color = kAmberBright;
    }
    DrawRectangle(0, layout.compact ? height - 24 : height - 56, width, layout.compact ? 24 : 56,
                  Fade(Color{5, 8, 9, 255}, 0.55f));
    draw_text_centered(g_fonts.sans, footer,
                       static_cast<float>(width) * 0.5f,
                       layout.compact ? static_cast<float>(height) - 23.0f : static_cast<float>(height) - 48.0f,
                       layout.compact ? 12.0f : 14.5f, footer_color, 0.3f);
}

// Curated, hardcoded links for the in-game More works overlay. No network
// request is made until the player asks to open a page.
constexpr const char* kMoreWorksGameHub = "https://github.com/unlimited-fun-ship-it/local-game-hub";
constexpr const char* kMoreWorksAll = "https://github.com/unlimited-fun-ship-it?tab=repositories";

void open_web_url(const char* url) {
#ifdef _WIN32
    const std::string command = std::string("start \"\" \"") + url + "\"";
#else
    const std::string command = std::string("xdg-open \"") + url + "\" >/dev/null 2>&1 &";
#endif
    const int rc = std::system(command.c_str());
    (void)rc;
}

void draw_more_works_overlay() {
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, width, height, Fade(kInk, 0.82f));
    const float panel_w = std::min(760.0f, static_cast<float>(width) - 80.0f);
    const float panel_h = 320.0f;
    const Rectangle panel{static_cast<float>(width) * 0.5f - panel_w * 0.5f,
                          static_cast<float>(height) * 0.5f - panel_h * 0.5f, panel_w, panel_h};
    draw_wood_panel(panel, kAmberBright, true, 34.0f, 0.12f);
    draw_text_centered_shadow(g_fonts.display, "MORE WORKS", static_cast<float>(width) * 0.5f,
                              panel.y + 34.0f, 36.0f, Color{238, 221, 181, 255}, 2.6f, 2.0f);
    draw_text_centered(g_fonts.sans, "Other things by this author - this list is hardcoded and offline",
                       static_cast<float>(width) * 0.5f, panel.y + 86.0f, 14.0f, kSandDim, 0.3f);
    draw_text(g_fonts.sans_bold, "1  -  local-game-hub", Vector2{panel.x + 64.0f, panel.y + 134.0f},
              20.0f, kAmberBright, 0.5f);
    draw_text(g_fonts.sans, "Little games.", Vector2{panel.x + 64.0f, panel.y + 160.0f}, 15.0f, kSand, 0.2f);
    draw_text(g_fonts.sans_bold, "2  -  All public projects", Vector2{panel.x + 64.0f, panel.y + 202.0f},
              20.0f, kAmberBright, 0.5f);
    draw_text(g_fonts.sans, "The full public portfolio on GitHub.", Vector2{panel.x + 64.0f, panel.y + 228.0f},
              15.0f, kSand, 0.2f);
    draw_text_centered(g_fonts.sans, "1 / 2 open the page in your browser   |   W or Esc close",
                       static_cast<float>(width) * 0.5f, panel.y + panel_h - 36.0f, 14.0f, kSandDim, 0.3f);
}

int run_start_screen(const ScenarioDef& scenario, bool check_updates) {
    int selected = 0;
    int power_page = 0;
    const int power_count = static_cast<int>(scenario.powers.size());
    const int power_page_count = std::max(1, (power_count + 3) / 4);
    if (check_updates) {
        begin_update_check();
    }
    bool show_more_works = false;
    while (!WindowShouldClose()) {
        update_audio();
        if (IsKeyPressed(KEY_M)) {
            toggle_mute();
        }
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const StartLayout layout = start_layout(width, height, power_count, power_page);
        selected = std::clamp(selected, 0, std::max(0, power_count - 1));
        if (selected < layout.first_power || selected >= layout.first_power + static_cast<int>(layout.cards.size())) {
            power_page = selected / 4;
        }

        const bool more_was_open = show_more_works;
        if (IsKeyPressed(KEY_W)) {
            show_more_works = !more_was_open;
        }
        if (show_more_works) {
            if (IsKeyPressed(KEY_ONE)) {
                open_web_url(kMoreWorksGameHub);
            }
            if (IsKeyPressed(KEY_TWO)) {
                open_web_url(kMoreWorksAll);
            }
            if (IsKeyPressed(KEY_ESCAPE) || (IsKeyPressed(KEY_W) && more_was_open)) {
                show_more_works = false;
            }
        }
        else {
            const int select_keys[4] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR};
            for (int i = 0; i < static_cast<int>(layout.cards.size()); ++i) {
                if (IsKeyPressed(select_keys[i])) {
                    selected = layout.first_power + i;
                }
            }
            if (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_LEFT)) {
                power_page = std::max(0, layout.page - 1);
                selected = power_page * 4;
            }
            if (IsKeyPressed(KEY_RIGHT_BRACKET) || IsKeyPressed(KEY_RIGHT)) {
                power_page = std::min(power_page_count - 1, layout.page + 1);
                selected = power_page * 4;
            }
            if (IsKeyPressed(KEY_U) && update_status().state == UpdateState::Ready) {
                const char* directory = GetApplicationDirectory();
                if (directory != nullptr && apply_ready_update(directory)) {
                    return -1;
                }
            }
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
                return selected;
            }
            if (IsKeyPressed(KEY_ESCAPE)) {
                return -1;
            }
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                for (int i = 0; i < static_cast<int>(layout.cards.size()); ++i) {
                    if (point_in(layout.cards[static_cast<std::size_t>(i)], mouse)) {
                        if (selected != layout.first_power + i) {
                            play_click();
                        }
                        selected = layout.first_power + i;
                    }
                }
                if (point_in(layout.begin, mouse)) {
                    play_click();
                    return selected;
                }
            }
        }

        BeginDrawing();
        ClearBackground(Color{7, 13, 15, 255});
        draw_start_screen(selected, layout, mouse, scenario);
        if (show_more_works) {
            draw_more_works_overlay();
        }
        EndDrawing();

        bool pointer = false;
        if (!show_more_works) {
            pointer = point_in(layout.begin, mouse);
            for (const Rectangle& card : layout.cards) {
                pointer = pointer || point_in(card, mouse);
            }
        }
        SetMouseCursor(pointer ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    }
    return -1;
}

std::string default_save_path() {
#ifdef _WIN32
    const char* appdata = std::getenv("APPDATA");
    if (appdata != nullptr && *appdata != '\0') {
        return (std::filesystem::path(appdata) / "italian-wars" / "campaign.save").string();
    }
    const char* profile = std::getenv("USERPROFILE");
    if (profile != nullptr && *profile != '\0') {
        return (std::filesystem::path(profile) / "Saved Games" / "italian-wars" / "campaign.save").string();
    }
#endif
    const char* home = std::getenv("HOME");
    if (home != nullptr && *home != '\0') {
        return (std::filesystem::path(home) / ".local" / "share" / "italian-wars" / "campaign.save").string();
    }
    return "campaign.save";
}

int main(int argc, char** argv) {
    std::string screenshot_path;
    int initial_selection = -1;
    int initial_faction = -1;
    bool faction_argument_set = false;
    bool initial_army = false;
    bool no_audio = false;
    bool no_update = false;
    std::string scenario_argument;
    std::string campaign_argument;
    std::vector<std::string> mod_arguments;
    bool check_scripts = false;
    bool check_scenario = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot_path = argv[++i];
        } else if (std::strcmp(argv[i], "--select") == 0 && i + 1 < argc) {
            initial_selection = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--army") == 0) {
            initial_army = true;
        } else if (std::strcmp(argv[i], "--faction") == 0 && i + 1 < argc) {
            initial_faction = std::atoi(argv[++i]);
            faction_argument_set = true;
        } else if (std::strcmp(argv[i], "--no-audio") == 0) {
            no_audio = true;
        } else if (std::strcmp(argv[i], "--no-update") == 0) {
            no_update = true;
        } else if (std::strcmp(argv[i], "--scenario") == 0 && i + 1 < argc) {
            scenario_argument = argv[++i];
        } else if (std::strcmp(argv[i], "--campaign") == 0) {
            if (i + 1 >= argc || argv[i + 1][0] == '-') {
                std::fprintf(stderr, "CAMPAIGN: --campaign requires a campaign id.\n");
                return 1;
            }
            campaign_argument = argv[++i];
        } else if (std::strcmp(argv[i], "--mod") == 0 && i + 1 < argc) {
            mod_arguments.push_back(argv[++i]);
        } else if (std::strcmp(argv[i], "--check-scripts") == 0) {
            check_scripts = true;
        } else if (std::strcmp(argv[i], "--check-scenario") == 0) {
            check_scenario = true;
        }
    }

    ScenarioDef scenario;
    bool scenario_preloaded = false;
    std::vector<ModManifest> active_mods;
    std::vector<std::string> patch_paths;
    if (!scenario_argument.empty() && !campaign_argument.empty()) {
        std::fprintf(stderr, "CAMPAIGN: --campaign and --scenario cannot be used together.\n");
        return 1;
    }
    if (!mod_arguments.empty()) {
        if (!scenario_argument.empty()) {
            std::fprintf(stderr, "MOD: --mod and --scenario cannot be used together.\n");
            return 1;
        }
        std::string error;
        if (!resolve_mod_chain(mod_arguments, active_mods, error)) {
            std::fprintf(stderr, "MOD: %s\n", error.c_str());
            return 1;
        }
        std::vector<ModManifest>& mods = active_mods;
        for (const ModManifest& mod : mods) {
            patch_paths.insert(patch_paths.end(), mod.patch_paths.begin(), mod.patch_paths.end());
        }
        for (const ModManifest& mod : mods) {
            bool found_assets = false;
            for (const std::string& relative : mod.asset_paths) {
                const std::filesystem::path candidate = std::filesystem::path(mod.mod_dir) / relative;
                if (std::filesystem::is_directory(candidate)) {
                    g_mod_asset_roots.push_back(candidate.string());
                    found_assets = true;
                    break;
                }
            }
            if (!found_assets) {
                const std::filesystem::path candidate = std::filesystem::path(mod.mod_dir) / "assets";
                if (std::filesystem::is_directory(candidate)) {
                    g_mod_asset_roots.push_back(candidate.string());
                }
            }
        }
        // Full-scenario mods: the last mod in resolved load order supplies the
        // scenario. Dependencies load first; later asset overlays win. With an
        // explicit --campaign, the campaign registry (base + active mods) is
        // consulted instead.
        if (campaign_argument.empty()) {
            const ModManifest* scenario_mod = nullptr;
            for (const ModManifest& mod : mods) {
                if (!mod.scenario_path.empty()) {
                    scenario_mod = &mod;
                }
            }
            if (scenario_mod != nullptr) {
                if (!load_scenario_with_patches(scenario_mod->scenario_path, patch_paths, scenario, error)) {
                    std::fprintf(stderr, "MOD: %s\n", error.c_str());
                    return 1;
                }
                scenario_preloaded = true;
            }
        }
        std::string names;
        for (const ModManifest& mod : mods) {
            if (!names.empty()) {
                names += " -> ";
            }
            names += mod.id;
        }
        if (campaign_argument.empty()) {
            const ModManifest* scenario_mod = nullptr;
            for (const ModManifest& mod : mods) {
                if (!mod.scenario_path.empty()) {
                    scenario_mod = &mod;
                }
            }
            std::fprintf(stderr, "MOD: loaded %zu mod(s) [%s]; scenario from '%s'; additive patches: %zu; asset overlays: %zu\n",
                         mods.size(), names.c_str(), scenario_mod != nullptr ? scenario_mod->id.c_str() : "base",
                         patch_paths.size(), g_mod_asset_roots.size());
        } else {
            std::fprintf(stderr, "MOD: loaded %zu mod(s) [%s]; campaign selected by --campaign; additive patches: %zu; asset overlays: %zu\n",
                         mods.size(), names.c_str(), patch_paths.size(), g_mod_asset_roots.size());
        }
    }

    g_asset_root = detect_asset_root();
    if (!scenario_preloaded) {
        std::string scenario_error;
        if (!campaign_argument.empty()) {
            std::vector<std::string> mod_dirs;
            for (const ModManifest& mod : active_mods) {
                mod_dirs.push_back(mod.mod_dir);
            }
            const std::vector<CampaignInfo> campaigns = discover_campaigns(g_asset_root + "/data", mod_dirs);
            std::string campaign_path;
            for (const CampaignInfo& campaign : campaigns) {
                if (campaign.id == campaign_argument) {
                    campaign_path = campaign.path;
                    break;
                }
            }
            if (campaign_path.empty() ||
                !load_scenario_with_patches(campaign_path, patch_paths, scenario, scenario_error)) {
                std::fprintf(stderr, "CAMPAIGN: unknown or invalid campaign '%s'. Available:",
                             campaign_argument.c_str());
                for (const CampaignInfo& campaign : campaigns) {
                    std::fprintf(stderr, " %s", campaign.id.c_str());
                }
                std::fprintf(stderr, "\n");
                return 1;
            }
            std::fprintf(stderr, "CAMPAIGN: %s (%s)\n", scenario.id.c_str(), campaign_path.c_str());
        } else {
            const std::string scenario_path =
                scenario_argument.empty() ? (g_asset_root + "/data/italy_1508.json") : scenario_argument;
            if (!load_scenario_with_patches(scenario_path, patch_paths, scenario, scenario_error)) {
                if (!scenario_argument.empty() || !patch_paths.empty() || check_scenario) {
                    std::fprintf(stderr, "SCENARIO: %s\n", scenario_error.c_str());
                    return 1;
                }
                TraceLog(LOG_ERROR, "SCENARIO: %s", scenario_error.c_str());
                scenario = default_scenario();
            }
        }
    }
    if (faction_argument_set &&
        (initial_faction < 0 || initial_faction >= static_cast<int>(scenario.powers.size()))) {
        std::fprintf(stderr, "FACTION: --faction %d is not one of the %zu power indices (0-%zu).\n", initial_faction,
                     scenario.powers.size(), scenario.powers.empty() ? 0 : scenario.powers.size() - 1);
        return 1;
    }
    if (check_scenario) {
        std::fprintf(stderr,
                     "SCENARIO: %s (%s), year %d, %zu companies, %zu building types, %zu additive patch(es)\n",
                     scenario.id.c_str(), scenario.title.c_str(), scenario.year, scenario.companies.size(),
                     scenario.building_types.size(), patch_paths.size());
        if (!check_scripts) {
            return 0;
        }
    }

    ScriptEngine script_engine;
    std::string script_error;
    if (!script_engine.initialize(script_error)) {
        std::fprintf(stderr, "SCRIPT: %s\n", script_error.c_str());
        return 1;
    }
    if (!script_engine.load_mod_scripts(active_mods, script_error)) {
        std::fprintf(stderr, "SCRIPT: %s\n", script_error.c_str());
        return 1;
    }
    if (check_scripts) {
        for (const std::string& file : script_engine.loaded_files()) {
            std::fprintf(stderr, "SCRIPT: compiled %s\n", file.c_str());
        }
        std::fprintf(stderr, "SCRIPT: API %d; %zu script file(s) compiled\n", ScriptEngine::kApiVersion,
                     script_engine.loaded_files().size());
        return 0;
    }

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1600, 900, "The Italian Wars - 1508");
    {
        std::string window_title = scenario.title;
        const std::string year_text = std::to_string(scenario.year);
        if (window_title.find(year_text) == std::string::npos) {
            window_title += " - " + year_text;
        }
        SetWindowTitle(window_title.c_str());
    }
    SetWindowMinSize(1024, 640);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    const bool screenshot_mode = !screenshot_path.empty();

    load_fonts();
    load_art();
    set_window_icon();
    if (!screenshot_mode && !no_audio) {
        init_audio();
    }
    int player_faction = initial_faction;
    const bool started_from_menu = !screenshot_mode && player_faction < 0;
    if (started_from_menu) {
        play_music(MusicTrack::Title);
        player_faction = run_start_screen(scenario, !no_update);
        if (player_faction < 0) {
            close_audio();
            unload_art();
            UnloadFont(g_fonts.display);
            UnloadFont(g_fonts.serif);
            UnloadFont(g_fonts.sans);
            UnloadFont(g_fonts.sans_bold);
            CloseWindow();
            return 0;
        }
    }
    if (player_faction < 0 || player_faction >= static_cast<int>(scenario.powers.size())) {
        player_faction = 0;
    }
    setup_shaders();

    World world = make_world(player_faction, scenario);
    if (!script_engine.run_scenario_start(world, script_error)) {
        std::fprintf(stderr, "SCRIPT: %s\n", script_error.c_str());
    }
    play_music(MusicTrack::Campaign);
    const CameraRig initial_camera;
    CameraRig rig = initial_camera;
    rig.camera.projection = CAMERA_PERSPECTIVE;
    configure_camera_for_map(rig, world);

    g_scene.terrain = build_terrain(world, g_scene.terrain_shader);
    g_terrain_owners.clear();
    sync_terrain_ownership(world);
    {
        const float water_span = std::max(200.0f, static_cast<float>(std::max(world.map_w, world.map_h)) * 3.25f);
        Mesh water_mesh = GenMeshPlane(water_span, water_span, 1, 1);
        g_scene.water = LoadModelFromMesh(water_mesh);
        g_scene.water.materials[0].shader = g_scene.water_shader;
    }

    int selected = initial_selection >= 0 ? initial_selection : world.factions[static_cast<std::size_t>(world.player_faction)].capital_province;
    int selected_army = -1;
    int recruit_page = 0;
    int building_page = 0;
    int settlement_tab = 0;
    if (initial_army && selected >= 0 && selected < static_cast<int>(world.provinces.size())) {
        selected_army = army_at(world, selected, world.player_faction);
    }
    if (screenshot_mode && initial_selection < 0) {
        selected = world.factions[static_cast<std::size_t>(world.player_faction)].capital_province;
    }
    float toast_timer = 0.0f;
    std::string toast_text;
    const std::string save_path = default_save_path();
    PendingAttack pending;
    int input_guard_frames = started_from_menu ? 2 : 0;
    int frame = 0;

    const Color sky_top = kWaterTop;
    const Color sky_bottom = kWaterBottom;
    const Color fog_color = {96, 101, 86, 255};

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const UiState ui = layout_ui(width, height, selected, world, selected_army, recruit_page, settlement_tab,
                                     building_page);
        recruit_page = ui.recruit_page;
        building_page = ui.building_page;
        if (ui.show_province_panel) {
            if (IsKeyPressed(KEY_ONE)) settlement_tab = 0;
            if (IsKeyPressed(KEY_TWO)) settlement_tab = 1;
            if (IsKeyPressed(KEY_THREE)) settlement_tab = 2;
            if (IsKeyPressed(KEY_FOUR)) settlement_tab = 3;
            if (IsKeyPressed(KEY_LEFT_BRACKET)) {
                if (settlement_tab == 0 || settlement_tab == 2) {
                    building_page = std::max(0, building_page - 1);
                } else {
                    recruit_page = std::max(0, recruit_page - 1);
                }
            }
            if (IsKeyPressed(KEY_RIGHT_BRACKET)) {
                if (settlement_tab == 0 || settlement_tab == 2) {
                    building_page = std::min(ui.building_page_count - 1, building_page + 1);
                } else {
                    recruit_page = std::min(ui.unit_page_count - 1, recruit_page + 1);
                }
            }
        }
        const bool over_ui = pointer_over_ui(ui, mouse);
        const bool game_over = world.result != GameResult::Ongoing;
        bool can_bombard_target = pending.active && !pending.field && pending.target >= 0 &&
            pending.target < static_cast<int>(world.provinces.size()) &&
            fortification_level(world, world.provinces[static_cast<std::size_t>(pending.target)]) > 0;
        if (can_bombard_target && pending.army >= 0 && pending.army < static_cast<int>(world.armies.size())) {
            can_bombard_target = army_adjacent_to_settlement(world, world.armies[static_cast<std::size_t>(pending.army)],
                                                              pending.target);
        }
        const AttackModalLayout attack_layout = attack_modal_layout(width, height, can_bombard_target);
        const bool modal = pending.active;
        bool guard_input = input_guard_frames > 0;
        if (input_guard_frames > 0) {
            --input_guard_frames;
        }
        update_audio();
        if (!screenshot_mode && IsKeyPressed(KEY_M)) {
            toggle_mute();
            toast_text = g_audio.ready ? (g_audio.muted ? "Sound off." : "Sound on.") : "No audio device.";
            toast_timer = 2.0f;
        }

        if (selected_army >= 0) {
            if (selected_army >= static_cast<int>(world.armies.size()) || world.armies[static_cast<std::size_t>(selected_army)].strength <= 0) {
                selected_army = -1;
            }
        }
        if (selected >= 0 && selected < static_cast<int>(world.provinces.size()) &&
            !province_visible_to_faction(world, world.player_faction, selected)) {
            selected = -1;
            selected_army = -1;
        }

        std::vector<int> reachable;
        if (!game_over && selected_army >= 0) {
            const Army& army = world.armies[static_cast<std::size_t>(selected_army)];
            // Tile movement is not the legacy province adjacency; do not
            // claim a province is reachable from the old graph.
            reachable.clear();
        }

        update_camera(rig);

        if (!screenshot_mode) {
            if (modal) {
                auto resolve_pending_attack = [&](bool fight_now) {
                    const int army_index = pending.army;
                    const int target = pending.target;
                    const int target_army = pending.target_army;
                    const bool field = pending.field;
                    pending.active = false;
                    if (army_index < 0 || target < 0) {
                        return;
                    }
                    if (fight_now) {
                        const PlayerBattleResult result =
                            field ? fight_player_field_battle(world, army_index, target_army)
                                  : fight_player_battle(world, army_index, target);
                        if (!result.fought) {
                            toast_text = "The battle was not fought.";
                            toast_timer = 3.0f;
                        } else {
                            toast_text = result.message;
                            toast_timer = 4.5f;
                            if (result.won) {
                                selected = target;
                            } else if (world.armies[static_cast<std::size_t>(army_index)].strength > 0) {
                                selected = world.armies[static_cast<std::size_t>(army_index)].province;
                            } else {
                                selected = target;
                            }
                        }
                    } else {
                        Army& army = world.armies[static_cast<std::size_t>(army_index)];
                        const std::string message = field ? resolve_field_battle(world, army_index, target_army)
                                                         : resolve_province_attack_tile(world, army_index, target);
                        if (!message.empty()) {
                            toast_text = message;
                            toast_timer = 4.0f;
                        }
                        selected = world.provinces[static_cast<std::size_t>(target)].owner == army.faction
                                       ? target
                                       : (army.strength > 0 ? army.province : target);
                    }
                    selected_army = -1;
                    if (world.result != GameResult::Ongoing) {
                        toast_timer = 0.0f;
                    }
                };
                bool fight_now = false;
                bool auto_now = false;
                bool bombard_now = false;
                bool besiege_now = false;
                if (IsKeyPressed(KEY_ESCAPE)) {
                    pending.active = false;
                } else if (IsKeyPressed(KEY_F)) {
                    fight_now = true;
                } else if (IsKeyPressed(KEY_A)) {
                    auto_now = true;
                } else if (attack_layout.can_bombard && IsKeyPressed(KEY_B)) {
                    bombard_now = true;
                } else if (attack_layout.can_bombard && IsKeyPressed(KEY_S)) {
                    besiege_now = true;
                }
                if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                    if (point_in(attack_layout.fight, mouse)) {
                        fight_now = true;
                        play_click();
                    } else if (point_in(attack_layout.auto_resolve, mouse)) {
                        auto_now = true;
                        play_click();
                    } else if (attack_layout.can_bombard && point_in(attack_layout.bombard, mouse)) {
                        bombard_now = true;
                        play_click();
                    } else if (attack_layout.can_bombard && point_in(attack_layout.besiege, mouse)) {
                        besiege_now = true;
                        play_click();
                    } else if (point_in(attack_layout.cancel, mouse)) {
                        pending.active = false;
                        play_click();
                    }
                }
                if (bombard_now) {
                    const int army_index = pending.army;
                    const int target = pending.target;
                    pending.active = false;
                    if (army_index >= 0 && target >= 0) {
                        const std::string message = bombard_walls(world, army_index, target);
                        if (!message.empty()) {
                            toast_text = message;
                            toast_timer = 4.0f;
                        }
                        selected = world.armies[static_cast<std::size_t>(army_index)].province;
                        selected_army = -1;
                    }
                } else if (besiege_now) {
                    const int army_index = pending.army;
                    const int target = pending.target;
                    pending.active = false;
                    if (army_index >= 0 && target >= 0) {
                        const std::string message = begin_siege(world, army_index, target);
                        if (!message.empty()) {
                            toast_text = message;
                            toast_timer = 4.0f;
                        }
                        selected = world.armies[static_cast<std::size_t>(army_index)].province;
                        selected_army = army_index;
                    }
                } else if (fight_now || auto_now) {
                    resolve_pending_attack(fight_now);
                }
            }
            if (!modal && IsKeyPressed(KEY_F5)) {
                std::string save_error;
                if (save_world_file(world, save_path, save_error)) {
                    toast_text = "Campaign saved.";
                    toast_timer = 3.0f;
                } else {
                    toast_text = "Save failed: " + save_error;
                    toast_timer = 4.0f;
                }
            }
            if (!modal && IsKeyPressed(KEY_F9)) {
                std::string load_error;
                World loaded;
                if (load_world_file(loaded, save_path, load_error, &scenario)) {
                    world = std::move(loaded);
                    g_scene.fog_hash = 0;
                    selected = world.factions[static_cast<std::size_t>(world.player_faction)].capital_province;
                    selected_army = -1;
                    pending.active = false;
                    toast_text = "Campaign loaded.";
                    toast_timer = 3.0f;
                } else {
                    toast_text = "Load failed: " + load_error;
                    toast_timer = 4.0f;
                }
            }
            if (!game_over && !modal) {
                if (IsKeyPressed(KEY_F1)) {
                    if (run_shortcuts_overlay()) {
                        guard_input = true;
                        input_guard_frames = std::max(input_guard_frames, 2);
                    }
                }
                if (IsKeyPressed(KEY_C)) {
                    run_family_overlay(world, world.player_faction);
                }
                if (IsKeyPressed(KEY_V)) {
                    run_faction_map_overlay(world, scenario);
                }
                if (IsKeyPressed(KEY_R)) {
                    const int roster_army = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                    if (roster_army >= 0) {
                        run_army_roster_overlay(world, roster_army);
                    } else {
                        toast_text = "Select one of your provinces with an army to inspect its roster.";
                        toast_timer = 3.0f;
                    }
                }
                if (IsKeyPressed(KEY_B)) {
                    if (selected >= 0 && selected < static_cast<int>(world.provinces.size()) &&
                        world.provinces[static_cast<std::size_t>(selected)].owner == world.player_faction) {
                        run_build_overlay(world, selected, world.player_faction);
                    } else {
                        toast_text = "Select one of your provinces to build.";
                        toast_timer = 3.0f;
                    }
                }
                if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                    const Vector2 delta = GetMouseDelta();
                    rig.yaw -= delta.x * 0.005f;
                    rig.pitch += delta.y * 0.004f;
                }
                const float wheel = GetMouseWheelMove();
                if (!over_ui && wheel != 0.0f) {
                    rig.distance *= std::pow(0.88f, wheel);
                }
                pan_camera(rig, dt);
                if (IsKeyPressed(KEY_ESCAPE)) {
                    if (selected_army >= 0) {
                        selected_army = -1;
                    } else {
                        selected = -1;
                    }
                }
            }

            if (!modal && !guard_input && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (game_over) {
                    if (point_in(ui.restart_button, mouse)) {
                        const int faction = world.player_faction;
                        world = make_world(faction, scenario);
                        configure_camera_for_map(rig, world);
                        if (!script_engine.run_scenario_start(world, script_error)) {
                            std::fprintf(stderr, "SCRIPT: %s\n", script_error.c_str());
                        }
                        selected = world.factions[static_cast<std::size_t>(world.player_faction)].capital_province;
                        selected_army = -1;
                        pending.active = false;
                        toast_timer = 0.0f;
                        toast_text.clear();
                    }
                } else if (point_in(ui.build_button, mouse)) {
                    play_click();
                    if (selected >= 0 && selected < static_cast<int>(world.provinces.size()) &&
                        world.provinces[static_cast<std::size_t>(selected)].owner == world.player_faction) {
                        run_build_overlay(world, selected, world.player_faction);
                    } else {
                        toast_text = "Select one of your provinces to build.";
                        toast_timer = 3.0f;
                    }
                } else if (point_in(ui.family_button, mouse)) {
                    play_click();
                    run_family_overlay(world, world.player_faction);
                } else if (point_in(ui.map_button, mouse)) {
                    play_click();
                    run_faction_map_overlay(world, scenario);
                } else if (ui.show_roster_button && point_in(ui.roster_button, mouse)) {
                    play_click();
                    const int roster_army = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                    if (roster_army >= 0) {
                        run_army_roster_overlay(world, roster_army);
                    }
                } else if (point_in(ui.shortcuts_button, mouse)) {
                    play_click();
                    if (run_shortcuts_overlay()) {
                        input_guard_frames = std::max(input_guard_frames, 2);
                    }
                    guard_input = true;
                } else if (point_in(ui.end_turn, mouse)) {
                    play_click();
                    const int income = world.factions[static_cast<std::size_t>(world.player_faction)].income;
                    run_ai_turn(world, true);
                    const std::string defense_message = run_defense_phase(world);
                    end_turn(world);
                    if (!script_engine.run_turn_end(world, script_error)) {
                        std::fprintf(stderr, "SCRIPT: %s\n", script_error.c_str());
                    }
                    selected_army = -1;
                    if (world.result == GameResult::Ongoing) {
                        // A siege investment or surrender is the player's only
                        // warning when no attack prompt was raised; do not let
                        // a later construction/character event bury it.
                        std::string siege_notice;
                        for (const std::string& event : world.last_events) {
                            if (event.find(" invested ") != std::string::npos ||
                                event.find(" surrendered ") != std::string::npos ||
                                event.find(" siege of ") != std::string::npos) {
                                siege_notice = event;
                            }
                        }
                        if (!defense_message.empty()) {
                            toast_text = defense_message;
                            if (!siege_notice.empty() && siege_notice != defense_message) {
                                toast_text += "  " + siege_notice;
                            }
                            toast_timer = 5.0f;
                        } else if (!siege_notice.empty()) {
                            toast_text = siege_notice;
                            toast_timer = 5.0f;
                        } else if (!world.last_events.empty()) {
                            toast_text = world.last_events.back();
                            if (world.last_events.size() > 1) {
                                toast_text += "  (+" + std::to_string(world.last_events.size() - 1) + " more)";
                            }
                            toast_timer = 4.0f;
                        } else {
                            toast_text = "A quiet season  -  +" + std::to_string(income) + " gold";
                            toast_timer = 4.0f;
                        }
                    } else {
                        toast_timer = 0.0f;
                    }
                } else if (ui.show_province_panel && point_in(ui.province_panel, mouse)) {
                    bool consumed = false;
                    for (int i = 0; i < 4; ++i) {
                        if (point_in(ui.tab_buttons[i], mouse)) {
                            play_click();
                            settlement_tab = i;
                            consumed = true;
                            break;
                        }
                    }
                    if (!consumed && (settlement_tab == 0 || settlement_tab == 2)) {
                        const std::vector<int> shown = building_card_types(world, selected, settlement_tab);
                        for (int slot = 0; slot < 3; ++slot) {
                            const int index = ui.building_page * 3 + slot;
                            if (index >= static_cast<int>(shown.size()) || !point_in(ui.building_buttons[slot], mouse)) {
                                continue;
                            }
                            play_click();
                            const int type = shown[static_cast<std::size_t>(index)];
                            const Province& here = world.provinces[static_cast<std::size_t>(selected)];
                            const int level = building_level(world, here, type);
                            const bool needs_repair = world.building_defs[static_cast<std::size_t>(type)].fortification_per_level > 0 &&
                                                      level < building_max_level(world, type);
                            const bool can_here = here.owner == world.player_faction &&
                                                  here.build_type < 0 && here.build_turns == 0 &&
                                                  (settlement_tab == 0 ? level < building_max_level(world, type) : needs_repair) &&
                                                  can_start_build(world, selected, world.player_faction, type);
                            if (can_here) {
                                const std::string message = start_build(world, selected, world.player_faction, type);
                                if (!message.empty()) {
                                    toast_text = message;
                                    toast_timer = 3.0f;
                                }
                            }
                            consumed = true;
                            break;
                        }
                    }
                    if (!consumed && settlement_tab == 1) {
                        for (int slot = 0; slot < 4; ++slot) {
                            if (!point_in(ui.recruit_buttons[slot], mouse)) {
                                continue;
                            }
                            play_click();
                            const int type = ui.unit_page * 4 + slot;
                            const int army_here = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                            const bool can_recruit_now =
                                type < static_cast<int>(world.company_defs.size()) && army_here >= 0 &&
                                world.provinces[static_cast<std::size_t>(selected)].owner == world.player_faction &&
                                recruitment_enabled_at(world, selected, world.player_faction) &&
                                world.factions[static_cast<std::size_t>(world.player_faction)].treasury >=
                                    recruit_cost_at(world, selected, type) &&
                                world.armies[static_cast<std::size_t>(army_here)].strength < kMaxArmyStrength;
                            if (can_recruit_now) {
                                const std::string message =
                                    recruit_company_at(world, selected, world.player_faction, type, selected_army);
                                if (!message.empty()) {
                                    toast_text = message;
                                    toast_timer = 3.0f;
                                }
                            }
                            consumed = true;
                            break;
                        }
                        if (!consumed && ui.show_muster_button && point_in(ui.muster_button, mouse)) {
                            play_click();
                            const std::string message = muster_army(world, world.player_faction);
                            if (!message.empty()) {
                                toast_text = message;
                                toast_timer = 3.0f;
                                selected_army = army_at(world, selected, world.player_faction);
                            }
                            consumed = true;
                        }
                    }
                    if (!consumed && settlement_tab == 3 && ui.retrain_button.width > 0.0f &&
                        point_in(ui.retrain_button, mouse)) {
                        play_click();
                        const int index = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                        if (index >= 0) {
                            const Army& here = world.armies[static_cast<std::size_t>(index)];
                            const bool standard = here.companies == default_composition(here.strength, world.company_defs);
                            const bool can_retrain = !standard &&
                                world.provinces[static_cast<std::size_t>(selected)].owner == world.player_faction &&
                                recruitment_enabled_at(world, selected, world.player_faction) &&
                                world.factions[static_cast<std::size_t>(world.player_faction)].treasury >= kRetrainCost;
                            if (can_retrain) {
                                const std::string message = retrain_army(world, selected, world.player_faction, index);
                                if (!message.empty()) {
                                    toast_text = message;
                                    toast_timer = 3.3f;
                                }
                            }
                        }
                        consumed = true;
                    }
                    if (!consumed && (settlement_tab == 1 || settlement_tab == 3)) {
                        for (int slot = 0; slot < 4; ++slot) {
                            if (!point_in(ui.unit_cards[slot], mouse)) {
                                continue;
                            }
                            play_click();
                            const int type = ui.unit_page * 4 + slot;
                            if (type < static_cast<int>(world.company_defs.size())) {
                                const int index = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                                if (run_unit_detail_overlay(world, type, selected, index)) {
                                    input_guard_frames = std::max(input_guard_frames, 2);
                                }
                            }
                            consumed = true;
                            break;
                        }
                    }
                    if (!consumed && ui.show_army_button && point_in(ui.army_button, mouse)) {
                        play_click();
                        const int index = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                        if (index >= 0) {
                            selected_army = index;
                            selected = world.armies[static_cast<std::size_t>(index)].province;
                            toast_timer = 0.0f;
                        }
                        consumed = true;
                    }
                } else if (ui.show_army_button && point_in(ui.army_button, mouse)) {
                    play_click();
                    const int index = army_in_province_for_ui(world, selected, selected_army, world.player_faction);
                    if (index >= 0) {
                        selected_army = index;
                        selected = world.armies[static_cast<std::size_t>(index)].province;
                        toast_timer = 0.0f;
                    }
                } else if (ui.show_muster_button && point_in(ui.muster_button, mouse)) {
                    play_click();
                    const std::string message = muster_army(world, world.player_faction);
                    if (!message.empty()) {
                        toast_text = message;
                        toast_timer = 3.0f;
                        selected_army = army_at(world, selected, world.player_faction);
                    }
                } else if (ui.show_recruit_row && [&]() {
                               for (int i = 0; i < 4; ++i) {
                                   if (point_in(ui.recruit_buttons[i], mouse)) {
                                       return true;
                                   }
                               }
                               return false;
                           }()) {
                    play_click();
                    for (int i = 0; i < 4; ++i) {
                        const int type = ui.recruit_page * 4 + i;
                        if (type < static_cast<int>(world.company_defs.size()) && point_in(ui.recruit_buttons[i], mouse)) {
                            const std::string message =
                                recruit_company_at(world, selected, world.player_faction, type, selected_army);
                            if (!message.empty()) {
                                toast_text = message;
                                toast_timer = 3.0f;
                            }
                            break;
                        }
                    }
                } else if (over_ui) {
                    // Consumed by the interface.
                } else {
                    int clicked_x = 0;
                    int clicked_z = 0;
                    int clicked = -1;
                    bool hit_hidden = false;
                    if (pick_tile(world, rig, mouse, clicked_x, clicked_z, clicked, hit_hidden)) {
                        if (selected_army >= 0) {
                            Army& army = world.armies[static_cast<std::size_t>(selected_army)];
                            if (army.tile_x == clicked_x && army.tile_z == clicked_z) {
                                selected_army = -1;
                                selected = clicked;
                            } else {
                                const int own_here = army_at_tile(world, clicked_x, clicked_z);
                                if (own_here >= 0 && world.armies[static_cast<std::size_t>(own_here)].faction ==
                                                         world.player_faction) {
                                    selected_army = own_here;
                                    selected = clicked;
                                } else {
                                    std::vector<std::pair<int, int>> path =
                                        tile_path(world, army.tile_x, army.tile_z, clicked_x, clicked_z, army.movement,
                                                  selected_army);
                                    if (path.empty() && clicked != army.province &&
                                        are_adjacent(world, army.province, clicked)) {
                                        path = tile_path(world, army.tile_x, army.tile_z, clicked_x, clicked_z,
                                                         world.map_w * world.map_h, selected_army);
                                    }
                                    if (path.empty()) {
                                        toast_text = "That tile is out of reach this season.";
                                        toast_timer = 3.0f;
                                    } else {
                                        const Province& target = world.provinces[static_cast<std::size_t>(clicked)];
                                        const int other = army_at_tile(world, clicked_x, clicked_z, selected_army);
                                        const bool enemy_settlement =
                                            clicked_x == settlement_tile_x(world, clicked) &&
                                            clicked_z == settlement_tile_z(world, clicked) &&
                                            target.owner != army.faction;
                                        if (enemy_settlement) {
                                            pending.active = true;
                                            pending.field = false;
                                            pending.army = selected_army;
                                            pending.target = clicked;
                                            pending.target_army = other;
                                            pending.tile_x = clicked_x;
                                            pending.tile_z = clicked_z;
                                            toast_timer = 0.0f;
                                        } else if (other >= 0 &&
                                                   world.armies[static_cast<std::size_t>(other)].faction !=
                                                       army.faction) {
                                            pending.active = true;
                                            pending.field = true;
                                            pending.army = selected_army;
                                            pending.target = clicked;
                                            pending.target_army = other;
                                            pending.tile_x = clicked_x;
                                            pending.tile_z = clicked_z;
                                            toast_timer = 0.0f;
                                        } else if (other >= 0) {
                                            toast_text = "Another army already holds that tile.";
                                            toast_timer = 3.0f;
                                        } else {
                                            const std::string message = order_army_move_to_tile(
                                                world, selected_army, clicked_x, clicked_z);
                                            if (!message.empty()) {
                                                toast_text = message;
                                                toast_timer = 3.4f;
                                            }
                                            const Army& moved = world.armies[static_cast<std::size_t>(selected_army)];
                                            selected = moved.province;
                                            if (moved.movement <= 0 || moved.strength <= 0) {
                                                selected_army = -1;
                                            }
                                            if (world.result != GameResult::Ongoing) {
                                                selected_army = -1;
                                            }
                                        }
                                    }
                                }
                            }
                        } else {
                            const int own_here = army_at_tile(world, clicked_x, clicked_z);
                            if (own_here >= 0 && world.armies[static_cast<std::size_t>(own_here)].faction ==
                                                     world.player_faction) {
                                selected_army = own_here;
                                selected = clicked;
                            } else {
                                selected = clicked;
                                selected_army = -1;
                            }
                        }
                    } else if (!hit_hidden) {
                        selected = -1;
                        selected_army = -1;
                    }
                }
            }
        }
        update_camera(rig);
        sync_terrain_ownership(world);
        toast_timer = std::max(0.0f, toast_timer - dt);

        BeginDrawing();
        ClearBackground(kWaterTop);
        draw_sky(rig, width, height);

        update_fog_mask(world);
        const bool fog_active = IsTextureValid(g_scene.fog_mask) && g_scene.loc_fog_mask >= 0 &&
                                g_scene.loc_fog_map_size >= 0 && g_scene.loc_fog_enabled >= 0;
        BeginMode3D(rig.camera);
        update_shader_common(rig, fog_color, fog_active, world.map_w, world.map_h);
        if (fog_active) {
            SetShaderValueTexture(g_scene.terrain_shader, g_scene.loc_fog_mask, g_scene.fog_mask);
        }
        DrawModel(g_scene.terrain, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
        DrawModel(g_scene.water, Vector3{0.0f, 0.10f, 0.0f}, 1.0f, WHITE);
        draw_borders(world, selected);
        for (const Province& province : world.provinces) {
            const bool live = tile_visible_to_faction(world, world.player_faction, settlement_tile_x(world, province.id),
                                                      settlement_tile_z(world, province.id));
            const bool known = live || tile_explored(world, settlement_tile_x(world, province.id),
                                                     settlement_tile_z(world, province.id));
            if (fog_active && !known) {
                continue;  // unseen: no town model until its tile is seen or remembered
            }
            const Color owner_color = to_color(world.factions[static_cast<std::size_t>(province.owner)].color);
            draw_ground_shadow(world, province.seed.x, province.seed.z, (province.capital ? 4.0f : 3.2f) * map_marker_scale(world),
                               4.2f * map_marker_scale(world));
            draw_town(world, province, live ? owner_color : shade(owner_color, 0.62f));
        }
        for (int i = 0; i < static_cast<int>(world.armies.size()); ++i) {
            const Army& army = world.armies[static_cast<std::size_t>(i)];
            if (army_visible_to_faction(world, world.player_faction, army)) {
                draw_ground_shadow(world, army.pos.x, army.pos.z, 1.25f * map_marker_scale(world), 2.2f * map_marker_scale(world));
                draw_army(world, army, i == selected_army, rig);
            }
        }
        if (selected >= 0 && selected < static_cast<int>(world.provinces.size())) {
            // A province can be selected through a visible border tile while its
            // settlement is unseen; do not let the ring reveal that settlement.
            const Province& selected_province = world.provinces[static_cast<std::size_t>(selected)];
            if (!fog_active || tile_visible_to_faction(world, world.player_faction,
                                                       settlement_tile_x(world, selected),
                                                       settlement_tile_z(world, selected))) {
                draw_selected_marker(world, selected_province);
            }
        }
        EndMode3D();

        draw_world_labels(world, rig, selected, reachable);

        draw_bottom_bar(world, ui, mouse);
        bool end_hovered = false;
        if (!game_over) {
            draw_end_turn_button(ui, mouse, end_hovered);
            draw_side_rail(ui, mouse);
        }
        draw_settlement_panel(world, ui, selected, selected_army, mouse);

        if (!game_over && !pending.active) {
            if (toast_timer > 0.0f) {
                draw_toast(toast_text, std::clamp(toast_timer / 0.8f, 0.0f, 1.0f));
            } else if (selected_army >= 0) {
                const Army& army = world.armies[static_cast<std::size_t>(selected_army)];
                const std::string hint = army.movement > 0
                    ? army.name + " selected  -  click a tile to march or attack"
                    : army.name + " has already marched this season";
                draw_toast(hint, 1.0f);
            }
        }
        if (screenshot_mode) {
            DrawRectangle(0, height - 3, width, 3, Fade(kAmber, 0.45f));
        }
        if (pending.active) {
            draw_attack_modal(world, pending, attack_layout, mouse);
        }
        draw_game_over(world, ui, mouse);
        EndDrawing();

        const bool army_hovered = ui.show_army_button && point_in(ui.army_button, mouse);
        const bool muster_hovered = ui.show_muster_button && point_in(ui.muster_button, mouse);
        const bool restart_hovered = ui.game_over && point_in(ui.restart_button, mouse);
        if (!screenshot_mode && (end_hovered || army_hovered || muster_hovered || restart_hovered)) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        } else {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        }

        ++frame;
        if (screenshot_mode && frame >= 5) {
            namespace fs = std::filesystem;
            const fs::path desired(screenshot_path);
            const std::string base = desired.filename().string();
            TakeScreenshot(base.c_str());
            WaitTime(0.15f);
            if (!desired.parent_path().empty()) {
                std::error_code error;
                fs::create_directories(desired.parent_path(), error);
                if (base != desired.string()) {
                    fs::rename(base, desired, error);
                    if (error) {
                        fs::copy_file(base, desired, fs::copy_options::overwrite_existing, error);
                    }
                }
            }
            break;
        }
    }

    if (IsTextureValid(g_scene.fog_mask)) {
        UnloadTexture(g_scene.fog_mask);
        g_scene.fog_mask = Texture2D{};
    }
    UnloadModel(g_scene.terrain);
    UnloadModel(g_scene.water);
    UnloadShader(g_scene.terrain_shader);
    UnloadShader(g_scene.water_shader);
    UnloadShader(g_scene.sky_shader);
    close_audio();
    unload_art();
    UnloadFont(g_fonts.display);
    UnloadFont(g_fonts.serif);
    UnloadFont(g_fonts.sans);
    UnloadFont(g_fonts.sans_bold);
    CloseWindow();
    return 0;
}

#ifdef _WIN32
// MinGW's GUI-subsystem startup calls WinMain; arguments are available as
// __argc/__argv without pulling <windows.h> into the raylib client (whose
// GDI names such as Rectangle and CloseWindow would collide).
extern "C" int __stdcall WinMain(void*, void*, char*, int) {
    return main(__argc, __argv);
}
#endif
