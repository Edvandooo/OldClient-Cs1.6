#include "hud.h"
#include "cl_util.h"
#include "customclient.h"
#include "ui/vgui1/cs_vgui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

cvar_t* cc_hud_scale = NULL;
cvar_t* cc_hud_opacity = NULL;
cvar_t* cc_viewmodel_x = NULL;
cvar_t* cc_viewmodel_y = NULL;
cvar_t* cc_viewmodel_z = NULL;
cvar_t* cc_viewmodel_sway = NULL;
cvar_t* cc_crosshair_alpha = NULL;
cvar_t* cc_crosshair_dot_size = NULL;
cvar_t* cc_crosshair_outline = NULL;
cvar_t* cc_crosshair_outline_thickness = NULL;

namespace
{
enum
{
    CC_MENU_ROOT = 101,
    CC_MENU_HUD = 102,
    CC_MENU_CROSSHAIR = 103,
    CC_MENU_VIEWMODEL = 104,
    CC_MENU_RADAR = 105,
    CC_MENU_SCOREBOARD = 106,
    CC_MENU_AUDIO = 107,
    CC_MENU_VIDEO = 108,
    CC_MENU_CONTROLS = 109,
    CC_MENU_ADVANCED = 110,
    CC_MENU_PROFILES = 111
};

struct DefaultValue { const char* name; const char* value; };

static const DefaultValue g_defaults[] =
{
    {"cc_hud_scale", "1.0"}, {"cc_hud_opacity", "1.0"},
    {"cc_viewmodel_x", "0"}, {"cc_viewmodel_y", "0"}, {"cc_viewmodel_z", "0"}, {"cc_viewmodel_sway", "1"},
    {"cc_crosshair_alpha", "1.0"}, {"cc_crosshair_dot_size", "0"},
    {"cc_crosshair_outline", "0"}, {"cc_crosshair_outline_thickness", "1"},
    {"xhair_enable", "0"}, {"xhair_gap", "0"}, {"xhair_size", "4"}, {"xhair_thick", "0"},
    {"xhair_pad", "0"}, {"xhair_dot", "0"}, {"xhair_t", "0"}, {"xhair_dynamic_scale", "0"},
    {"xhair_gap_useweaponvalue", "0"}, {"xhair_dynamic_move", "1"},
    {"xhair_color", "0 255 0 255"}, {"xhair_additive", "0"},
    {"cl_recoil_crosshair_scale", "0"}, {"cl_hud_modern", "0"},
    {"cl_radar_overview", "-1"}, {"cl_radar_style", "-1"}, {"cl_radar_alpha", "180"},
    {"cl_radar_scale", "32"}, {"cl_radar_show_location", "1"},
    {"cl_scoreboard_avatars", "-1"}, {"scoreboard_showhealth", "1"}, {"scoreboard_showmoney", "1"},
    {"cl_bob", "0.01"}, {"cl_bobcycle", "0.8"}, {"cl_bobup", "0.5"}, {"cl_weaponlag", "0"},
    {"volume", "0.8"}, {"voice_enable", "1"}, {"sensitivity", "3"}, {"m_filter", "0"}
};

static const char* g_profileCvars[] =
{
    "cc_hud_scale", "cc_hud_opacity", "cl_hud_modern", "cl_radar_overview", "cl_radar_style",
    "cl_team_roster", "cl_spectator_hud_modern", "cl_scoreboard_avatars", "cl_killfeed_modern", "cl_voice_modern",
    "hud_color", "hud_textmode", "hud_colored", "cl_hud_font",
    "xhair_enable", "xhair_gap", "xhair_size", "xhair_thick", "xhair_pad", "xhair_dot", "xhair_t",
    "xhair_dynamic_scale", "xhair_gap_useweaponvalue", "xhair_dynamic_move", "xhair_color", "xhair_additive",
    "cc_crosshair_alpha", "cc_crosshair_dot_size", "cc_crosshair_outline", "cc_crosshair_outline_thickness",
    "cl_recoil_crosshair_scale", "cl_crosshair_color", "cl_crosshair_translucent", "cl_crosshair_size", "cl_dynamiccrosshair",
    "cc_viewmodel_x", "cc_viewmodel_y", "cc_viewmodel_z", "cc_viewmodel_sway", "cl_bob", "cl_bobcycle", "cl_bobup",
    "cl_weaponlag", "cl_quakeguns", "cl_righthand",
    "cl_radartype", "cl_radar_alpha", "cl_radar_scale", "cl_radar_show_location",
    "scoreboard_showhealth", "scoreboard_showmoney", "cl_showpacketloss",
    "volume", "MP3Volume", "voice_enable", "voice_scale",
    "brightness", "gamma", "fps_max", "default_fov",
    "sensitivity", "m_filter", "m_pitch", "m_yaw"
};

bool g_initialized = false;

float Clamp(float value, float lo, float hi)
{
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

void Set(const char* name, const char* value)
{
    if (name && value && gEngfuncs.Cvar_Set)
        gEngfuncs.Cvar_Set((char*)name, (char*)value);
}

void SetValue(const char* name, float value)
{
    if (name && gEngfuncs.Cvar_SetValue)
        gEngfuncs.Cvar_SetValue((char*)name, value);
}

void PrintUsage(const char* text)
{
    if (gEngfuncs.Con_Printf)
        gEngfuncs.Con_Printf("[CustomClient] %s\n", text);
}

void ShowMenu(int id)
{
    if (!CS16VGUI_ShowMenu(id))
        PrintUsage("VGUI menu unavailable. Use cc_help for console commands.");
}

void MenuRoot_f() { ShowMenu(CC_MENU_ROOT); }
void MenuHud_f() { ShowMenu(CC_MENU_HUD); }
void MenuCrosshair_f() { ShowMenu(CC_MENU_CROSSHAIR); }
void MenuViewmodel_f() { ShowMenu(CC_MENU_VIEWMODEL); }
void MenuRadar_f() { ShowMenu(CC_MENU_RADAR); }
void MenuScoreboard_f() { ShowMenu(CC_MENU_SCOREBOARD); }
void MenuAudio_f() { ShowMenu(CC_MENU_AUDIO); }
void MenuVideo_f() { ShowMenu(CC_MENU_VIDEO); }
void MenuControls_f() { ShowMenu(CC_MENU_CONTROLS); }
void MenuAdvanced_f() { ShowMenu(CC_MENU_ADVANCED); }
void MenuProfiles_f() { ShowMenu(CC_MENU_PROFILES); }

void Help_f()
{
    if (!gEngfuncs.Con_Printf) return;
    gEngfuncs.Con_Printf("\n=== CS 1.6 CUSTOM CLIENT ===\n");
    gEngfuncs.Con_Printf("cc_menu                      open in-game options\n");
    gEngfuncs.Con_Printf("cc_preset <classic|competitive|minimal|modern|low>\n");
    gEngfuncs.Con_Printf("cc_crosshair_preset <default|small|competitive|dot|sharp>\n");
    gEngfuncs.Con_Printf("cc_viewmodel_preset <classic|competitive|low|center|minimal>\n");
    gEngfuncs.Con_Printf("cc_profile_save <name> / cc_profile_load <name> / cc_profile_delete <name>\n");
    gEngfuncs.Con_Printf("cc_crosshair_export / cc_crosshair_import <code>\n");
    gEngfuncs.Con_Printf("cc_step <cvar> <delta> <min> <max> / cc_toggle <cvar>\n\n");
}

bool SafeName(const char* input, char* output, int outputSize)
{
    if (!input || !input[0] || !output || outputSize < 2) return false;
    int out = 0;
    for (int i = 0; input[i] && out < outputSize - 1; ++i)
    {
        const unsigned char c = (unsigned char)input[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-')
            output[out++] = (char)c;
    }
    output[out] = '\0';
    return out > 0;
}

void MakeProfileDirs()
{
    const char* gameDir = gEngfuncs.pfnGetGameDirectory ? gEngfuncs.pfnGetGameDirectory() : NULL;
    if (!gameDir || !gameDir[0]) return;
    char path[1024];
#if defined(_WIN32)
    snprintf(path, sizeof(path), "%s\\customclient", gameDir); _mkdir(path);
    snprintf(path, sizeof(path), "%s\\customclient\\profiles", gameDir); _mkdir(path);
#else
    snprintf(path, sizeof(path), "%s/customclient", gameDir); mkdir(path, 0755);
    snprintf(path, sizeof(path), "%s/customclient/profiles", gameDir); mkdir(path, 0755);
#endif
}

bool BuildProfilePath(const char* rawName, char* output, int outputSize)
{
    char safe[80];
    if (!SafeName(rawName, safe, sizeof(safe))) return false;
    const char* gameDir = gEngfuncs.pfnGetGameDirectory ? gEngfuncs.pfnGetGameDirectory() : NULL;
    if (!gameDir || !gameDir[0]) return false;
#if defined(_WIN32)
    snprintf(output, outputSize, "%s\\customclient\\profiles\\%s.cfg", gameDir, safe);
#else
    snprintf(output, outputSize, "%s/customclient/profiles/%s.cfg", gameDir, safe);
#endif
    return true;
}

void WriteQuoted(FILE* fp, const char* text)
{
    fputc('"', fp);
    if (text)
    {
        for (const char* p = text; *p; ++p)
        {
            if (*p == '"' || *p == '\\') fputc('\\', fp);
            if (*p != '\r' && *p != '\n') fputc(*p, fp);
        }
    }
    fputc('"', fp);
}

void ProfileSave_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_profile_save <name>"); return; }
    MakeProfileDirs();
    char path[1024]; char safe[80];
    if (!SafeName(gEngfuncs.Cmd_Argv(1), safe, sizeof(safe)) || !BuildProfilePath(safe, path, sizeof(path)))
    { PrintUsage("invalid profile name"); return; }
    FILE* fp = fopen(path, "wb");
    if (!fp) { PrintUsage("could not create profile file"); return; }
    fprintf(fp, "// CS16 Custom Client profile: %s\n", safe);
    for (int i = 0; i < (int)(sizeof(g_profileCvars) / sizeof(g_profileCvars[0])); ++i)
    {
        cvar_t* cvar = gEngfuncs.pfnGetCvarPointer ? gEngfuncs.pfnGetCvarPointer((char*)g_profileCvars[i]) : NULL;
        if (!cvar || !cvar->string) continue;
        fprintf(fp, "%s ", g_profileCvars[i]); WriteQuoted(fp, cvar->string); fputc('\n', fp);
    }
    fclose(fp);
    if (gEngfuncs.Con_Printf) gEngfuncs.Con_Printf("[CustomClient] profile saved: %s\n", safe);
}

void ProfileLoad_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_profile_load <name>"); return; }
    char safe[80]; if (!SafeName(gEngfuncs.Cmd_Argv(1), safe, sizeof(safe))) { PrintUsage("invalid profile name"); return; }
    char command[180]; snprintf(command, sizeof(command), "exec customclient/profiles/%s.cfg\n", safe);
    if (gEngfuncs.pfnClientCmd) gEngfuncs.pfnClientCmd(command);
}

void ProfileDelete_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_profile_delete <name>"); return; }
    char path[1024]; if (!BuildProfilePath(gEngfuncs.Cmd_Argv(1), path, sizeof(path))) { PrintUsage("invalid profile name"); return; }
    if (remove(path) == 0) PrintUsage("profile deleted"); else PrintUsage("profile not found / could not delete");
}

