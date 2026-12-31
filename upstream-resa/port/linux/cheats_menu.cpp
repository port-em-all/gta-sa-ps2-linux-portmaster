// Cheats menu for the port: one overlay list of every cheat this build has (CCheat's 92 slots), usable without a
// keyboard, without typing cheat codes and without remembering button sequences. Favorites are kept in
// $GTASA_USER_DIR/cheats_favorites.txt. The game pauses while the menu is open.
//
// Pad:     L1 + R1 + Select opens and closes it.  D-pad or left stick moves (hold to repeat), L1/R1 pages,
//          Cross uses the cheat, Triangle adds/removes it from Favorites, L2/R2 switches All / Favorites,
//          Circle closes. The game sees no input while the menu is open.
// Keyboard: F10 opens and closes it.  Up/Down (or PgUp/PgDn) moves/pages, Enter uses, F favorites,
//          Tab switches All / Favorites, Esc closes.
//
// Built into the Linux port only (port/linux/CMakeLists.txt): PortCheatsMenuUpdate is called from CGame::Process after
// CPad::UpdatePads and PortCheatsMenuRender at the end of Idle's drawing, before the frame is swapped.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Control/cheat.h"
#include "Core/Pad.h"
#include "Core/Timer.h"
#include "Maths/Rect.h"
#include "Renderer/color.h"
#include "Renderer/sprite2d.h"
#include "skeleton/skeleton.h"
#include "cheats_font_atlas.h"

extern "C" void PortCheatsMenuUpdate();
extern "C" void PortCheatsMenuRender();

