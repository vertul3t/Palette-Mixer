
#include <raylib.h>
#include <nlohmann/json.hpp>

#include <vector>
#include <string>
#include <fstream>
#include <cstdio>
#include <algorithm>
#include <cmath>

using json = nlohmann::json;

// ==================== SETTINGS ====================

const int SCREEN_WIDTH = 900;
const int SCREEN_HEIGHT = 650;

const Color BACKGROUND = { 20, 22, 29, 255 };
const Color PANEL = { 31, 34, 44, 255 };
const Color PANEL_LIGHT = { 42, 46, 58, 255 };
const Color TEXT = { 235, 238, 245, 255 };
const Color MUTED = { 145, 153, 170, 255 };
const Color ACCENT = { 100, 145, 255, 255 };

const char* SAVE_FILE = "palette.json";

// ==================== COLOR FUNCTIONS ====================

Color Mix(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);

    return {
        (unsigned char)std::lround(a.r + (b.r - a.r) * t),
        (unsigned char)std::lround(a.g + (b.g - a.g) * t),
        (unsigned char)std::lround(a.b + (b.b - a.b) * t),
        255
    };
}

std::string ToHex(Color c) {
    char buffer[8];

    std::snprintf(
        buffer,
        sizeof(buffer),
        "#%02X%02X%02X",
        c.r, c.g, c.b
    );

    return buffer;
}

Color FromHex(int r, int g, int b) {
    return {
        (unsigned char)std::clamp(r, 0, 255),
        (unsigned char)std::clamp(g, 0, 255),
        (unsigned char)std::clamp(b, 0, 255),
        255
    };
}

// ==================== JSON ====================

bool SavePalette(const std::vector<Color>& palette) {
    try {
        json data = json::array();

        for (const Color& c : palette) {
            data.push_back({
                { "r", c.r },
                { "g", c.g },
                { "b", c.b }
                });
        }

        std::ofstream file(SAVE_FILE);

        if (!file.is_open())
            return false;

        file << data.dump(4);

        return file.good();
    }
    catch (...) {
        return false;
    }
}

bool LoadPalette(std::vector<Color>& palette) {
    try {
        std::ifstream file(SAVE_FILE);

        if (!file.is_open())
            return false;

        json data;
        file >> data;

        if (!data.is_array())
            return false;

        std::vector<Color> loaded;

        for (const auto& item : data) {
            if (!item.is_object() ||
                !item.contains("r") ||
                !item.contains("g") ||
                !item.contains("b"))
                continue;

            if (!item["r"].is_number() ||
                !item["g"].is_number() ||
                !item["b"].is_number())
                continue;

            loaded.push_back(FromHex(
                item["r"].get<int>(),
                item["g"].get<int>(),
                item["b"].get<int>()
            ));
        }

        palette = loaded;
        return true;
    }
    catch (...) {
        return false;
    }
}

// ==================== UI FUNCTIONS ====================

void DrawPanel(Rectangle r) {
    DrawRectangleRounded(r, 0.08f, 12, PANEL);
}

void DrawLabel(const char* text, float x, float y, int size = 18) {
    DrawText(text, (int)x, (int)y, size, TEXT);
}

void DrawSlider(
    const char* name,
    Rectangle r,
    float& value,
    float maxValue,
    Color color
) {
    DrawLabel(name, r.x, r.y - 23, 16);

    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%.0f", value);

    DrawText(
        buffer,
        (int)(r.x + r.width - 35),
        (int)(r.y - 23),
        16,
        MUTED
    );

    DrawRectangleRounded(r, 0.5f, 8, PANEL_LIGHT);

    float normalized = std::clamp(value / maxValue, 0.0f, 1.0f);

    Rectangle fill = {
        r.x,
        r.y,
        r.width * normalized,
        r.height
    };

    DrawRectangleRounded(fill, 0.5f, 8, color);

    float knobX = r.x + r.width * normalized;

    DrawCircle(
        (int)knobX,
        (int)(r.y + r.height / 2),
        9,
        WHITE
    );

    Vector2 mouse = GetMousePosition();

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(mouse, {
            r.x - 8,
            r.y - 12,
            r.width + 16,
            r.height + 24
            })) {

        value = std::clamp(
            ((mouse.x - r.x) / r.width) * maxValue,
            0.0f,
            maxValue
        );
    }
}

