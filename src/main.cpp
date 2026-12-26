#include "world.hpp"

#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using namespace silt;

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

struct Fonts {
    Font serif = {};
    Font sans = {};
    Font sans_bold = {};
    bool loaded = false;
};

struct CameraRig {
    Vector3 target = {0.0f, 1.7f, 0.0f};
    float yaw = -0.42f;
    float pitch = 0.77f;
    float distance = 164.0f;
    Camera3D camera = {};
};

struct UiState {
    Rectangle end_turn = {};
    Rectangle province_panel = {};
    Rectangle top_bar = {};
    bool show_province_panel = false;
};

struct TerrainScene {
    Model terrain = {};
    Model water = {};
    Shader terrain_shader = {};
    Shader water_shader = {};
    int loc_light = -1;
    int loc_camera = -1;
    int loc_fog_color = -1;
    int loc_fog_start = -1;
    int loc_fog_end = -1;
    int loc_time = -1;
    int loc_deep = -1;
    int loc_shallow = -1;
    int loc_sky = -1;
};

Fonts g_fonts;
TerrainScene g_scene;
std::string g_asset_root = "assets";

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
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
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
    g_fonts.serif = load_font_file(root + "/fonts/DejaVuSerif-Bold.ttf", 64);
    g_fonts.sans = load_font_file(root + "/fonts/DejaVuSans.ttf", 64);
    g_fonts.sans_bold = load_font_file(root + "/fonts/DejaVuSans-Bold.ttf", 64);
    g_fonts.loaded = true;
}