void Step_f()
{
    if (gEngfuncs.Cmd_Argc() < 5) { PrintUsage("usage: cc_step <cvar> <delta> <min> <max>"); return; }
    const char* name = gEngfuncs.Cmd_Argv(1);
    cvar_t* cvar = gEngfuncs.pfnGetCvarPointer ? gEngfuncs.pfnGetCvarPointer((char*)name) : NULL;
    if (!cvar) { PrintUsage("unknown cvar"); return; }
    float value = cvar->value + (float)atof(gEngfuncs.Cmd_Argv(2));
    const float lo = (float)atof(gEngfuncs.Cmd_Argv(3));
    const float hi = (float)atof(gEngfuncs.Cmd_Argv(4));
    SetValue(name, Clamp(value, lo, hi));
}

void Toggle_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_toggle <cvar>"); return; }
    const char* name = gEngfuncs.Cmd_Argv(1);
    cvar_t* cvar = gEngfuncs.pfnGetCvarPointer ? gEngfuncs.pfnGetCvarPointer((char*)name) : NULL;
    if (!cvar) { PrintUsage("unknown cvar"); return; }
    SetValue(name, cvar->value <= 0.0f ? 1.0f : 0.0f);
}


void CrosshairColorNext_f()
{
    const char* current = CVAR_GET_STRING("xhair_color");
    if (!current || !current[0] || !strncmp(current, "0 255 0", 7)) Set("xhair_color", "0 200 255 255");
    else if (!strncmp(current, "0 200 255", 9)) Set("xhair_color", "255 255 255 255");
    else if (!strncmp(current, "255 255 255", 11)) Set("xhair_color", "255 64 64 255");
    else if (!strncmp(current, "255 64 64", 9)) Set("xhair_color", "255 200 0 255");
    else Set("xhair_color", "0 255 0 255");
}

