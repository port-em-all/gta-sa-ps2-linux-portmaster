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
#include "Renderer/font.h"
#include "Renderer/sprite2d.h"
#include "skeleton/skeleton.h"

extern "C" void PortCheatsMenuUpdate();
extern "C" void PortCheatsMenuRender();

namespace
{
struct CheatEntry
{
    unsigned char index;
    unsigned char toggle;  // CCheat::m_aCheatFunctions[index] == NULL: ActivateCheat flips its active flag
    const char *name;
};

// One row for each slot of CCheat::m_aCheatFunctions that does something (slot 59, PredatorCheat, is empty).
// The labels are the cheats of the PC/PS2 game in plain words.
static const CheatEntry s_cheats[] = {
    {0, 0, "Weapons: basic (Thug's tools)"},
    {1, 0, "Weapons: professional"},
    {2, 0, "Weapons: heavy (Nutter's tools)"},
    {3, 0, "Full health, armour and money"},
    {4, 0, "Raise wanted level"},
    {5, 0, "Lower wanted level"},
    {6, 0, "Weather: sunny"},
    {7, 0, "Weather: extra sunny"},
    {8, 0, "Weather: cloudy"},
    {9, 0, "Weather: rainy"},
    {10, 0, "Weather: foggy"},
    {11, 1, "Fast weather cycle"},
    {12, 0, "Fast game time"},
    {13, 0, "Slow game time"},
    {14, 0, "Mayhem (everyone armed)"},
    {15, 0, "Everyone attacks player"},
    {16, 1, "Weapons for everyone"},
    {17, 0, "Spawn Rhino (tank)"},
    {18, 0, "Spawn Bloodring Banger"},
    {19, 0, "Spawn Rancher"},
    {20, 0, "Spawn Hotring Racer A"},
    {21, 0, "Spawn Hotring Racer B"},
    {22, 0, "Spawn Romero (hearse)"},
    {23, 0, "Spawn Love Fist limo"},
    {24, 0, "Spawn Trashmaster"},
    {25, 0, "Spawn Golfcart"},
    {26, 0, "Blow up all cars"},
    {27, 1, "Only render wheels"},
    {28, 1, "Strong grip"},
    {29, 0, "Suicide"},
    {30, 1, "Traffic lights: no stopping"},
    {31, 1, "Mad drivers"},
    {32, 0, "Pink cars"},
    {33, 0, "Black cars"},
    {34, 1, "Back to the Future"},
    {35, 1, "Flying fish"},
    {36, 0, "Fat CJ"},
    {37, 0, "Max muscle"},
    {38, 0, "Skinny CJ"},
    {39, 0, "Elvis lives"},
    {40, 0, "Village people"},
    {41, 0, "Beach party"},
    {42, 0, "Gangs only"},
    {43, 0, "Gangland"},
    {44, 0, "Ninja town"},
    {45, 0, "Love Conquers All"},
    {46, 0, "All cars are shit"},
    {47, 0, "All cars are great"},
    {48, 1, "Flying cars"},
    {49, 1, "Super bunny hop"},
    {50, 0, "Spawn Hydra (jump jet)"},
    {51, 0, "Spawn Vortex"},
    {52, 1, "Vehicle of death"},
    {53, 1, "Nitro"},
    {54, 1, "Superpower car (bubble cars)"},
    {55, 1, "Always midnight"},
    {56, 1, "Always dusk"},
    {57, 0, "Weather: storm"},
    {58, 0, "Weather: sandstorm"},
    {60, 1, "High jump"},
    {61, 1, "Bulletproof"},
    {62, 1, "Scuba"},
    {63, 0, "Parachute"},
    {64, 0, "Jetpack"},
    {65, 0, "Never wanted"},
    {66, 0, "Six stars wanted"},
    {67, 1, "Super punch"},
    {68, 1, "Never hungry"},
    {69, 0, "Riot"},
    {70, 0, "Funhouse"},
    {71, 0, "Adrenaline"},
    {72, 1, "Full clip (infinite ammo)"},
    {73, 0, "Drive-by"},
    {74, 1, "Ghost town"},
    {75, 0, "Countryside invasion"},
    {76, 1, "Recruit gang: pistols"},
    {77, 1, "Recruit gang: SMGs"},
    {78, 1, "Recruit gang: rockets"},
    {79, 1, "Max respect"},
    {80, 1, "Max sex appeal"},
    {81, 0, "Max stamina"},
    {82, 0, "Max weapon skill"},
    {83, 0, "Max vehicle skill"},
    {84, 0, "Spawn Hunter (Apache)"},
    {85, 0, "Spawn Quadbike"},
    {86, 0, "Spawn Tanker"},
    {87, 0, "Spawn Dozer"},
    {88, 0, "Spawn Stunt Plane"},
    {89, 0, "Spawn Monster Truck"},
    {90, 1, "Pimp mode"},
    {91, 1, "Taxi nitro"},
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
bool s_favorites[128];
bool s_favoritesLoaded;
bool s_pausedBefore;
int s_ticksSinceStatus;
char s_status[96];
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

void BuildView()
{
    s_viewCount = 0;
    for (int i = 0; i < NUM_CHEATS; ++i)
    {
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
        snprintf(s_status, sizeof(s_status), "%s: %s", c.name, CCheat::IsCheatActive(c.index) ? "ON" : "OFF");
    else
        snprintf(s_status, sizeof(s_status), "Applied: %s", c.name);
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
    const bool favorite = pad->NewState.ButtonTriangle != 0 || CPad::NewKeyState.kAscii['f'] != 0 ||
                          CPad::NewKeyState.kAscii['F'] != 0;
    const bool filterButton = pad->NewState.LeftShoulder2 != 0 || pad->NewState.RightShoulder2 != 0 ||
                              CPad::NewKeyState.kTAB != 0;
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

extern "C" void PortCheatsMenuRender()
{
    if (!s_open)
        return;

    const float sw = (float)RsGlobal.screenWidth;
    const float sh = (float)RsGlobal.screenHeight;
    // The layout is in 640 x 448 units scaled to the screen, as the game's own menus are.
    const float sx = sw / 640.0f;
    const float sy = sh / 448.0f;
#define CX(v) ((v) * sx)
#define CY(v) ((v) * sy)

    BuildView();
    ScrollToSelected();

    const float panelW = 520.0f;
    const float rowH = 24.0f;
    const float headerH = 35.0f;
    const float footerH = 48.0f;
    const float listH = ROWS * rowH;
    const float panelH = headerH + listH + footerH;
    const float x0 = (640.0f - panelW) * 0.5f;
    const float y0 = (448.0f - panelH) * 0.5f;
    const float x1 = x0 + panelW;
    const float y1 = y0 + panelH;
    const float listY = y0 + headerH;

    // dim the game, the panel and its amber border
    CSprite2d::DrawRect(CRect(0.0f, 0.0f, sw, sh), CRGBA(0, 0, 0, 130));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y0), CX(x1), CY(y1)), CRGBA(12, 14, 24, 245));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y0), CX(x1), CY(y0 + 1.5f)), CRGBA(224, 164, 48, 255));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y1 - 1.5f), CX(x1), CY(y1)), CRGBA(224, 164, 48, 255));
    CSprite2d::DrawRect(CRect(CX(x0), CY(y0), CX(x0 + 1.5f), CY(y1)), CRGBA(224, 164, 48, 255));
    CSprite2d::DrawRect(CRect(CX(x1 - 1.5f), CY(y0), CX(x1), CY(y1)), CRGBA(224, 164, 48, 255));

    // selected row
    if (s_viewCount > 0)
    {
        const float selY = listY + (s_selected - s_top) * rowH;
        CSprite2d::DrawRect(CRect(CX(x0 + 7.0f), CY(selY + 1.0f), CX(x1 - 7.0f), CY(selY + rowH - 1.0f)),
                            CRGBA(218, 160, 48, 255));
    }

    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetOrientation(FO_LEFT);
    CFont::SetWrapx(sw);
    CFont::SetRightJustifyWrap(0.0f);
    CFont::SetCentreSize(0.0f);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetDropShadowPosition(1);
    CFont::SetEdge(1);
    CFont::SetJustify(false);

    char ascii[160];
    char gxt[256];

    // title and list position
    CFont::SetScale(CX(0.72f), CY(0.78f));
    CFont::SetColor(CRGBA(255, 214, 120, 255));
    if (s_filter == LIST_ALL)
        snprintf(ascii, sizeof(ascii), "CHEATS  %d / %d", s_viewCount > 0 ? s_selected + 1 : 0, s_viewCount);
    else
        snprintf(ascii, sizeof(ascii), "FAVORITES  %d / %d", s_viewCount > 0 ? s_selected + 1 : 0, s_viewCount);
    AsciiToGxtChar(ascii, gxt);
    CFont::PrintString(CX(x0 + 12.0f), CY(y0 + 5.0f), gxt);

    if (s_filter == LIST_ALL)
    {
        CFont::SetScale(CX(0.42f), CY(0.46f));
        CFont::SetColor(CRGBA(170, 176, 196, 255));
        int favs = 0;
        for (int i = 0; i < NUM_CHEATS; ++i)
            if (s_favorites[s_cheats[i].index])
                ++favs;
        snprintf(ascii, sizeof(ascii), "%d favorite%s", favs, favs == 1 ? "" : "s");
        AsciiToGxtChar(ascii, gxt);
        CFont::PrintString(CX(x1 - 78.0f), CY(y0 + 12.0f), gxt);
    }

    // rows
    CFont::SetScale(CX(0.5f), CY(0.56f));
    if (s_viewCount == 0)
    {
        CFont::SetScale(CX(0.5f), CY(0.56f));
        CFont::SetColor(CRGBA(200, 204, 216, 255));
        AsciiToGxtChar("No favorites yet.", gxt);
        CFont::PrintString(CX(x0 + 22.0f), CY(listY + 34.0f), gxt);
        CFont::SetScale(CX(0.42f), CY(0.47f));
        CFont::SetColor(CRGBA(160, 166, 184, 255));
        AsciiToGxtChar("In the full list, press TRIANGLE (or F) on a cheat to add it here.", gxt);
        CFont::PrintString(CX(x0 + 22.0f), CY(listY + 60.0f), gxt);
    }
    for (int row = 0; row < ROWS; ++row)
    {
        const int at = s_top + row;
        if (at >= s_viewCount)
            break;
        const CheatEntry &c = s_cheats[s_view[at]];
        const float ty = listY + row * rowH + 3.5f;
        const bool sel = at == s_selected;

        // a filled square marks a favorite
        if (s_favorites[c.index])
        {
            const float my = listY + row * rowH;
            CSprite2d::DrawRect(CRect(CX(x0 + 13.0f), CY(my + 8.5f), CX(x0 + 18.0f), CY(my + 13.5f)),
                                sel ? CRGBA(16, 12, 4, 255) : CRGBA(255, 204, 64, 255));
        }

        char state[16] = "";
        if (c.toggle)
            snprintf(state, sizeof(state), "[%s]", CCheat::IsCheatActive(c.index) ? "ON" : "OFF");
        snprintf(ascii, sizeof(ascii), "%s", c.name);
        AsciiToGxtChar(ascii, gxt);
        if (sel)
            CFont::SetColor(CRGBA(16, 12, 4, 255));
        else
            CFont::SetColor(CRGBA(235, 235, 240, 255));
        CFont::SetEdge(sel ? 0 : 1);
        CFont::PrintString(CX(x0 + 22.0f), CY(ty), gxt);
        if (c.toggle)
        {
            if (sel)
                CFont::SetColor(CRGBA(16, 12, 4, 255));
            else if (CCheat::IsCheatActive(c.index))
                CFont::SetColor(CRGBA(120, 240, 130, 255));
            else
                CFont::SetColor(CRGBA(255, 130, 110, 255));
            AsciiToGxtChar(state, gxt);
            CFont::PrintString(CX(x1 - 58.0f), CY(ty), gxt);
        }
    }
    CFont::SetEdge(1);

    // footer: status line (or which list this is) and the buttons
    const float footerY = y0 + headerH + listH;
    if (s_status[0] != '\0' && s_ticksSinceStatus < 90)
    {
        CFont::SetScale(CX(0.4f), CY(0.43f));
        CFont::SetColor(CRGBA(255, 226, 140, 255));
        AsciiToGxtChar(s_status, gxt);
        CFont::PrintString(CX(x0 + 12.0f), CY(footerY + 3.0f), gxt);
    }
    CFont::SetScale(CX(0.34f), CY(0.38f));
    CFont::SetColor(CRGBA(178, 184, 200, 255));
    AsciiToGxtChar("D-PAD/STICK: MOVE    L1/R1: PAGE    CROSS: USE    TRIANGLE: FAVORITE", gxt);
    CFont::PrintString(CX(x0 + 12.0f), CY(footerY + 17.0f), gxt);
    AsciiToGxtChar("L2/R2: ALL / FAVORITES    CIRCLE: CLOSE    (F10 opens the menu)", gxt);
    CFont::PrintString(CX(x0 + 12.0f), CY(footerY + 30.0f), gxt);

    RenderFontBuffer();
    CFont::SetEdge(0);
    CFont::SetDropShadowPosition(0);

#undef CX
#undef CY
}