Vector2 measure(Font font, const std::string& text, float size, float spacing = 0.4f) {
    return MeasureTextEx(font, text.c_str(), size, spacing);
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

bool point_in(Rectangle rect, Vector2 point) {
    return CheckCollisionPointRec(point, rect);
}

float vertex_height(const World& world, int ix, int iz) {
    return std::max(0.0f, world.elevation_at_vertex(ix, iz) - kSeaLevel) * kHeightScale;
}

Color terrain_color(const World& world, int cx, int cz) {
    const int province_id = world.province[static_cast<std::size_t>(cz * kMapW + cx)];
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

    const int owner = world.provinces[static_cast<std::size_t>(province_id)].owner;
    const Color faction = to_color(world.factions[static_cast<std::size_t>(owner)].color);
    const float tint = h < 0.9f ? 0.30f : 0.46f;
    Color color = mix_color(base, faction, tint);
    const float variation = 0.94f + 0.06f * std::sin(static_cast<float>(cx) * 0.37f + static_cast<float>(cz) * 0.61f);
    color = shade(color, variation);
    return color;
}

Model build_terrain(const World& world, Shader shader) {
    const std::size_t triangle_count = static_cast<std::size_t>(kMapW) * kMapH * 2;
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
        const float x = static_cast<float>(ix) - kMapW * 0.5f;
        const float z = static_cast<float>(iz) - kMapH * 0.5f;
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

    for (int cz = 0; cz < kMapH; ++cz) {
        for (int cx = 0; cx < kMapW; ++cx) {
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
out vec4 finalColor;
void main()
{
    vec3 n = normalize(fragNormal);
    float diffuse = max(dot(n, normalize(lightDir)), 0.0);
    vec3 base = fragColor.rgb;
    vec3 lit = base * (0.62 + 0.56 * diffuse);
    float distance = length(fragWorld - cameraPos);
    float fog = clamp((distance - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    finalColor = vec4(mix(lit, fogColor, fog * 0.68), 1.0);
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

void setup_shaders() {
    g_scene.terrain_shader = LoadShaderFromMemory(kTerrainVertexShader, kTerrainFragmentShader);
    g_scene.water_shader = LoadShaderFromMemory(kWaterVertexShader, kWaterFragmentShader);

    g_scene.loc_light = GetShaderLocation(g_scene.terrain_shader, "lightDir");
    g_scene.loc_camera = GetShaderLocation(g_scene.terrain_shader, "cameraPos");
    g_scene.loc_fog_color = GetShaderLocation(g_scene.terrain_shader, "fogColor");
    g_scene.loc_fog_start = GetShaderLocation(g_scene.terrain_shader, "fogStart");
    g_scene.loc_fog_end = GetShaderLocation(g_scene.terrain_shader, "fogEnd");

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

void update_shader_common(const CameraRig& rig, const Color& fog) {
    const Vector3 light = Vector3Normalize(Vector3{-0.44f, 0.84f, 0.32f});
    const Vector3 fog_color = {static_cast<float>(fog.r) / 255.0f, static_cast<float>(fog.g) / 255.0f, static_cast<float>(fog.b) / 255.0f};
    const float fog_start = 105.0f;
    const float fog_end = 305.0f;
    const Vector3 camera_pos = rig.camera.position;

    set_vec3(g_scene.terrain_shader, g_scene.loc_light, light);
    set_vec3(g_scene.terrain_shader, g_scene.loc_camera, camera_pos);
    set_vec3(g_scene.terrain_shader, g_scene.loc_fog_color, fog_color);
    set_float(g_scene.terrain_shader, g_scene.loc_fog_start, fog_start);
    set_float(g_scene.terrain_shader, g_scene.loc_fog_end, fog_end);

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

void update_camera(CameraRig& rig) {
    rig.pitch = std::clamp(rig.pitch, kMinCameraPitch, kMaxCameraPitch);
    rig.distance = std::clamp(rig.distance, kMinCameraDistance, kMaxCameraDistance);
    rig.target.x = std::clamp(rig.target.x, -74.0f, 74.0f);
    rig.target.z = std::clamp(rig.target.z, -54.0f, 54.0f);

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
    const Vector3 right = Vector3Normalize(Vector3{forward.z, 0.0f, -forward.x});
    const float speed = 30.0f * dt;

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

int pick_province(const World& world, const CameraRig& rig, Vector2 mouse) {
    const Ray ray = GetScreenToWorldRay(mouse, rig.camera);
    for (float distance = 0.0f; distance < 520.0f; distance += 0.35f) {
        const Vector3 point = Vector3Add(ray.position, Vector3Scale(ray.direction, distance));
        if (point.y <= terrain_height_at(world, point.x, point.z) + 0.25f) {
            if (point.x < -kMapW * 0.5f || point.x > kMapW * 0.5f || point.z < -kMapH * 0.5f || point.z > kMapH * 0.5f) {
                return -1;
            }
            return province_at(world, point.x, point.z);
        }
        if (point.y < -18.0f) {
            break;
        }
    }
    return -1;
}

void draw_border_segment(const World& world, float x0, float z0, float x1, float z1, int province_a, int province_b, bool highlight, int selected) {
    const bool touches_selected = selected >= 0 && (province_a == selected || province_b == selected);
    if (!highlight && touches_selected) {
        return;
    }
    if (highlight && !touches_selected) {
        return;
    }
    const float offset = highlight ? 0.35f : 0.14f;
    const Vector3 start{x0, terrain_height_at(world, x0, z0) + offset, z0};
    const Vector3 end{x1, terrain_height_at(world, x1, z1) + offset, z1};
    if (highlight) {
        DrawCylinderEx(start, end, 0.09f, 0.09f, 4, kAmberBright);
    } else {
        DrawLine3D(start, end, Color{24, 27, 24, 255});
    }
}

void draw_borders(const World& world, int selected) {
    // One pass for ordinary borders and one for the currently selected
    // province, so its outline can be warm and thick without touching every
    // other boundary.
    for (int pass = 0; pass < 2; ++pass) {
        const bool highlight = pass == 1;
        for (int cz = 0; cz < kMapH; ++cz) {
            for (int cx = 0; cx < kMapW; ++cx) {
                const int here = world.province[static_cast<std::size_t>(cz * kMapW + cx)];
                if (here < 0) {
                    continue;
                }
                if (cx + 1 < kMapW) {
                    const int other = world.province[static_cast<std::size_t>(cz * kMapW + cx + 1)];
                    if (other >= 0 && other != here) {
                        const float x = static_cast<float>(cx + 1) - kMapW * 0.5f;
                        draw_border_segment(world, x, static_cast<float>(cz) - kMapH * 0.5f,
                                            x, static_cast<float>(cz + 1) - kMapH * 0.5f, here, other, highlight, selected);
                    }
                }
                if (cz + 1 < kMapH) {
                    const int other = world.province[static_cast<std::size_t>((cz + 1) * kMapW + cx)];
                    if (other >= 0 && other != here) {
                        const float z = static_cast<float>(cz + 1) - kMapH * 0.5f;
                        draw_border_segment(world, static_cast<float>(cx) - kMapW * 0.5f, z,
                                            static_cast<float>(cx + 1) - kMapW * 0.5f, z, here, other, highlight, selected);
                    }
                }
            }
        }
    }
}

void draw_town(const World& world, const Province& province, Color faction) {
    const float base_y = terrain_height_at(world, province.seed.x, province.seed.z);
    const float s = province.capital ? 1.20f : 0.92f;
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
        DrawCircle3D(Vector3{base.x, base.y + 0.22f, base.z}, 4.35f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f * DEG2RAD, kAmber);
    }
}

void draw_army(const World& world, const Army& army) {
    const Color color = to_color(world.factions[static_cast<std::size_t>(army.faction)].color);
    const float base_y = terrain_height_at(world, army.pos.x, army.pos.z);
    const Vector3 base{army.pos.x, base_y, army.pos.z};

    DrawCylinderEx(base + Vector3{0.0f, 0.05f, 0.0f}, base + Vector3{0.0f, 2.0f, 0.0f}, 0.34f, 0.23f, 7, shade(color, 0.70f));
    DrawSphere(Vector3{base.x, base.y + 2.42f, base.z}, 0.40f, shade(color, 1.20f));
    const Vector3 pole_base{base.x - 0.95f, base.y + 0.3f, base.z + 0.55f};
    const float pole_top = pole_base.y + 4.8f;
    DrawCylinderEx(pole_base, Vector3{pole_base.x, pole_top, pole_base.z}, 0.06f, 0.04f, 5, Color{45, 39, 30, 255});
    DrawCube(Vector3{pole_base.x - 0.55f, pole_top - 0.55f, pole_base.z}, 1.05f, 0.72f, 0.05f, color);
}

void draw_selected_marker(const World& world, const Province& province) {
    const float base_y = terrain_height_at(world, province.seed.x, province.seed.z);
    const Vector3 center{province.seed.x, base_y + 0.22f, province.seed.z};
    DrawCircle3D(center, 4.2f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f * DEG2RAD, kAmberBright);
    DrawCircle3D(Vector3{center.x, center.y + 0.08f, center.z}, 4.65f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f * DEG2RAD, Fade(kAmber, 0.55f));
}

void draw_world_labels(const World& world, const CameraRig& rig, int selected) {
    const int screen_w = GetScreenWidth();
    const int screen_h = GetScreenHeight();
    for (int pass = 0; pass < 2; ++pass) {
        for (const Province& province : world.provinces) {
            if ((pass == 0) == (province.id == selected)) {
                continue;
            }
            const float ground = terrain_height_at(world, province.seed.x, province.seed.z);
            const Vector2 screen = GetWorldToScreen(Vector3{province.seed.x, ground + 7.4f, province.seed.z}, rig.camera);
            if (screen.x < -80.0f || screen.x > screen_w + 80.0f || screen.y < 74.0f || screen.y > screen_h + 40.0f) {
                continue;
            }
            const bool is_selected = province.id == selected;
            const bool is_capital = province.capital;
            std::string label = province.name;
            const float font_size = is_capital ? 17.0f : 16.0f;
            const Vector2 label_size = measure(g_fonts.serif, province.name, font_size, 0.25f);
            const float padding_x = 10.0f;
            const float padding_y = 6.0f;
            const float marker_width = is_capital ? 14.0f : 0.0f;
            Rectangle rect{
                screen.x - (label_size.x + marker_width) * 0.5f - padding_x,
                screen.y - 26.0f - label_size.y * 0.5f - padding_y,
                label_size.x + marker_width + padding_x * 2.0f,
                label_size.y + padding_y * 2.0f,
            };
            rect.x = std::clamp(rect.x, 8.0f, static_cast<float>(screen_w) - rect.width - 8.0f);
            rect.y = std::clamp(rect.y, 84.0f, static_cast<float>(screen_h) - rect.height - 8.0f);
            draw_panel(rect, is_selected ? kAmber : Color{11, 18, 18, 225},
                       is_selected ? kAmberBright : (is_capital ? Fade(kAmber, 0.50f) : kPanelBorder), 0.28f);
            if (is_capital) {
                DrawPoly(Vector2{rect.x + padding_x + 5.0f, rect.y + rect.height * 0.5f}, 4, 4.2f, 45.0f,
                         is_selected ? kInkText : kAmber);
            }
            draw_text(g_fonts.serif, province.name,
                      Vector2{rect.x + padding_x + marker_width, rect.y + padding_y - 1.0f},
                      font_size, is_selected ? kInkText : (is_capital ? kAmberBright : kSand), 0.25f);
            if (is_selected) {
                DrawCircleLines(static_cast<int>(screen.x), static_cast<int>(screen.y + 24.0f), 10.0f, Fade(kAmberBright, 0.85f));
            }
        }
    }
}

UiState layout_ui(int width, int height, bool province_selected) {
    UiState ui;
    ui.top_bar = Rectangle{0.0f, 0.0f, static_cast<float>(width), 76.0f};
    ui.end_turn = Rectangle{static_cast<float>(width) - 208.0f, static_cast<float>(height) - 74.0f, 184.0f, 50.0f};
    ui.show_province_panel = province_selected;
    if (province_selected) {
        ui.province_panel = Rectangle{24.0f, static_cast<float>(height) - 182.0f, 418.0f, 158.0f};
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
    return false;
}

void draw_top_bar(const World& world, int width) {
    const Faction& faction = world.factions[static_cast<std::size_t>(world.player_faction)];
    const Color faction_color = to_color(faction.color);

    DrawRectangle(0, 0, width, 76, Color{9, 15, 17, 238});
    DrawRectangle(0, 75, width, 1, Fade(kAmber, 0.55f));
    DrawRectangle(0, 0, width, 2, Color{5, 8, 9, 255});

    const Vector2 crest_center{38.0f, 38.0f};
    DrawCircleV(crest_center, 21.0f, Color{9, 14, 16, 255});
    DrawCircleV(crest_center, 18.0f, faction_color);
    DrawRing(crest_center, 19.0f, 21.5f, 0.0f, 360.0f, 48, kAmber);
    draw_text_centered(g_fonts.serif, std::string(1, faction.name[0]), crest_center.x, crest_center.y - 14.0f, 23.0f, kInkText);

    draw_text(g_fonts.serif, "SILTCROWN", Vector2{72.0f, 9.0f}, 27.0f, kSand, 2.3f);
    draw_text(g_fonts.sans, faction.name, Vector2{74.0f, 45.0f}, 15.0f, faction_color, 0.5f);
    DrawCircleV(Vector2{64.0f, 51.5f}, 3.0f, kAmber);

    if (width >= 1340) {
        draw_text_centered(g_fonts.serif, "THE SILT SEA", static_cast<float>(width) * 0.5f, 15.0f, 18.0f, kAmber, 2.1f);
        const std::string date = "Year " + std::to_string(world.year) + "  -  " + season_name(world.season);
        draw_text_centered(g_fonts.sans, date, static_cast<float>(width) * 0.5f, 43.0f, 14.0f, kSandDim, 0.7f);
    }

    const float stats_right = static_cast<float>(width) - 26.0f;
    const float provinces_x = stats_right - 132.0f;
    const float treasury_x = provinces_x - 190.0f;

    draw_text(g_fonts.sans_bold, "TREASURY", Vector2{treasury_x, 13.0f}, 10.0f, kSandDim, 1.2f);
    draw_text(g_fonts.sans_bold, std::to_string(faction.treasury), Vector2{treasury_x, 29.0f}, 28.0f, kSand, 0.2f);
    draw_text(g_fonts.sans, "+" + std::to_string(faction.income) + " / turn", Vector2{treasury_x + 78.0f, 39.0f}, 12.0f, kAmber, 0.2f);

    draw_text(g_fonts.sans_bold, "PROVINCES", Vector2{provinces_x, 13.0f}, 10.0f, kSandDim, 1.2f);
    draw_text(g_fonts.sans_bold, std::to_string(faction.province_count) + " / 12", Vector2{provinces_x, 29.0f}, 25.0f, kSand, 0.2f);

}

void draw_end_turn_button(const UiState& ui, Vector2 mouse, bool& hovered) {
    hovered = point_in(ui.end_turn, mouse);
    const Color fill = hovered ? kAmberBright : kAmber;
    DrawRectangleRounded(Rectangle{ui.end_turn.x, ui.end_turn.y + 3.0f, ui.end_turn.width, ui.end_turn.height}, 0.18f, 8, Fade(Color{0, 0, 0, 255}, 0.30f));
    DrawRectangleRounded(ui.end_turn, 0.18f, 8, fill);
    DrawRectangleRoundedLinesEx(ui.end_turn, 0.18f, 8, 1.2f, hovered ? kSand : Fade(kAmberBright, 0.65f));
    draw_text_centered(g_fonts.sans_bold, "END TURN", ui.end_turn.x + ui.end_turn.width * 0.5f, ui.end_turn.y + 15.0f, 17.0f, kInkText, 1.4f);
}

void draw_province_panel(const World& world, const UiState& ui, int selected) {
    if (!ui.show_province_panel || selected < 0 || selected >= static_cast<int>(world.provinces.size())) {
        return;
    }
    const Province& province = world.provinces[static_cast<std::size_t>(selected)];
    const Faction& owner = world.factions[static_cast<std::size_t>(province.owner)];
    const Color owner_color = to_color(owner.color);

    draw_panel(ui.province_panel, kPanel, kPanelBorder, 0.09f);
    DrawRectangleRounded(Rectangle{ui.province_panel.x, ui.province_panel.y, 5.0f, ui.province_panel.height}, 0.25f, 5, owner_color);

    const float x = ui.province_panel.x + 22.0f;
    const float y = ui.province_panel.y + 14.0f;
    draw_text(g_fonts.sans_bold, "PROVINCE", Vector2{x, y}, 10.0f, kSandDim, 1.6f);
    draw_text(g_fonts.serif, province.name, Vector2{x, y + 16.0f}, 30.0f, kSand, 0.3f);

    const std::string owner_label = owner.name;
    const Vector2 owner_size = measure(g_fonts.sans, owner_label, 13.0f, 0.3f);
    const Rectangle owner_pill{ui.province_panel.x + ui.province_panel.width - owner_size.x - 44.0f, y + 9.0f,
                               owner_size.x + 28.0f, 28.0f};
    DrawRectangleRounded(owner_pill, 0.5f, 8, Fade(owner_color, 0.22f));
    DrawRectangleRoundedLinesEx(owner_pill, 0.5f, 8, 1.0f, Fade(owner_color, 0.8f));
    DrawCircleV(Vector2{owner_pill.x + 11.0f, owner_pill.y + 14.0f}, 4.0f, owner_color);
    draw_text(g_fonts.sans, owner_label, Vector2{owner_pill.x + 20.0f, owner_pill.y + 6.0f}, 13.0f, kSand, 0.3f);

    DrawLineEx(Vector2{x, ui.province_panel.y + 75.0f}, Vector2{ui.province_panel.x + ui.province_panel.width - 20.0f, ui.province_panel.y + 75.0f}, 1.0f, Fade(kSandDim, 0.35f));

    const float stat_y = ui.province_panel.y + 88.0f;
    auto stat = [&](float at_x, const std::string& label, const std::string& value, Color color) {
        draw_text(g_fonts.sans_bold, label, Vector2{at_x, stat_y}, 10.0f, kSandDim, 1.1f);
        draw_text(g_fonts.sans_bold, value, Vector2{at_x, stat_y + 15.0f}, 20.0f, color, 0.2f);
    };
    stat(x, "INCOME", "+" + std::to_string(province.income), kAmber);
    stat(x + 96.0f, "GARRISON", std::to_string(province.garrison), kSand);
    stat(x + 204.0f, "STATUS", province.capital ? "CAPITAL" : "PROVINCE", province.capital ? kAmberBright : kSand);

    const Army* army = nullptr;
    for (const Army& candidate : world.armies) {
        if (candidate.province == province.id) {
            army = &candidate;
            break;
        }
    }
    if (army != nullptr) {
        draw_text(g_fonts.sans, "Army: " + army->name + "  -  " + std::to_string(army->strength), Vector2{x, ui.province_panel.y + 135.0f}, 12.0f, kSandDim, 0.2f);
    } else {
        draw_text(g_fonts.sans, "No army in the field", Vector2{x, ui.province_panel.y + 135.0f}, 12.0f, kSandDim, 0.2f);
    }
}

void draw_controls_hint(float width, float height) {
    if (width < 1150) {
        return;
    }
    const std::string hint = "RMB drag orbit   |   Wheel zoom   |   WASD pan   |   Click inspect";
    const Vector2 size = measure(g_fonts.sans, hint, 12.0f, 0.4f);
    const float x = width * 0.5f - size.x * 0.5f;
    const float y = height - 28.0f;
    DrawRectangleRounded(Rectangle{x - 14.0f, y - 7.0f, size.x + 28.0f, 26.0f}, 0.5f, 8, Fade(kInk, 0.62f));
    draw_text(g_fonts.sans, hint, Vector2{x, y}, 12.0f, Fade(kSand, 0.82f), 0.4f);
}

void draw_toast(const std::string& text, float alpha) {
    if (alpha <= 0.0f || text.empty()) {
        return;
    }
    const float width = static_cast<float>(GetScreenWidth());
    const Vector2 size = measure(g_fonts.sans_bold, text, 15.0f, 0.5f);
    Rectangle rect{width * 0.5f - size.x * 0.5f - 20.0f, 94.0f, size.x + 40.0f, 40.0f};
    draw_panel(rect, Fade(kInk, 0.88f * alpha), Fade(kAmber, 0.55f * alpha), 0.45f);
    draw_text(g_fonts.sans_bold, text, Vector2{rect.x + 20.0f, rect.y + 11.0f}, 15.0f, Fade(kSand, alpha), 0.5f);
}

}  // namespace

int main(int argc, char** argv) {
    std::string screenshot_path;
    int initial_selection = -1;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot_path = argv[++i];
        } else if (std::strcmp(argv[i], "--select") == 0 && i + 1 < argc) {
            initial_selection = std::atoi(argv[++i]);
        }
    }

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1600, 900, "Siltcrown - The Silt Sea");
    SetWindowMinSize(1024, 640);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    load_fonts();
    setup_shaders();

    World world = make_world();
    const CameraRig initial_camera;
    CameraRig rig = initial_camera;
    rig.camera.projection = CAMERA_PERSPECTIVE;

    g_scene.terrain = build_terrain(world, g_scene.terrain_shader);
    {
        Mesh water_mesh = GenMeshPlane(520.0f, 520.0f, 1, 1);
        g_scene.water = LoadModelFromMesh(water_mesh);
        g_scene.water.materials[0].shader = g_scene.water_shader;
    }

    int selected = initial_selection;
    bool screenshot_mode = !screenshot_path.empty();
    if (screenshot_mode && initial_selection < 0) {
        selected = 0;
    }
    float toast_timer = 0.0f;
    std::string toast_text;
    int frame = 0;

    const Color sky_top = kWaterTop;
    const Color sky_bottom = kWaterBottom;
    const Color fog_color = {96, 101, 86, 255};

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        const Vector2 mouse = GetMousePosition();
        const UiState ui = layout_ui(width, height, selected >= 0);
        const bool over_ui = pointer_over_ui(ui, mouse);

        update_camera(rig);

        if (!screenshot_mode) {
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
                selected = -1;
            }
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (point_in(ui.end_turn, mouse)) {
                    const int income = world.factions[static_cast<std::size_t>(world.player_faction)].income;
                    end_turn(world);
                    toast_text = "Year " + std::to_string(world.year) + "  -  " + season_name(world.season) +
                                 "  -  +" + std::to_string(income) + " gold";
                    toast_timer = 3.0f;
                } else if (!over_ui) {
                    selected = pick_province(world, rig, mouse);
                }
            }
        }
        update_camera(rig);
        toast_timer = std::max(0.0f, toast_timer - dt);

        BeginDrawing();
        ClearBackground(kWaterTop);
        DrawRectangleGradientV(0, 0, width, height, sky_top, sky_bottom);

        BeginMode3D(rig.camera);
        update_shader_common(rig, fog_color);
        DrawModel(g_scene.terrain, Vector3{0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
        DrawModel(g_scene.water, Vector3{0.0f, 0.10f, 0.0f}, 1.0f, WHITE);
        draw_borders(world, selected);
        for (const Province& province : world.provinces) {
            draw_town(world, province, to_color(world.factions[static_cast<std::size_t>(province.owner)].color));
        }
        for (const Army& army : world.armies) {
            draw_army(world, army);
        }
        if (selected >= 0 && selected < static_cast<int>(world.provinces.size())) {
            draw_selected_marker(world, world.provinces[static_cast<std::size_t>(selected)]);
            const float ground = terrain_height_at(world, world.provinces[static_cast<std::size_t>(selected)].seed.x,
                                                    world.provinces[static_cast<std::size_t>(selected)].seed.z);
            const Vector3 ring_center{world.provinces[static_cast<std::size_t>(selected)].seed.x, ground + 0.16f,
                                      world.provinces[static_cast<std::size_t>(selected)].seed.z};
            DrawCircle3D(ring_center, 3.45f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f * DEG2RAD, Fade(kAmberBright, 0.78f));
        }
        EndMode3D();

        draw_world_labels(world, rig, selected);

                draw_top_bar(world, width);
        bool end_hovered = false;
        draw_end_turn_button(ui, mouse, end_hovered);
        draw_province_panel(world, ui, selected);
        draw_controls_hint(static_cast<float>(width), static_cast<float>(height));
        if (toast_timer > 0.0f) {
            draw_toast(toast_text, std::clamp(toast_timer / 0.8f, 0.0f, 1.0f));
        }
        if (screenshot_mode) {
            DrawRectangle(0, height - 3, width, 3, Fade(kAmber, 0.45f));
        }
        EndDrawing();

        if (end_hovered && !screenshot_mode) {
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

    UnloadModel(g_scene.terrain);
    UnloadModel(g_scene.water);
    UnloadShader(g_scene.terrain_shader);
    UnloadShader(g_scene.water_shader);
    UnloadFont(g_fonts.serif);
    UnloadFont(g_fonts.sans);
    UnloadFont(g_fonts.sans_bold);
    CloseWindow();
    return 0;
}