void CrosshairAlphaCycle_f()
{
    const float value = cc_crosshair_alpha ? cc_crosshair_alpha->value : 1.0f;
    if (value > 0.8f) SetValue("cc_crosshair_alpha", 0.65f);
    else if (value > 0.45f) SetValue("cc_crosshair_alpha", 0.35f);
    else SetValue("cc_crosshair_alpha", 1.0f);
}

void CrosshairPreset(const char* preset)
{
    SetValue("xhair_enable", 1); SetValue("xhair_gap_useweaponvalue", 0); SetValue("xhair_additive", 0);
    Set("xhair_color", "0 255 0 255"); SetValue("cc_crosshair_alpha", 1); SetValue("cc_crosshair_outline", 0);
    if (!stricmp(preset, "small")) { SetValue("xhair_size", 3); SetValue("xhair_gap", 0); SetValue("xhair_thick", 1); SetValue("xhair_dot", 0); SetValue("xhair_t", 0); SetValue("xhair_dynamic_scale", 0); }
    else if (!stricmp(preset, "competitive")) { SetValue("xhair_size", 4); SetValue("xhair_gap", -1); SetValue("xhair_thick", 1); SetValue("xhair_dot", 0); SetValue("xhair_t", 0); SetValue("xhair_dynamic_scale", 0); SetValue("cc_crosshair_outline", 1); }
    else if (!stricmp(preset, "dot")) { SetValue("xhair_size", 0); SetValue("xhair_gap", 0); SetValue("xhair_thick", 1); SetValue("xhair_dot", 1); SetValue("cc_crosshair_dot_size", 3); SetValue("xhair_t", 0); SetValue("xhair_dynamic_scale", 0); }
    else if (!stricmp(preset, "sharp")) { SetValue("xhair_size", 6); SetValue("xhair_gap", -2); SetValue("xhair_thick", 1); SetValue("xhair_dot", 0); SetValue("xhair_t", 1); SetValue("xhair_dynamic_scale", 0); }
    else { SetValue("xhair_size", 4); SetValue("xhair_gap", 0); SetValue("xhair_thick", 1); SetValue("xhair_dot", 0); SetValue("cc_crosshair_dot_size", 0); SetValue("xhair_t", 0); SetValue("xhair_dynamic_scale", 0); }
}