bool DrawButton(
    Rectangle r,
    const char* label,
    Color color = PANEL_LIGHT
) {
    Vector2 mouse = GetMousePosition();

    bool hover = CheckCollisionPointRec(mouse, r);

    DrawRectangleRounded(
        r,
        0.18f,
        10,
        hover ? ACCENT : color
    );

    int textWidth = MeasureText(label, 17);

    DrawText(
        label,
        (int)(r.x + (r.width - textWidth) / 2),
        (int)(r.y + (r.height - 17) / 2),
        17,
        WHITE
    );

    return hover &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void DrawColorCard(
    Rectangle r,
    Color color,
    const char* title
) {
    DrawPanel(r);

    DrawLabel(title, r.x + 16, r.y + 13, 17);

    DrawRectangleRounded(
        { r.x + 16, r.y + 43, r.width - 32, 90 },
        0.12f,
        10,
        color
    );

    std::string hex = ToHex(color);

    DrawText(
        hex.c_str(),
        (int)(r.x + 16),
        (int)(r.y + 143),
        21,
        TEXT
    );
}

// ==================== MAIN ====================

int main() {
    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Palette Mixer - Color Studio"
    );

    SetTargetFPS(60);

    Color colorA = { 255, 75, 90, 255 };
    Color colorB = { 70, 145, 255, 255 };

    float mixValue = 0.5f;

    std::vector<Color> palette;

    std::string status = "Welcome to Palette Mixer";
    Color statusColor = MUTED;

    LoadPalette(palette);

    while (!WindowShouldClose()) {

        Color result = Mix(colorA, colorB, mixValue);

        BeginDrawing();

        ClearBackground(BACKGROUND);

        // HEADER

        DrawText(
            "PALETTE MIXER",
            30, 20, 30, TEXT
        );

        DrawText(
            "COLOR STUDIO",
            32, 54, 14, MUTED
        );

        // COLOR PANELS

        DrawPanel({ 20, 90, 270, 245 });
        DrawPanel({ 315, 90, 270, 245 });
        DrawPanel({ 610, 90, 270, 245 });

        // RGB SLIDERS - COLOR A

        DrawLabel("COLOR A", 40, 105, 20);

        float ar = colorA.r;
        float ag = colorA.g;
        float ab = colorA.b;

        DrawSlider(
            "RED",
            { 40, 160, 220, 10 },
            ar, 255, RED
        );

        DrawSlider(
            "GREEN",
            { 40, 220, 220, 10 },
            ag, 255, GREEN
        );

        DrawSlider(
            "BLUE",
            { 40, 280, 220, 10 },
            ab, 255, BLUE
        );

        colorA = FromHex(
            (int)ar,
            (int)ag,
            (int)ab
        );

        // RGB SLIDERS - COLOR B

        DrawLabel("COLOR B", 335, 105, 20);

        float br = colorB.r;
        float bg = colorB.g;
        float bb = colorB.b;

        DrawSlider(
            "RED",
            { 335, 160, 220, 10 },
            br, 255, RED
        );

        DrawSlider(
            "GREEN",
            { 335, 220, 220, 10 },
            bg, 255, GREEN
        );

        DrawSlider(
            "BLUE",
            { 335, 280, 220, 10 },
            bb, 255, BLUE
        );

        colorB = FromHex(
            (int)br,
            (int)bg,
            (int)bb
        );

        // MIX RESULT

        result = Mix(colorA, colorB, mixValue);

        DrawColorCard(
            { 610, 90, 270, 245 },
            result,
            "MIX RESULT"
        );

        // MIX SLIDER

        DrawPanel({ 20, 355, 860, 110 });

        DrawLabel("MIXING RATIO", 40, 370, 19);

        char ratioText[32];

        std::snprintf(
            ratioText,
            sizeof(ratioText),
            "%.0f%% / %.0f%%",
            (1.0f - mixValue) * 100,
            mixValue * 100
        );

        DrawText(
            ratioText,
            740, 372, 18, ACCENT
        );

        DrawSlider(
            "COLOR A  <->  COLOR B",
            { 40, 425, 800, 12 },
            mixValue, 1.0f, ACCENT
        );

        // ACTION BUTTONS

        if (DrawButton(
            { 20, 485, 195, 42 },
            "ADD COLOR",
            ACCENT
        )) {
            palette.push_back(result);
            status = "Color added to palette!";
            statusColor = GREEN;
        }

        if (DrawButton(
            { 235, 485, 195, 42 },
            "SAVE PALETTE"
        )) {
            if (SavePalette(palette)) {
                status = "Palette saved successfully!";
                statusColor = GREEN;
            }
            else {
                status = "Could not save palette!";
                statusColor = RED;
            }
        }

        if (DrawButton(
            { 450, 485, 195, 42 },
            "LOAD PALETTE"
        )) {
            if (LoadPalette(palette)) {
                status = "Palette loaded successfully!";
                statusColor = GREEN;
            }
            else {
                status = "Could not load palette!";
                statusColor = RED;
            }
        }

        if (DrawButton(
            { 665, 485, 195, 42 },
            "CLEAR PALETTE"
        )) {
            palette.clear();
            status = "Palette cleared!";
            statusColor = MUTED;
        }

        // PALETTE AREA

        DrawLabel("MY PALETTE", 25, 545, 19);

        DrawText(
            TextFormat("%i COLORS", (int)palette.size()),
            750, 548, 15, MUTED
        );

        // PALETTE SWATCHES

        for (int i = 0; i < (int)palette.size(); ++i) {

            int col = i % 10;
            int row = i / 10;

            Rectangle r = {
                25.0f + col * 86.0f,
                580.0f + row * 65.0f,
                76.0f,
                43.0f
            };

            DrawRectangleRounded(
                r,
                0.15f,
                8,
                palette[i]
            );

            if (CheckCollisionPointRec(
                GetMousePosition(), r
            )) {
                DrawRectangleLinesEx(
                    r, 2, WHITE
                );

                if (IsMouseButtonPressed(
                    MOUSE_BUTTON_LEFT
                )) {
                    SetClipboardText(
                        ToHex(palette[i]).c_str()
                    );

                    status = "HEX copied to clipboard!";
                    statusColor = GREEN;
                }

                if (IsMouseButtonPressed(
                    MOUSE_BUTTON_RIGHT
                )) {
                    palette.erase(
                        palette.begin() + i
                    );

                    status = "Color removed!";
                    statusColor = MUTED;

                    break;
                }
            }
        }

        // STATUS

        DrawText(
            status.c_str(),
            25, SCREEN_HEIGHT - 25,
            15,
            statusColor
        );

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