namespace
{
enum CheatCategory
{
    CAT_WEAPONS = 0,
    CAT_PLAYER,
    CAT_WANTED,
    CAT_WEATHER,
    CAT_TIME,
    CAT_SPAWN,
    CAT_VEHICLE,
    CAT_PEDS,
    CAT_WORLD,
    CAT_COUNT
};
static const char *const s_catNames[CAT_COUNT] = {"WEAPONS", "PLAYER", "WANTED", "WEATHER", "TIME",
                                                  "SPAWN", "VEHICLE", "PEDS", "WORLD"};

struct CheatEntry
{
    unsigned char index;
    unsigned char toggle;  // CCheat::m_aCheatFunctions[index] == NULL: ActivateCheat flips its active flag
    unsigned char cat;
    const char *name;
};

// One row for each slot of CCheat::m_aCheatFunctions that does something (slot 59, PredatorCheat, is empty).
// The labels are the cheats of the PC/PS2 game in plain words.
static const CheatEntry s_cheats[] = {
    {0, 0, CAT_WEAPONS, "Weapons: basic (Thug's tools)"},
    {1, 0, CAT_WEAPONS, "Weapons: professional"},
    {2, 0, CAT_WEAPONS, "Weapons: heavy (Nutter's tools)"},
    {3, 0, CAT_PLAYER, "Full health, armour and money"},
    {4, 0, CAT_WANTED, "Raise wanted level"},
    {5, 0, CAT_WANTED, "Lower wanted level"},
    {6, 0, CAT_WEATHER, "Weather: sunny"},
    {7, 0, CAT_WEATHER, "Weather: extra sunny"},
    {8, 0, CAT_WEATHER, "Weather: cloudy"},
    {9, 0, CAT_WEATHER, "Weather: rainy"},
    {10, 0, CAT_WEATHER, "Weather: foggy"},
    {11, 1, CAT_TIME, "Fast weather cycle"},
    {12, 0, CAT_TIME, "Fast game time"},
    {13, 0, CAT_TIME, "Slow game time"},
    {14, 0, CAT_PEDS, "Mayhem (everyone armed)"},
    {15, 0, CAT_PEDS, "Everyone attacks player"},
    {16, 1, CAT_WEAPONS, "Weapons for everyone"},
    {17, 0, CAT_SPAWN, "Spawn Rhino (tank)"},
    {18, 0, CAT_SPAWN, "Spawn Bloodring Banger"},
    {19, 0, CAT_SPAWN, "Spawn Rancher"},
    {20, 0, CAT_SPAWN, "Spawn Hotring Racer A"},
    {21, 0, CAT_SPAWN, "Spawn Hotring Racer B"},
    {22, 0, CAT_SPAWN, "Spawn Romero (hearse)"},
    {23, 0, CAT_SPAWN, "Spawn Love Fist limo"},
    {24, 0, CAT_SPAWN, "Spawn Trashmaster"},
    {25, 0, CAT_SPAWN, "Spawn Golfcart"},
    {26, 0, CAT_WORLD, "Blow up all cars"},
    {27, 1, CAT_WORLD, "Only render wheels"},
    {28, 1, CAT_VEHICLE, "Strong grip"},
    {29, 0, CAT_PLAYER, "Suicide"},
    {30, 1, CAT_WORLD, "Traffic lights: no stopping"},
    {31, 1, CAT_PEDS, "Mad drivers"},
    {32, 0, CAT_WORLD, "Pink cars"},
    {33, 0, CAT_WORLD, "Black cars"},
    {34, 1, CAT_WORLD, "Back to the Future"},
    {35, 1, CAT_WORLD, "Flying fish"},
    {36, 0, CAT_PLAYER, "Fat CJ"},
    {37, 0, CAT_PLAYER, "Max muscle"},
    {38, 0, CAT_PLAYER, "Skinny CJ"},
    {39, 0, CAT_PEDS, "Elvis lives"},
    {40, 0, CAT_PEDS, "Village people"},
    {41, 0, CAT_PEDS, "Beach party"},
    {42, 0, CAT_PEDS, "Gangs only"},
    {43, 0, CAT_PEDS, "Gangland"},
    {44, 0, CAT_PEDS, "Ninja town"},
    {45, 0, CAT_PEDS, "Love Conquers All"},
    {46, 0, CAT_VEHICLE, "All cars are shit"},
    {47, 0, CAT_VEHICLE, "All cars are great"},
    {48, 1, CAT_VEHICLE, "Flying cars"},
    {49, 1, CAT_WORLD, "Super bunny hop"},
    {50, 0, CAT_SPAWN, "Spawn Hydra (jump jet)"},
    {51, 0, CAT_SPAWN, "Spawn Vortex"},
    {52, 1, CAT_VEHICLE, "Vehicle of death"},
    {53, 1, CAT_VEHICLE, "Nitro"},
    {54, 1, CAT_VEHICLE, "Superpower car (bubble cars)"},
    {55, 1, CAT_TIME, "Always midnight"},
    {56, 1, CAT_TIME, "Always dusk"},
    {57, 0, CAT_WEATHER, "Weather: storm"},
    {58, 0, CAT_WEATHER, "Weather: sandstorm"},
    {60, 1, CAT_PLAYER, "High jump"},
    {61, 1, CAT_PLAYER, "Bulletproof"},
    {62, 1, CAT_PLAYER, "Scuba"},
    {63, 0, CAT_PLAYER, "Parachute"},
    {64, 0, CAT_PLAYER, "Jetpack"},
    {65, 0, CAT_WANTED, "Never wanted"},
    {66, 0, CAT_WANTED, "Six stars wanted"},
    {67, 1, CAT_PLAYER, "Super punch"},
    {68, 1, CAT_PLAYER, "Never hungry"},
    {69, 0, CAT_WORLD, "Riot"},
    {70, 0, CAT_WORLD, "Funhouse"},
    {71, 0, CAT_WORLD, "Adrenaline"},
    {72, 1, CAT_WEAPONS, "Full clip (infinite ammo)"},
    {73, 0, CAT_VEHICLE, "Drive-by"},
    {74, 1, CAT_WORLD, "Ghost town"},
    {75, 0, CAT_WORLD, "Countryside invasion"},
    {76, 1, CAT_PEDS, "Recruit gang: pistols"},
    {77, 1, CAT_PEDS, "Recruit gang: SMGs"},
    {78, 1, CAT_PEDS, "Recruit gang: rockets"},
    {79, 1, CAT_PLAYER, "Max respect"},
    {80, 1, CAT_PLAYER, "Max sex appeal"},
    {81, 0, CAT_PLAYER, "Max stamina"},
    {82, 0, CAT_PLAYER, "Max weapon skill"},
    {83, 0, CAT_PLAYER, "Max vehicle skill"},
    {84, 0, CAT_SPAWN, "Spawn Hunter (Apache)"},
    {85, 0, CAT_SPAWN, "Spawn Quadbike"},
    {86, 0, CAT_SPAWN, "Spawn Tanker"},
    {87, 0, CAT_SPAWN, "Spawn Dozer"},
    {88, 0, CAT_SPAWN, "Spawn Stunt Plane"},
    {89, 0, CAT_SPAWN, "Spawn Monster Truck"},
    {90, 1, CAT_VEHICLE, "Pimp mode"},
    {91, 1, CAT_VEHICLE, "Taxi nitro"},
};
static const int NUM_CHEATS = (int)(sizeof(s_cheats) / sizeof(s_cheats[0]));

const int ROWS = 12;  // rows shown at once
enum { LIST_ALL = 0, LIST_FAVORITES = 1 };
const int REPEAT_DELAY = 14;  // steps before a held direction repeats (30 steps = 1 s)
const int REPEAT_EVERY = 3;   // steps between repeats after that

bool s_open;
bool s_waitRelease;  // after closing: the button that closed it isn't seen by the game when it's let go
int s_filter;
int s_selected;
int s_top;
int s_view[96];
int s_viewCount;
int s_order[NUM_CHEATS];  // slot of each cheat in category order (stable within a category)
bool s_orderBuilt;
bool s_favorites[128];
bool s_favoritesLoaded;
bool s_pausedBefore;
int s_ticksSinceStatus;
char s_status[96];
int s_statusKind;  // 0 none, 1 success/applied, 2 favorites, 3 neutral/toggle off
int s_repeatUp, s_repeatDown;
bool s_lastUp, s_lastDown, s_lastPageUp, s_lastPageDown, s_lastApply, s_lastClose, s_lastFavorite, s_lastFilter;
bool s_lastOpenPad, s_lastOpenKey;

void FavoritesPath(char *path, size_t size)
{
    const char *dir = getenv("GTASA_USER_DIR");
    if (dir && *dir)
        snprintf(path, size, "%s/cheats_favorites.txt", dir);
    else
        path[0] = '\0';
}

void LoadFavorites()
{
    if (s_favoritesLoaded)
        return;
    s_favoritesLoaded = true;
    memset(s_favorites, 0, sizeof(s_favorites));
    char path[512];
    FavoritesPath(path, sizeof(path));
    if (!path[0])
        return;
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[32];
    while (fgets(line, sizeof(line), f))
    {
        const int at = atoi(line);
        if (at >= 0 && at < 128)
            s_favorites[at] = true;
    }
    fclose(f);
}

void SaveFavorites()
{
    char path[512];
    FavoritesPath(path, sizeof(path));
    if (!path[0])
        return;
    FILE *f = fopen(path, "w");
    if (!f)
        return;
    for (int i = 0; i < 128; ++i)
        if (s_favorites[i])
            fprintf(f, "%d\n", i);
    fclose(f);
}

void BuildOrder()
{
    if (s_orderBuilt)
        return;
    s_orderBuilt = true;
    for (int i = 0; i < NUM_CHEATS; ++i)
        s_order[i] = i;
    for (int i = 1; i < NUM_CHEATS; ++i)
    {
        const int v = s_order[i];
        int j = i - 1;
        while (j >= 0 && s_cheats[s_order[j]].cat > s_cheats[v].cat)
        {
            s_order[j + 1] = s_order[j];
            --j;
        }
        s_order[j + 1] = v;
    }
}

void BuildView()
{
    BuildOrder();
    s_viewCount = 0;
    for (int k = 0; k < NUM_CHEATS; ++k)
    {
        const int i = s_order[k];
        if (s_filter == LIST_ALL || s_favorites[s_cheats[i].index])
            s_view[s_viewCount++] = i;
    }
}

void ScrollToSelected()
{
    if (s_viewCount <= 0)
    {
        s_selected = 0;
        s_top = 0;
        return;
    }
    if (s_selected < 0)
        s_selected = 0;
    if (s_selected >= s_viewCount)
        s_selected = s_viewCount - 1;
    if (s_selected < s_top)
        s_top = s_selected;
    if (s_selected >= s_top + ROWS)
        s_top = s_selected - ROWS + 1;
    if (s_top > s_viewCount - ROWS)
        s_top = s_viewCount - ROWS;
    if (s_top < 0)
        s_top = 0;
}

void MoveSelection(int delta)
{
    if (s_viewCount <= 0)
        return;
    s_selected = (s_selected + delta) % s_viewCount;
    if (s_selected < 0)
        s_selected += s_viewCount;
    ScrollToSelected();
}

void ClearGameInput(CPad *pad)
{
    pad->NewState.Clear();
    pad->OldState.Clear();
    memset(&CPad::NewKeyState, 0, sizeof(CPad::NewKeyState));
    memset(&CPad::OldKeyState, 0, sizeof(CPad::OldKeyState));
}

// While the menu eats the input, the game's key state is refilled from the keyboard's held keys every frame
// (CPad::UpdatePads copies TempKeyState), so a button still held would look like a fresh press. True while any
// button the menu uses is down.
bool MenuButtonHeld(const CPad *pad)
{
    const CControllerState &s = pad->NewState;
    return s.DPadUp || s.DPadDown || s.DPadLeft || s.DPadRight || s.LeftShoulder1 || s.RightShoulder1 || s.LeftShoulder2 ||
           s.RightShoulder2 || s.ButtonCross || s.ButtonSquare || s.ButtonCircle || s.ButtonTriangle || s.Select || s.Start ||
           CPad::NewKeyState.kUP || CPad::NewKeyState.kDOWN || CPad::NewKeyState.kLEFT || CPad::NewKeyState.kRIGHT ||
           CPad::NewKeyState.kENTER || CPad::NewKeyState.kNUMPAD_ENTER || CPad::NewKeyState.kESC || CPad::NewKeyState.kBACKSP ||
           CPad::NewKeyState.kPGUP || CPad::NewKeyState.kPGDN || CPad::NewKeyState.kTAB || CPad::NewKeyState.kFunc[9] ||
           CPad::NewKeyState.kAscii['f'] || CPad::NewKeyState.kAscii['F'];
}

void ApplySelected()
{
    if (s_viewCount <= 0)
        return;
    const CheatEntry &c = s_cheats[s_view[s_selected]];
    CCheat::ActivateCheat(c.index);
    if (c.toggle)
    {
        const bool on = CCheat::IsCheatActive(c.index);
        snprintf(s_status, sizeof(s_status), "%s: %s", c.name, on ? "ON" : "OFF");
        s_statusKind = on ? 1 : 3;
    }
    else
    {
        snprintf(s_status, sizeof(s_status), "Applied: %s", c.name);
        s_statusKind = 1;
    }
    s_ticksSinceStatus = 0;
}

void ToggleFavorite()
{
    if (s_viewCount <= 0)
        return;
    const int slot = s_view[s_selected];
    const int cheat = s_cheats[slot].index;
    s_favorites[cheat] = !s_favorites[cheat];
    SaveFavorites();
    snprintf(s_status, sizeof(s_status), "%s", s_favorites[cheat] ? "Added to favorites" : "Removed from favorites");
    s_statusKind = 2;
    s_ticksSinceStatus = 0;
    if (s_filter == LIST_FAVORITES)
    {
        // keeps the cursor at the same place in the shortened list
        BuildView();
        ScrollToSelected();
    }
}

void SwitchFilter()
{
    const int wasSlot = s_viewCount > 0 ? s_view[s_selected] : -1;
    s_filter = s_filter == LIST_ALL ? LIST_FAVORITES : LIST_ALL;
    BuildView();
    s_selected = 0;
    s_top = 0;
    if (wasSlot >= 0)
    {
        for (int i = 0; i < s_viewCount; ++i)
            if (s_view[i] == wasSlot)
            {
                s_selected = i;
                break;
            }
    }
    ScrollToSelected();
    s_ticksSinceStatus = 1000;
    s_status[0] = '\0';
}
}  // namespace