void CrosshairPreset_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_crosshair_preset <default|small|competitive|dot|sharp>"); return; }
    CrosshairPreset(gEngfuncs.Cmd_Argv(1));
}

void ViewmodelPreset(const char* preset)
{
    SetValue("cc_viewmodel_sway", 1); SetValue("cl_bob", 0.01f); SetValue("cl_weaponlag", 0);
    if (!stricmp(preset, "competitive")) { SetValue("cc_viewmodel_x", 1.5f); SetValue("cc_viewmodel_y", -1.0f); SetValue("cc_viewmodel_z", -1.5f); SetValue("cl_bob", 0.004f); SetValue("cl_weaponlag", 0.8f); }
    else if (!stricmp(preset, "low")) { SetValue("cc_viewmodel_x", 1.0f); SetValue("cc_viewmodel_y", -2.0f); SetValue("cc_viewmodel_z", -3.0f); }
    else if (!stricmp(preset, "center")) { SetValue("cc_viewmodel_x", 0); SetValue("cc_viewmodel_y", 0); SetValue("cc_viewmodel_z", -1.0f); }
    else if (!stricmp(preset, "minimal")) { SetValue("cc_viewmodel_x", 2.0f); SetValue("cc_viewmodel_y", -4.0f); SetValue("cc_viewmodel_z", -4.0f); SetValue("cc_viewmodel_sway", 0); SetValue("cl_bob", 0); }
    else { SetValue("cc_viewmodel_x", 0); SetValue("cc_viewmodel_y", 0); SetValue("cc_viewmodel_z", 0); }
}

void ViewmodelPreset_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_viewmodel_preset <classic|competitive|low|center|minimal>"); return; }
    ViewmodelPreset(gEngfuncs.Cmd_Argv(1));
}

void ApplyPreset(const char* name)
{
    if (!stricmp(name, "competitive"))
    {
        SetValue("cl_hud_modern", 1); SetValue("cc_hud_scale", 0.9f); CrosshairPreset("competitive"); ViewmodelPreset("competitive");
        SetValue("cl_radar_alpha", 210); SetValue("cl_radar_scale", 36); SetValue("cl_scoreboard_avatars", 0);
    }
    else if (!stricmp(name, "minimal"))
    {
        SetValue("cl_hud_modern", 1); SetValue("cc_hud_scale", 0.82f); CrosshairPreset("small"); ViewmodelPreset("minimal");
        SetValue("cl_team_roster", 0); SetValue("cl_scoreboard_avatars", 0); SetValue("cl_radar_show_location", 0);
    }
    else if (!stricmp(name, "modern"))
    {
        SetValue("cl_hud_modern", 1); SetValue("cc_hud_scale", 1.0f); CrosshairPreset("sharp"); ViewmodelPreset("competitive");
        SetValue("cl_scoreboard_avatars", 1); SetValue("cl_radar_overview", 1); SetValue("cl_radar_style", 1);
    }
    else if (!stricmp(name, "low"))
    {
        SetValue("cl_hud_modern", 0); SetValue("cc_hud_scale", 1.0f); CrosshairPreset("small"); ViewmodelPreset("classic");
        SetValue("cl_scoreboard_avatars", 0); SetValue("cl_radar_overview", 0); SetValue("cl_radar_style", 0); SetValue("cl_weather", 0); SetValue("cl_gunsmoke", 0); SetValue("fastsprites", 2);
    }
    else
    {
        SetValue("cl_hud_modern", 0); SetValue("cc_hud_scale", 1.0f); CrosshairPreset("default"); ViewmodelPreset("classic");
        SetValue("cl_radar_overview", -1); SetValue("cl_radar_style", -1); SetValue("cl_scoreboard_avatars", -1);
    }
}