extern "C" void PortCheatsMenuUpdate()
{
    CPad *pad = CPad::GetPad(0);
    if (!pad)
        return;

    LoadFavorites();

    // edges, from the game's pad state and keyboard state before any of it is cleared
    const bool openPad = pad->NewState.LeftShoulder1 && pad->NewState.RightShoulder1 && pad->NewState.Select;
    const bool openKey = CPad::NewKeyState.kFunc[9] != 0;  // F10
    const bool openPadEdge = openPad && !s_lastOpenPad;
    const bool openKeyEdge = openKey && !s_lastOpenKey;
    s_lastOpenPad = openPad;
    s_lastOpenKey = openKey;

    if (s_waitRelease)
    {
        if (MenuButtonHeld(pad))
        {
            ClearGameInput(pad);
            return;
        }
        s_waitRelease = false;
    }

    if (!s_open)
    {
        if (openPadEdge || openKeyEdge)
        {
            s_open = true;
            s_selected = 0;
            s_top = 0;
            s_status[0] = '\0';
            s_statusKind = 0;
            s_ticksSinceStatus = 1000;
            s_repeatUp = s_repeatDown = 0;
            s_lastUp = s_lastDown = s_lastPageUp = s_lastPageDown = s_lastApply = s_lastClose = s_lastFavorite = s_lastFilter = true;
            s_pausedBefore = CTimer::m_UserPause;
            CTimer::m_UserPause = true;
            BuildView();
            ClearGameInput(pad);
            return;
        }
        return;
    }

    const bool stickUp = pad->NewState.LeftStickY < -90;
    const bool stickDown = pad->NewState.LeftStickY > 90;
    const bool up = pad->NewState.DPadUp != 0 || stickUp || CPad::NewKeyState.kUP != 0;
    const bool down = pad->NewState.DPadDown != 0 || stickDown || CPad::NewKeyState.kDOWN != 0;
    const bool pageUp = pad->NewState.LeftShoulder1 != 0 || CPad::NewKeyState.kPGUP != 0;
    const bool pageDown = pad->NewState.RightShoulder1 != 0 || CPad::NewKeyState.kPGDN != 0;
    const bool apply = pad->NewState.ButtonCross != 0 || CPad::NewKeyState.kENTER != 0 ||
                       CPad::NewKeyState.kNUMPAD_ENTER != 0;
    // Enter also maps to the pad's Triangle through VEHICLE_ENTER_EXIT, so only count a Triangle that isn't
    // the keyboard's Enter; 'F' is checked as an ASCII key directly (it also maps to VEHICLE_ENTER_EXIT).
    const bool favorite = (pad->NewState.ButtonTriangle != 0 && !apply) || CPad::NewKeyState.kAscii['f'] != 0 ||
                          CPad::NewKeyState.kAscii['F'] != 0;
    const bool filterButton = pad->NewState.LeftShoulder2 != 0 || pad->NewState.RightShoulder2 != 0 ||
                              pad->NewState.DPadLeft != 0 || pad->NewState.DPadRight != 0 ||
                              CPad::NewKeyState.kTAB != 0 || CPad::NewKeyState.kLEFT != 0 ||
                              CPad::NewKeyState.kRIGHT != 0;
    const bool close = pad->NewState.ButtonCircle != 0 || pad->NewState.Select != 0 || CPad::NewKeyState.kESC != 0 ||
                       CPad::NewKeyState.kBACKSP != 0;

    const bool upEdge = up && !s_lastUp;
    const bool downEdge = down && !s_lastDown;
    const bool pageUpEdge = pageUp && !s_lastPageUp;
    const bool pageDownEdge = pageDown && !s_lastPageDown;
    const bool applyEdge = apply && !s_lastApply;
    const bool favoriteEdge = favorite && !s_lastFavorite;
    const bool filterEdge = filterButton && !s_lastFilter;
    const bool closeEdge = close && !s_lastClose;
    s_lastUp = up;
    s_lastDown = down;
    s_lastPageUp = pageUp;
    s_lastPageDown = pageDown;
    s_lastApply = apply;
    s_lastFavorite = favorite;
    s_lastFilter = filterButton;
    s_lastClose = close;

    if (s_ticksSinceStatus < 1000)
        ++s_ticksSinceStatus;

    if (closeEdge)
    {
        s_open = false;
        s_waitRelease = true;
        CTimer::m_UserPause = s_pausedBefore;
        ClearGameInput(pad);
        return;
    }
    if (filterEdge)
        SwitchFilter();
    if (upEdge)
    {
        MoveSelection(-1);
        s_repeatUp = 0;
    }
    else if (up)
    {
        if (s_repeatUp >= REPEAT_DELAY && (s_repeatUp - REPEAT_DELAY) % REPEAT_EVERY == 0)
            MoveSelection(-1);
        ++s_repeatUp;
    }
    if (downEdge)
    {
        MoveSelection(1);
        s_repeatDown = 0;
    }
    else if (down)
    {
        if (s_repeatDown >= REPEAT_DELAY && (s_repeatDown - REPEAT_DELAY) % REPEAT_EVERY == 0)
            MoveSelection(1);
        ++s_repeatDown;
    }
    if (!up)
        s_repeatUp = 0;
    if (!down)
        s_repeatDown = 0;
    if (pageUpEdge)
    {
        if (s_viewCount > 0)
        {
            MoveSelection(-ROWS);
        }
    }
    if (pageDownEdge)
    {
        if (s_viewCount > 0)
        {
            MoveSelection(ROWS);
        }
    }
    if (favoriteEdge)
        ToggleFavorite();
    if (applyEdge)
        ApplySelected();

    // the game reads nothing this frame
    ClearGameInput(pad);
}

namespace {
// Clean bitmap font for the menu (Roboto Medium atlas): the game's own PS2 fonts are too hard to read at
// menu sizes. Glyphs are drawn through CSprite2d's vertex buffer and flushed once at the end of the frame.
RwTexture *s_fontTexture;
bool s_fontTried;
float s_fontPx = 14.0f;
float s_fontScale = 1.0f;

void EnsureFontTexture()
{
    if (s_fontTried)
        return;
    s_fontTried = true;
    RwRaster *raster = RwRasterCreate(CHEATS_FONT_ATLAS_W, CHEATS_FONT_ATLAS_H, 32,
                                      rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
    if (!raster)
        return;
    RwUInt8 *pixels = RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
    if (!pixels)
    {
        RwRasterDestroy(raster);
        return;
    }
    const int stride = RwRasterGetStride(raster);
    const int total = CHEATS_FONT_ATLAS_W * CHEATS_FONT_ATLAS_H;
    int pos = 0;
    for (unsigned int i = 0; i + 1 < kCheatsFontRLESize && pos < total; i += 2)
    {
        const unsigned int count = kCheatsFontRLE[i];
        const RwUInt8 value = kCheatsFontRLE[i + 1];
        for (unsigned int k = 0; k < count && pos < total; ++k, ++pos)
        {
            const int x = pos % CHEATS_FONT_ATLAS_W;
            const int y = pos / CHEATS_FONT_ATLAS_W;
            RwUInt8 *p = pixels + y * stride + x * 4;
            p[0] = 255;  // B,G,R,A in memory for 8888
            p[1] = 255;
            p[2] = 255;
            p[3] = value;
        }
    }
    RwRasterUnlock(raster);
    s_fontTexture = RwTextureCreate(raster);
    if (!s_fontTexture)
    {
        RwRasterDestroy(raster);
        return;
    }
    RwTextureSetName(s_fontTexture, "cheatsfont");
    RwTextureSetFilterMode(s_fontTexture, rwFILTERLINEAR);
    RwTextureSetAddressing(s_fontTexture, rwTEXTUREADDRESSCLAMP);
}

void FontSetPx(float px)
{
    s_fontPx = px;
    s_fontScale = px / CHEATS_FONT_BASE_PX;
}

float FontHeight()
{
    return (CHEATS_FONT_ASCENT + CHEATS_FONT_DESCENT) * s_fontScale;
}

float TextWidth(const char *ascii)
{
    float w = 0.0f;
    for (const unsigned char *p = (const unsigned char *)ascii; *p; ++p)
    {
        int code = *p;
        if (code < 32 || code > 126)
            code = '?';
        w += kCheatsFontGlyphs[code - 32].advance * s_fontScale;
    }
    return w;
}

void BindFontState()
{
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(s_fontTexture));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSCLAMP);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
}