void Preset_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_preset <classic|competitive|minimal|modern|low>"); return; }
    ApplyPreset(gEngfuncs.Cmd_Argv(1));
}

void Reset_f()
{
    for (int i = 0; i < (int)(sizeof(g_defaults) / sizeof(g_defaults[0])); ++i)
        if (gEngfuncs.pfnGetCvarPointer && gEngfuncs.pfnGetCvarPointer((char*)g_defaults[i].name)) Set(g_defaults[i].name, g_defaults[i].value);
    PrintUsage("custom client settings reset");
}

void CrosshairExport_f()
{
    const char* color = gEngfuncs.pfnGetCvarString ? CVAR_GET_STRING("xhair_color") : "0 255 0 255";
    if (!gEngfuncs.Con_Printf) return;
    gEngfuncs.Con_Printf("CCX1:%.2f,%.2f,%.2f,%.2f,%.0f,%.0f,%.2f,%.0f,%.0f,%.2f,%.0f,%.2f:%s\n",
        CVAR_GET_FLOAT("xhair_size"), CVAR_GET_FLOAT("xhair_gap"), CVAR_GET_FLOAT("xhair_thick"),
        CVAR_GET_FLOAT("xhair_pad"), CVAR_GET_FLOAT("xhair_dot"), CVAR_GET_FLOAT("xhair_t"),
        CVAR_GET_FLOAT("xhair_dynamic_scale"), CVAR_GET_FLOAT("xhair_dynamic_move"), CVAR_GET_FLOAT("xhair_additive"),
        CVAR_GET_FLOAT("cc_crosshair_alpha"), CVAR_GET_FLOAT("cc_crosshair_outline"),
        CVAR_GET_FLOAT("cc_crosshair_outline_thickness"), color ? color : "0 255 0 255");
}

void CrosshairImport_f()
{
    if (gEngfuncs.Cmd_Argc() < 2) { PrintUsage("usage: cc_crosshair_import \"CCX1:...\""); return; }
    const char* code = gEngfuncs.Cmd_Argv(1); if (strncmp(code, "CCX1:", 5)) { PrintUsage("invalid crosshair code"); return; }
    float size,gap,thick,pad,dot,t,dyn,move,add,alpha,outline,outThick; int r,g,b,a;
    if (sscanf(code + 5, "%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f:%d %d %d %d",
        &size,&gap,&thick,&pad,&dot,&t,&dyn,&move,&add,&alpha,&outline,&outThick,&r,&g,&b,&a) != 16)
    { PrintUsage("invalid crosshair code"); return; }
    SetValue("xhair_enable",1); SetValue("xhair_size",size); SetValue("xhair_gap",gap); SetValue("xhair_thick",thick); SetValue("xhair_pad",pad);
    SetValue("xhair_dot",dot); SetValue("xhair_t",t); SetValue("xhair_dynamic_scale",dyn); SetValue("xhair_dynamic_move",move); SetValue("xhair_additive",add);
    SetValue("cc_crosshair_alpha",alpha); SetValue("cc_crosshair_outline",outline); SetValue("cc_crosshair_outline_thickness",outThick);
    char color[64]; snprintf(color,sizeof(color),"%d %d %d %d",r,g,b,a); Set("xhair_color",color); PrintUsage("crosshair imported");
}
}