void AddGlyphs(float x, float yTop, const char *ascii, const CRGBA &col)
{
    if (!s_fontTexture)
        return;
    BindFontState();
    const float scale = s_fontScale;
    const float baseline = yTop + CHEATS_FONT_ASCENT * scale;
    float pen = x;
    for (const unsigned char *p = (const unsigned char *)ascii; *p; ++p)
    {
        int code = *p;
        if (code < 32 || code > 126)
            code = '?';
        const CheatsFontGlyph &g = kCheatsFontGlyphs[code - 32];
        if (g.w > 0 && g.h > 0)
        {
            const float gx = pen + g.bearingX * scale;
            const float gy = baseline - g.bearingY * scale;
            const float gw = g.w * scale;
            const float gh = g.h * scale;
            const float u0 = g.x / (float)CHEATS_FONT_ATLAS_W;
            const float v0 = g.y / (float)CHEATS_FONT_ATLAS_H;
            const float u1 = (g.x + g.w) / (float)CHEATS_FONT_ATLAS_W;
            const float v1 = (g.y + g.h) / (float)CHEATS_FONT_ATLAS_H;
            CSprite2d::AddToBuffer(CRect(gx, gy, gx + gw, gy + gh), col, u0, v0, u1, v0, u0, v1, u1, v1);
        }
        pen += g.advance * scale;
    }
}

void FlushFont()
{
    if (!s_fontTexture)
        return;
    BindFontState();
    CSprite2d::RenderVertexBuffer();
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSWRAP);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)NULL);
}

void DrawTextLeft(float x, float y, const char *ascii, const CRGBA &col, bool shadow = false)
{
    EnsureFontTexture();
    if (shadow)
    {
        float off = s_fontPx * 0.07f;
        if (off < 1.0f)
            off = 1.0f;
        AddGlyphs(x + off, y + off, ascii, CRGBA(0, 0, 0, (RwUInt8)(col.alpha * 0.75f)));
    }
    AddGlyphs(x, y, ascii, col);
}

void DrawTextCentered(float cx, float y, const char *ascii, const CRGBA &col, bool shadow = false)
{
    DrawTextLeft(cx - TextWidth(ascii) * 0.5f, y, ascii, col, shadow);
}

void DrawTextRight(float right, float y, const char *ascii, const CRGBA &col, bool shadow = false)
{
    DrawTextLeft(right - TextWidth(ascii), y, ascii, col, shadow);
}

void DrawDiamond(float cx, float cy, float r, const CRGBA &col)
{
    CSprite2d::Draw2DPolygon(cx, cy - r, cx + r, cy, cx, cy + r, cx - r, cy, col);
}

// small button badge and its label; returns the x after it
float DrawControlHint(float x, float y, float px, float boxH, const char *key, const char *label)
{
    FontSetPx(px);
    const float keyW = TextWidth(key) + 12.0f;
    CSprite2d::DrawRect(CRect(x, y, x + keyW, y + boxH), CRGBA(78, 84, 112, 255));
    CSprite2d::DrawRect(CRect(x + 1.0f, y + 1.0f, x + keyW - 1.0f, y + boxH - 1.0f), CRGBA(26, 31, 50, 255));
    const float ty = y + (boxH - FontHeight()) * 0.5f;
    DrawTextLeft(x + 6.0f, ty, key, CRGBA(255, 214, 120, 255));
    const float labelX = x + keyW + 7.0f;
    DrawTextLeft(labelX, ty, label, CRGBA(176, 184, 204, 255));
    return labelX + TextWidth(label) + 14.0f;
}
}  // namespace

extern "C" void PortCheatsMenuRender()
{
    if (!s_open)
        return;

    EnsureFontTexture();

    const float sw = (float)RsGlobal.screenWidth;
    const float sh = (float)RsGlobal.screenHeight;
    // The layout is in 640 x 448 units scaled to the screen, as the game's own menus are.
    const float sx = sw / 640.0f;
    const float sy = sh / 448.0f;
#define CX(v) ((v) * sx)
#define CY(v) ((v) * sy)

    BuildView();
    ScrollToSelected();

    const float panelW = 560.0f;
    const float rowH = 24.0f;
    const float headerH = 46.0f;
    const float footerH = 66.0f;
    const float listH = ROWS * rowH;
    const float panelH = headerH + listH + footerH;
    const float x0 = (640.0f - panelW) * 0.5f;
    const float y0 = (448.0f - panelH) * 0.5f;
    const float x1 = x0 + panelW;
    const float y1 = y0 + panelH;
    const float listY = y0 + headerH;
    const float footerY = listY + listH;
    const float rowX0 = x0 + 10.0f;
    const float rowX1 = x1 - 16.0f;
    const float textX = rowX0 + 25.0f;
    const float markerX = rowX0 + 12.0f;
    const float pillW = 50.0f;
    const float pillX1 = rowX1 - 10.0f;
    const float pillX0 = pillX1 - pillW;
    const float catRight = pillX0 - 10.0f;

    int favs = 0, active = 0;
    for (int i = 0; i < NUM_CHEATS; ++i)
    {
        const CheatEntry &c = s_cheats[i];
        if (s_favorites[c.index])
            ++favs;
        if (c.toggle && CCheat::IsCheatActive(c.index))
            ++active;
    }

    // The two tabs' labels and widths
    char allLabel[32], favLabel[32];
    snprintf(allLabel, sizeof(allLabel), "ALL %d", NUM_CHEATS);
    snprintf(favLabel, sizeof(favLabel), "FAVORITES %d", favs);
    FontSetPx(11.0f * sy);
    const float tabAllW = TextWidth(allLabel) + 24.0f;
    const float tabFavW = TextWidth(favLabel) + 24.0f;
    const float tabFavX1 = CX(x1 - 16.0f);
    const float tabFavX0 = tabFavX1 - tabFavW;
    const float tabAllX1 = tabFavX0 - CX(3.0f);
    const float tabAllX0 = tabAllX1 - tabAllW;
    const float tabY0 = CY(y0 + 10.0f), tabH = CY(24.0f);

    // dim the game, drop shadow, panel with a soft vertical gradient and amber edge
    CSprite2d::DrawRect(CRect(0.0f, 0.0f, sw, sh), CRGBA(0, 0, 0, 156));
    CSprite2d::DrawRect(CRect(CX(x0 + 4.0f), CY(y0 + 6.0f), CX(x1 + 4.0f), CY(y1 + 6.0f)), CRGBA(0, 0, 0, 96));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y0), CX(x1), CY(y1)), CRGBA(19, 23, 38, 250), CRGBA(19, 23, 38, 250),
                        CRGBA(8, 11, 21, 252), CRGBA(8, 11, 21, 252));
    // header band
    CSprite2d::DrawRect(CRect(CX(x0 + 1.5f), CY(y0 + 1.5f), CX(x1 - 1.5f), CY(y0 + headerH)),
                        CRGBA(28, 33, 55, 252), CRGBA(28, 33, 55, 252), CRGBA(17, 21, 36, 252),
                        CRGBA(17, 21, 36, 252));
    CSprite2d::DrawRect(CRect(CX(x0 + 14.0f), CY(y0 + headerH), CX(x1 - 14.0f), CY(y0 + headerH + 1.0f)),
                        CRGBA(224, 164, 48, 72));
    // amber border
    CSprite2d::DrawRect(CRect(CX(x0), CY(y0), CX(x1), CY(y0 + 1.5f)), CRGBA(255, 210, 112, 255));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y1 - 1.5f), CX(x1), CY(y1)), CRGBA(208, 146, 36, 255));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y0), CX(x0 + 1.5f), CY(y1)), CRGBA(224, 164, 48, 255));
    CSprite2d::DrawRect(CRect(CX(x1 - 1.5f), CY(y0), CX(x1), CY(y1)), CRGBA(224, 164, 48, 255));

    // title with a small amber bar on its left
    CSprite2d::DrawRect(CRect(CX(x0 + 14.0f), CY(y0 + 12.0f), CX(x0 + 17.5f), CY(y0 + 33.0f)), CRGBA(224, 164, 48, 255));
    FontSetPx(23.0f * sy);
    DrawTextLeft(CX(x0 + 25.0f), CY(y0 + 6.0f), s_filter == LIST_ALL ? "CHEATS" : "FAVORITES",
                 CRGBA(255, 224, 150, 255), true);

    // subtitle: position in the list and active toggles
    {
        char info[80];
        if (s_filter == LIST_ALL)
            snprintf(info, sizeof(info), "%d / %d  -  %d active", s_viewCount > 0 ? s_selected + 1 : 0, s_viewCount,
                     active);
        else
            snprintf(info, sizeof(info), "%d / %d favorites  -  %d active", s_viewCount > 0 ? s_selected + 1 : 0,
                     s_viewCount, active);
        FontSetPx(10.5f * sy);
        DrawTextLeft(CX(x0 + 25.0f), CY(y0 + 29.0f), info, CRGBA(164, 174, 198, 255));
    }

    // tabs: inactive dark, active amber
    {
        FontSetPx(11.0f * sy);
        const float ty = tabY0 + (tabH - FontHeight()) * 0.5f;
        const float boxes[2][2] = {{tabAllX0, tabAllX1}, {tabFavX0, tabFavX1}};
        const char *labels[2] = {allLabel, favLabel};
        for (int t = 0; t < 2; ++t)
        {
            const bool on = (t == 0) == (s_filter == LIST_ALL);
            const float bx0 = boxes[t][0], bx1 = boxes[t][1];
            if (on)
            {
                CSprite2d::DrawRect(CRect(bx0, tabY0, bx1, tabY0 + tabH), CRGBA(242, 186, 70, 255),
                                    CRGBA(242, 186, 70, 255), CRGBA(202, 140, 30, 255), CRGBA(202, 140, 30, 255));
                CSprite2d::DrawRect(CRect(bx0, tabY0, bx1, tabY0 + 1.5f), CRGBA(255, 226, 150, 255));
                DrawTextCentered((bx0 + bx1) * 0.5f, ty, labels[t], CRGBA(24, 16, 4, 255));
            }
            else
            {
                CSprite2d::DrawRect(CRect(bx0, tabY0, bx1, tabY0 + tabH), CRGBA(66, 74, 102, 255));
                CSprite2d::DrawRect(CRect(bx0 + 1.0f, tabY0 + 1.0f, bx1 - 1.0f, tabY0 + tabH - 1.0f),
                                    CRGBA(23, 28, 47, 255), CRGBA(23, 28, 47, 255), CRGBA(15, 19, 33, 255),
                                    CRGBA(15, 19, 33, 255));
                DrawTextCentered((bx0 + bx1) * 0.5f, ty, labels[t], CRGBA(178, 186, 208, 255));
            }
        }
    }

    // rows (or the empty Favorites card)
    if (s_viewCount == 0)
    {
        const float cardX0 = x0 + 70.0f, cardX1 = x1 - 70.0f;
        const float cardY0 = listY + 42.0f, cardY1 = footerY - 40.0f;
        CSprite2d::DrawRect(CRect(CX(cardX0 + 3.0f), CY(cardY0 + 4.0f), CX(cardX1 + 3.0f), CY(cardY1 + 4.0f)),
                            CRGBA(0, 0, 0, 70));
        CSprite2d::DrawRect(CRect(CX(cardX0), CY(cardY0), CX(cardX1), CY(cardY1)), CRGBA(58, 64, 90, 255));
        CSprite2d::DrawRect(CRect(CX(cardX0 + 1.0f), CY(cardY0 + 1.0f), CX(cardX1 - 1.0f), CY(cardY1 - 1.0f)),
                            CRGBA(20, 25, 42, 240), CRGBA(20, 25, 42, 240), CRGBA(13, 17, 30, 245),
                            CRGBA(13, 17, 30, 245));
        const float centreX = CX((cardX0 + cardX1) * 0.5f);
        DrawDiamond(centreX, CY(cardY0 + 27.0f), CX(6.0f), CRGBA(224, 164, 48, 255));
        DrawDiamond(centreX, CY(cardY0 + 27.0f), CX(2.5f), CRGBA(26, 21, 10, 255));
        FontSetPx(17.0f * sy);
        DrawTextCentered(centreX, CY(cardY0 + 45.0f), "NO FAVORITES YET", CRGBA(255, 214, 120, 255));
        FontSetPx(11.0f * sy);
        DrawTextCentered(centreX, CY(cardY0 + 82.0f), "Highlight a cheat in the full list and press",
                         CRGBA(202, 210, 226, 255));
        DrawTextCentered(centreX, CY(cardY0 + 102.0f), "TRIANGLE (or F) to add it here.",
                         CRGBA(202, 210, 226, 255));
        FontSetPx(9.5f * sy);
        DrawTextCentered(centreX, CY(cardY0 + 134.0f), "L2/R2 or LEFT/RIGHT switches to All cheats.",
                         CRGBA(140, 150, 174, 255));
    }
    else
    {
        for (int row = 0; row < ROWS; ++row)
        {
            const int at = s_top + row;
            if (at >= s_viewCount)
                break;
            const CheatEntry &c = s_cheats[s_view[at]];
            const float rowTop = listY + row * rowH;
            const bool sel = at == s_selected;
            const float rowMid = rowTop + rowH * 0.5f;

            if (sel)
            {
                CSprite2d::DrawRect(CRect(CX(rowX0 + 2.0f), CY(rowTop + 1.0f), CX(rowX1 - 2.0f), CY(rowTop + rowH - 1.0f)),
                                    CRGBA(246, 192, 78, 255), CRGBA(226, 168, 52, 255), CRGBA(206, 144, 34, 255),
                                    CRGBA(188, 128, 28, 255));
                CSprite2d::DrawRect(CRect(CX(rowX0 + 2.0f), CY(rowTop + 1.0f), CX(rowX0 + 5.5f), CY(rowTop + rowH - 1.0f)),
                                    CRGBA(255, 236, 176, 255));
            }
            else if (row & 1)
            {
                CSprite2d::DrawRect(CRect(CX(rowX0 + 2.0f), CY(rowTop), CX(rowX1 - 2.0f), CY(rowTop + rowH - 1.0f)),
                                    CRGBA(255, 255, 255, 9));
            }

            if (s_favorites[c.index])
                DrawDiamond(CX(markerX), CY(rowMid), CX(4.2f),
                            sel ? CRGBA(44, 28, 8, 255) : CRGBA(255, 204, 64, 255));

            // name
            FontSetPx(14.5f * sy);
            {
                const float ty = CY(rowTop) + (CY(rowH) - FontHeight()) * 0.5f;
                DrawTextLeft(CX(textX), ty, c.name, sel ? CRGBA(24, 16, 4, 255) : CRGBA(236, 238, 245, 255), !sel);
            }

            // category tag, right aligned in its column
            FontSetPx(9.5f * sy);
            {
                const float ty = CY(rowTop) + (CY(rowH) - FontHeight()) * 0.5f;
                DrawTextRight(CX(catRight), ty, s_catNames[c.cat],
                              sel ? CRGBA(96, 64, 18, 255) : CRGBA(120, 130, 156, 255));
            }

            // toggle state pill
            if (c.toggle)
            {
                const bool on = CCheat::IsCheatActive(c.index);
                const float py0 = CY(rowTop + 4.5f), py1 = CY(rowTop + rowH - 4.5f);
                const float px0 = CX(pillX0), px1 = CX(pillX1);
                CRGBA fill, edge, txt;
                if (sel)
                {
                    fill = on ? CRGBA(20, 78, 48, 255) : CRGBA(104, 46, 36, 255);
                    edge = on ? CRGBA(132, 226, 166, 255) : CRGBA(255, 184, 168, 255);
                    txt = on ? CRGBA(220, 255, 232, 255) : CRGBA(255, 224, 214, 255);
                }
                else
                {
                    fill = on ? CRGBA(30, 112, 68, 255) : CRGBA(40, 45, 64, 255);
                    edge = on ? CRGBA(84, 200, 132, 255) : CRGBA(84, 92, 120, 255);
                    txt = on ? CRGBA(222, 255, 232, 255) : CRGBA(184, 190, 212, 255);
                }
                CSprite2d::DrawRect(CRect(px0, py0, px1, py1), edge);
                CSprite2d::DrawRect(CRect(px0 + 1.0f, py0 + 1.0f, px1 - 1.0f, py1 - 1.0f), fill);
                FontSetPx(10.0f * sy);
                const float ty = py0 + (py1 - py0 - FontHeight()) * 0.5f;
                DrawTextCentered((px0 + px1) * 0.5f, ty, on ? "ON" : "OFF", txt);
            }
        }
    }

    // scroll bar
    if (s_viewCount > ROWS)
    {
        const float trackX0 = x1 - 12.0f, trackX1 = x1 - 8.0f;
        const float trackY0 = listY + 6.0f, trackY1 = footerY - 6.0f;
        const float trackH = trackY1 - trackY0;
        float thumbH = trackH * ROWS / s_viewCount;
        if (thumbH < 20.0f)
            thumbH = 20.0f;
        const int maxTop = s_viewCount - ROWS;
        const float t = maxTop > 0 ? (float)s_top / (float)maxTop : 0.0f;
        const float thumbY = trackY0 + (trackH - thumbH) * t;
        CSprite2d::DrawRect(CRect(CX(trackX0), CY(trackY0), CX(trackX1), CY(trackY1)), CRGBA(36, 41, 62, 255));
        CSprite2d::DrawRect(CRect(CX(trackX0), CY(thumbY), CX(trackX1), CY(thumbY + thumbH)), CRGBA(242, 186, 70, 255),
                            CRGBA(242, 186, 70, 255), CRGBA(202, 140, 30, 255), CRGBA(202, 140, 30, 255));
    }

    // footer separator and context / result strip
    CSprite2d::DrawRect(CRect(CX(x0 + 14.0f), CY(footerY), CX(x1 - 14.0f), CY(footerY + 0.9f)),
                        CRGBA(224, 164, 48, 76));
    const float dY0 = CY(footerY + 4.0f), dY1 = CY(footerY + 27.0f);
    const bool showStatus = s_status[0] != '\0' && s_ticksSinceStatus < 120;
    if (showStatus)
    {
        float fade = 1.0f;
        if (s_ticksSinceStatus > 90)
            fade = (120 - s_ticksSinceStatus) / 30.0f;
        if (fade < 0.0f)
            fade = 0.0f;
        const int a = (int)(255.0f * fade);
        CRGBA bg, accent, txt;
        if (s_statusKind == 1)
        {
            bg = CRGBA(34, 110, 68, (int)(120 * fade));
            accent = CRGBA(110, 235, 150, a);
            txt = CRGBA(214, 255, 226, a);
        }
        else if (s_statusKind == 2)
        {
            bg = CRGBA(112, 80, 18, (int)(120 * fade));
            accent = CRGBA(255, 204, 64, a);
            txt = CRGBA(255, 232, 164, a);
        }
        else
        {
            bg = CRGBA(74, 80, 102, (int)(100 * fade));
            accent = CRGBA(206, 214, 234, a);
            txt = CRGBA(232, 236, 246, a);
        }
        CSprite2d::DrawRect(CRect(CX(x0 + 10.0f), dY0, CX(x1 - 16.0f), dY1), bg);
        CSprite2d::DrawRect(CRect(CX(x0 + 10.0f), dY0, CX(x0 + 13.5f), dY1), accent);
        FontSetPx(12.0f * sy);
        const float ty = dY0 + (dY1 - dY0 - FontHeight()) * 0.5f;
        DrawTextLeft(CX(x0 + 22.0f), ty, s_status, txt);
    }
    else if (s_viewCount > 0)
    {
        const CheatEntry &c = s_cheats[s_view[s_selected]];
        FontSetPx(11.0f * sy);
        const float ty = dY0 + (dY1 - dY0 - FontHeight()) * 0.5f;
        const float tx = CX(x0 + 18.0f);
        DrawTextLeft(tx, ty, s_catNames[c.cat], CRGBA(236, 182, 70, 255));
        float x = tx + TextWidth(s_catNames[c.cat]) + 10.0f;
        DrawTextLeft(x, ty, "|", CRGBA(88, 96, 120, 255));
        x += TextWidth("|") + 10.0f;
        DrawTextLeft(x, ty, c.toggle ? "Toggle cheat: CROSS turns it ON or OFF" : "Action cheat: CROSS applies it now",
                     CRGBA(180, 188, 210, 255));
    }
    else
    {
        FontSetPx(11.0f * sy);
        const float ty = dY0 + (dY1 - dY0 - FontHeight()) * 0.5f;
        DrawTextLeft(CX(x0 + 18.0f), ty, "Press L2/R2 or LEFT/RIGHT to switch back to all cheats",
                     CRGBA(180, 188, 210, 255));
    }

    // control hints: two compact rows of badges
    {
        const float hh = CY(13.0f);
        const float hpx = 9.5f * sy;
        float hx;
        float hy = CY(footerY + 33.0f);
        hx = CX(x0 + 16.0f);
        hx = DrawControlHint(hx, hy, hpx, hh, "D-PAD", "Move");
        hx = DrawControlHint(hx, hy, hpx, hh, "L1/R1", "Page");
        hx = DrawControlHint(hx, hy, hpx, hh, "CROSS", "Use");
        DrawControlHint(hx, hy, hpx, hh, "TRIANGLE", "Favorite");
        hy = CY(footerY + 48.0f);
        hx = CX(x0 + 16.0f);
        hx = DrawControlHint(hx, hy, hpx, hh, "L2/R2", "Switch list");
        hx = DrawControlHint(hx, hy, hpx, hh, "CIRCLE", "Close");
        DrawControlHint(hx, hy, hpx, hh, "F10", "Open / Close");
    }

    FlushFont();

#undef CX
#undef CY
}