extern "C" void CS16CC_Init(void)
{
    if (g_initialized) return;
    g_initialized = true;
    cc_hud_scale = CVAR_CREATE("cc_hud_scale", "1.0", FCVAR_ARCHIVE);
    cc_hud_opacity = CVAR_CREATE("cc_hud_opacity", "1.0", FCVAR_ARCHIVE);
    cc_viewmodel_x = CVAR_CREATE("cc_viewmodel_x", "0", FCVAR_ARCHIVE);
    cc_viewmodel_y = CVAR_CREATE("cc_viewmodel_y", "0", FCVAR_ARCHIVE);
    cc_viewmodel_z = CVAR_CREATE("cc_viewmodel_z", "0", FCVAR_ARCHIVE);
    cc_viewmodel_sway = CVAR_CREATE("cc_viewmodel_sway", "1", FCVAR_ARCHIVE);
    cc_crosshair_alpha = CVAR_CREATE("cc_crosshair_alpha", "1.0", FCVAR_ARCHIVE);
    cc_crosshair_dot_size = CVAR_CREATE("cc_crosshair_dot_size", "0", FCVAR_ARCHIVE);
    cc_crosshair_outline = CVAR_CREATE("cc_crosshair_outline", "0", FCVAR_ARCHIVE);
    cc_crosshair_outline_thickness = CVAR_CREATE("cc_crosshair_outline_thickness", "1", FCVAR_ARCHIVE);

    gEngfuncs.pfnAddCommand("cc_menu", MenuRoot_f); gEngfuncs.pfnAddCommand("cc_options", MenuRoot_f);
    gEngfuncs.pfnAddCommand("cc_hud", MenuHud_f); gEngfuncs.pfnAddCommand("cc_crosshair", MenuCrosshair_f);
    gEngfuncs.pfnAddCommand("cc_viewmodel", MenuViewmodel_f); gEngfuncs.pfnAddCommand("cc_radar", MenuRadar_f);
    gEngfuncs.pfnAddCommand("cc_scoreboard", MenuScoreboard_f); gEngfuncs.pfnAddCommand("cc_audio", MenuAudio_f);
    gEngfuncs.pfnAddCommand("cc_video", MenuVideo_f); gEngfuncs.pfnAddCommand("cc_controls", MenuControls_f);
    gEngfuncs.pfnAddCommand("cc_advanced", MenuAdvanced_f); gEngfuncs.pfnAddCommand("cc_profiles", MenuProfiles_f);
    gEngfuncs.pfnAddCommand("cc_help", Help_f); gEngfuncs.pfnAddCommand("cc_reset", Reset_f);
    gEngfuncs.pfnAddCommand("cc_step", Step_f); gEngfuncs.pfnAddCommand("cc_toggle", Toggle_f);
    gEngfuncs.pfnAddCommand("cc_preset", Preset_f); gEngfuncs.pfnAddCommand("cc_crosshair_preset", CrosshairPreset_f);
    gEngfuncs.pfnAddCommand("cc_viewmodel_preset", ViewmodelPreset_f);
    gEngfuncs.pfnAddCommand("cc_profile_save", ProfileSave_f); gEngfuncs.pfnAddCommand("cc_profile_load", ProfileLoad_f);
    gEngfuncs.pfnAddCommand("cc_profile_delete", ProfileDelete_f);
    gEngfuncs.pfnAddCommand("cc_profile_export", ProfileSave_f); gEngfuncs.pfnAddCommand("cc_profile_import", ProfileLoad_f);
    gEngfuncs.pfnAddCommand("cc_crosshair_color_next", CrosshairColorNext_f);
    gEngfuncs.pfnAddCommand("cc_crosshair_alpha_cycle", CrosshairAlphaCycle_f);
    gEngfuncs.pfnAddCommand("cc_crosshair_export", CrosshairExport_f); gEngfuncs.pfnAddCommand("cc_crosshair_import", CrosshairImport_f);

    PrintUsage("personalization layer initialized - type cc_menu");
}

extern "C" void CS16CC_Frame(void)
{
    if (cc_hud_scale)
        gHUD.m_flScale = Clamp(cc_hud_scale->value, 0.65f, 1.5f);
}

extern "C" float CS16CC_HudScale(void)
{
    return cc_hud_scale ? Clamp(cc_hud_scale->value, 0.65f, 1.5f) : 1.0f;
}
