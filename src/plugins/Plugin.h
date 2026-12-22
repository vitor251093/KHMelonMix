#include "PluginLogs.h"

#ifndef PLUGIN_H
#define PLUGIN_H

#define PLUGIN_ADDON_KEYS_ARRAY_SIZE_LIMIT 100

#define REPLACEMENT_CUTSCENES_ENABLED true
#define REPLACEMENT_BGM_ENABLED true
#define MOUSE_CURSOR_AS_CAMERA_ENABLED false

#define SHOW_GAME_SCENE false
#define DEBUG_MODE_ENABLED false
#define ERROR_LOG_FILE_ENABLED true

#define getPixel(buffer, x, y, layer) buffer[(256*3 + 1)*(y) + (x) + 256*(layer)]

#define DIALOG_SKIP_START_FRAMES_COUNT 40
#define DIALOG_SKIP_INTERVAL_FRAMES_COUNT 40

#define CUTSCENE_SKIP_START_FRAMES_COUNT 40
#define CUTSCENE_SKIP_INTERVAL_FRAMES_COUNT 40

#include <functional>
#include <math.h>
#include <filesystem>

#include "../GPU3D.h"
#include "../NDS.h"

#include "../OpenGLSupport.h"

#include "./PluginLanguage.h"
#include "./PluginMenuStrings.h"
#include "./PluginShapes.h"

#include "../pugixml/pugixml.hpp"

#include "localization/handler.h"

namespace Plugins
{
using namespace melonDS;

struct CutsceneEntry
{
    char DsName[12];
    char MmName[15];
    char Name[40];
    u32 usAddress;
    u32 euAddress;
    u32 jpAddress;
    int postVideoFrameCount;

    // 1 -> Is Mobi cutscene
    // 4 -> Requires double Start to skip
    // 8 -> Requires smashing A to skip
    int dsScreensState;
};

struct BgmEntry
{
    u8 dsId = 0;
    u8 loadingTableId = 0;
    char DsName[16];
    char Name[40];
};

// TODO: KH Marked for refactor
//   Details: an enum must be introduced to deal with `mode`, and the excess of comments must be removed
// Display mode + window size the HD Collection launcher requests at game start.
// mode: -1 = leave as-is; 0 = fullscreen, 1 = borderless, 2 = windowed.
// width/height: 0 = unset (keep the current/previous window size).
struct StartupWindowConfig
{
    int mode = -1;
    int width = 0;
    int height = 0;
};

enum EMidiState : u8 {
    Stopped = 0x00,
    LoadSequence  = 0x01,
    PrePlay  = 0x02,
    Playing = 0x03,
    Stopping = 0x04
};


struct TextureEntryScene
{
    std::string path;
    std::string fullPath;
    u32 time;
};

struct TextureEntry
{
    std::string type;
    u32 totalScenes;
    TextureEntryScene scenes[1000];

    u32 sceneIndex;

    void setPath(std::string _path) {
        type = "static";
        totalScenes = 1;
        sceneIndex = 0;
        scenes[0].path = _path;
    }

    void setFullPath(std::string _path) {
        scenes[0].fullPath = _path;
    }

    void setType(std::string _type) {
        type = _type;
        sceneIndex = 0;
    }

    void setFramePath(int index, std::string _path) {
        totalScenes = totalScenes > (index + 1) ? totalScenes : (index + 1);
        scenes[index].path = _path;
    }

    void setFrameFullPath(int index, std::string _path) {
        totalScenes = totalScenes > (index + 1) ? totalScenes : (index + 1);
        scenes[index].fullPath = _path;
    }

    void setFrameTime(int index, u32 _time) {
        totalScenes = totalScenes > (index + 1) ? totalScenes : (index + 1);
        scenes[index].time = (_time * 60) / 1000;
    }

    TextureEntryScene& getLastScene() {
        return scenes[sceneIndex];
    }

    TextureEntryScene& getNextScene() {
        if (type == "animation") {
            if (totalScenes == ++sceneIndex) {
                sceneIndex = 0;
            }
            return scenes[sceneIndex];
        }
        return scenes[sceneIndex];
    }
};


struct ThemeColor { u8 r, g, b; };

class Plugin : public LocalizationHandler
{
protected:
    melonDS::NDS* nds = nullptr;

public:
    virtual ~Plugin() { };

    u32 GameCode = 0;
    u32 getGameCode() {
        return GameCode;
    };
    static bool isCart(u32 gameCode) {return true;};

    int DefaultCameraSensitivity = 3;

    bool shouldStartPlugin = true;

    bool shouldInvalidateConfigs = false;
    void invalidateConfigs() {
        shouldInvalidateConfigs = true;
    }

    void setNds(melonDS::NDS* Nds) {nds = Nds;};
    virtual std::string saveFilePath()
    {
        const char* saveFilePathStr = std::getenv("MELON_MIX_SAVE");
        if (saveFilePathStr != nullptr)
        {
            return std::string(saveFilePathStr);
        }
        return "";
    }
    virtual void onLoadROM();
    virtual void onLoadState();

    virtual void loadLocalization();

    std::filesystem::path _AssetsFolderPath;
    virtual std::string gameFolderName() {return std::to_string(GameCode);}
    std::filesystem::path gameAssetsFolderPath();
    virtual std::string tomlUniqueIdentifier() {return gameFolderName();};

    virtual const char* gpuOpenGL_FS();
    virtual void gpuOpenGL_FS_initVariables(GLuint CompShader);
    virtual void gpuOpenGL_FS_updateVariables(GLuint CompShader);

    virtual bool gpuOpenGL_applyChangesToPolygonVertex(int resolutionScale, s32 scaledPositions[10][2], melonDS::Polygon* polygon, float xCenter, float yCenter, ShapeData3D shape, int vertexIndex);
    virtual bool gpuOpenGL_applyChangesToPolygon(int resolutionScale, s32 scaledPositions[10][2], melonDS::Polygon* polygon);

    void buildShapes();
    virtual void renderer_beforeBuildingShapes() { }
    virtual std::vector<ShapeData2D> renderer_composition();
    virtual std::vector<ShapeData2D> renderer_topScreen_2DShapes();
    virtual std::vector<ShapeData3D> renderer_topScreen_3DShapes();
    virtual void renderer_afterBuildingShapes() { };
    virtual int renderer_gameSceneState() { return 0; };
    virtual int renderer_screenLayout() { return 0; };
    virtual int renderer_brightnessMode() { return 0; };
    virtual float renderer_forcedAspectRatio() {return AspectRatio;};
    virtual bool renderer_showOriginalUI() { return true; };
    virtual ThemeColor defaultThemeColor() { return {60, 60, 60}; };

    void loadUIFiles();
    std::string uiFilePath();
    pugi::xml_document* uiFile();

    bool togglePause();

    bool isEmulatorPaused = false;

    std::vector<const char*> customKeyMappingNames = {};
    std::vector<const char*> customKeyMappingLabels = {};
    int customKeyIndexByName(const char* expectedName) {
        for (int i = 0; i < customKeyMappingNames.size(); i++)
        {
            const char* name = customKeyMappingNames[i];
            if (std::strcmp(name, expectedName) == 0)
            {
                return i;
            }
        }
        return -1;
    }

    bool _superApplyHotkeyToInputMask(u32* InputMask, u32* HotkeyMask, u32* HotkeyPress);
    // Lets the Skip/Continue menu be navigated with the d-pad, which games map to
    // "command menu" addon keys (a different path than InputMask). Returns true
    // when the menu is open, so the caller should consume these keys and skip its
    // own addon handling. upBit/downBit are the addon-key indices for up/down.
    bool _superApplyAddonKeysToCutsceneMenu(u32* AddonMask, u32* AddonPress, int upBit, int downBit);
    virtual void applyHotkeyToInputMaskOrTouchControls(u32* InputMask, u16* touchX, u16* touchY, bool* isTouching, u32* HotkeyMask, u32* HotkeyPress);
    virtual void applyAddonKeysToInputMaskOrTouchControls(u32* InputMask, u16* touchX, u16* touchY, bool* isTouching, u32* AddonMask, u32* AddonPress) {};

    virtual bool overrideMouseTouchCoords(int width, int height, int& x, int& y, bool& touching) {return false;}
    void _superApplyTouchKeyMaskToTouchControls(u16* touchX, u16* touchY, bool* isTouching, u32 TouchKeyMask, u16 sensitivity, bool resetOnEdge);
    virtual void applyTouchKeyMaskToTouchControls(u16* touchX, u16* touchY, bool* isTouching, u32 TouchKeyMask);
    virtual bool shouldRumble() {return false;}

    bool shouldExportTextures() {
        return ExportTextures;
    }
    // Desired display mode at game start, matching the HD Collection launcher's
    // display-mode setting: 0 = fullscreen (exclusive), 1 = borderless windowed,
    // 2 = windowed, -1 = no preference (leave the emulator window as-is).
    // Display mode + window size the launcher requests at game start. Returns a
    // single struct so the override reads KingdomHeartsHDCollection::config()
    // only once (it isn't cached, and this is only used once, at game start).
    virtual StartupWindowConfig startupWindowConfig() {
        return { FullscreenOnStartup ? 1 : -1, 0, 0 };
    }

    virtual std::string localizationFilePath(std::string language, bool emptyIfFileNotFound);
    std::string getLocalizationFilePath(std::string language) override { return localizationFilePath(language, false); }

    virtual std::string textureIndexFilePath();
    virtual std::map<std::string, TextureEntry>& getTexturesIndex();
    virtual TextureEntry& textureById(std::string texture);
    virtual std::string tmpTextureFilePath(std::string texture);

    virtual std::string replacementCutsceneFilePath(CutsceneEntry* cutscene) {return "";}
    virtual std::string replacementCutsceneSubtitlesFilePath(CutsceneEntry* cutscene) {return "";}
    virtual int cutsceneMenuLanguage() { return 1; }

    virtual std::string pauseMenuTitle();
    virtual std::vector<std::string> cutsceneMenuButtonLabels();
    virtual std::string gamePauseMenuSubtitle() { return ""; }
    virtual std::vector<std::string> gamePauseMenuButtonLabels() { return cutsceneMenuButtonLabels(); }
    virtual bool gamePauseMenuDarkensBackground() { return true; }

    int GameLanguageIndex = 0;
    Plugins::Language GameLanguage = Plugins::languages[0];

    bool IsIngamePrerenderedCutsceneRunning() {return _IsMobiCutsceneRunning || _IsInEngineCutsceneRunning;}
    bool IsReplacementCutsceneRunning();
    CutsceneEntry* CurrentCutscene();

    inline int CutsceneSkipMenuSelection() { return _CutsceneSkipMenuSelection; }
    inline int GamePauseMenuSelection() { return _GamePauseMenuSelection; }

    // One-shot sound request for the cutscene pause menu.
    // 1 = enter, 2 = move (up/down), 3 = continue, 4 = select; 0 = none.
    inline int CutsceneMenuSoundToPlay() { int v = _CutsceneMenuSoundRequest; _CutsceneMenuSoundRequest = 0; return v; }

    virtual CutsceneEntry* getMobiCutsceneByAddress(u32 cutsceneAddressValue) {return nullptr;}
    virtual CutsceneEntry* getInEngineCutsceneById(u32 cutsceneAddressValue) {return nullptr;}
    virtual u32 detectTopScreenMobiCutsceneAddress() {return 0;};
    virtual u32 detectTopScreenInEngineCutsceneId() {return 0;};
    virtual u32 detectBottomScreenMobiCutsceneAddress() {return 0;};
    CutsceneEntry* detectTopScreenCutscene();
    CutsceneEntry* detectBottomScreenCutscene();
    CutsceneEntry* detectCutscene();
    virtual bool isMobiCutsceneGameScene() {return false;};
    virtual bool isInEngineCutsceneGameScene() {return false;};
    virtual bool isCutsceneGameScene() {return false;};
    virtual bool didMobiCutsceneEnded() {return !isCutsceneGameScene();};
    virtual bool didInEngineCutsceneEnded() {return !isCutsceneGameScene();};
    virtual bool canReturnToGameAfterReplacementCutscene() {return true;};

    void refreshCutscene();

    virtual bool isUnskippableMobiCutscene(CutsceneEntry* cutscene) {return false;}

    virtual bool isPauseMenuGameScene() {return false;}
    virtual void onGamePauseMenuConfirmPressed() {}
    virtual void onGamePauseMenuCancelPressed() {}
    virtual void onGamePauseMenuOverlayHidden() {}

    void pauseReplacementCutsceneThroughPauseMenu();
    void resumeReplacementCutsceneThroughPauseMenu();
    void skipIngamePrerenderedCutsceneThroughPauseMenu();
    void stopReplacementCutsceneAndResumeGameAfterSkippingIngamePrerenderedCutscene();
    void skipIngamePrerenderedCutsceneAfterReplacementCutsceneFinishesNaturally();
    void resumeIngamePrerenderedCutsceneAfterReplacementCutsceneFailedToPlay(std::string error);

    std::function<void(std::string, std::string)> startReplacementCutscene = nullptr;
    std::function<void(int)> showCutscenePauseMenuOverlay = nullptr;
    std::function<void(int)> updateCutscenePauseMenuOverlaySelection = nullptr;
    std::function<void()> hideCutscenePauseMenuOverlay = nullptr;
    std::function<void()> stopReplacementCutsceneAndResumeEmulator = nullptr;
    std::function<void()> resumeHiddenEmulatorAfterReplacementCutsceneStopped = nullptr;
    std::function<void()> pauseEmulatorAfterIngamePrerenderedCutsceneEndedBeforeReplacementCutscene = nullptr;
    std::function<void()> resumeEmulatorAfterBothIngamePrerenderedCutsceneAndReplacementCutsceneEnded = nullptr;
    std::function<void(std::string)> postMessageToOsd = nullptr;

    std::function<void()> showGamePauseMenuOverlay = nullptr;
    std::function<void()> hideGamePauseMenuOverlay = nullptr;
    std::function<void(int)> updateGamePauseMenuOverlaySelection = nullptr;
    std::function<void()> refreshGamePauseMenuOverlayContent = nullptr;

    inline bool shouldStartBackgroundMusic() { return checkAndResetBool(_ShouldStartReplacementBgmMusic); }
    inline bool shouldStopBackgroundMusic() { return checkAndResetBool(_ShouldStopReplacementBgmMusic); }
    inline bool shouldPauseBackgroundMusic() {
        if (checkAndResetBool(_ShouldPauseReplacementBgmMusic)) {
            _PausedReplacementBgmMusic = true;
            return true;
        }
        return false;
    }
    inline bool shouldResumeBackgroundMusic() {
        if (checkAndResetBool(_ShouldUnpauseReplacementBgmMusic)) {
            _PausedReplacementBgmMusic = false;
            return true;
        }
        return false;
    }
    inline bool shouldUpdateBackgroundMusicVolume() { return checkAndResetBool(_ShouldUpdateReplacementBgmMusicVolume); }

    inline bool checkAndResetBool(bool& val) {
        if (val) {
            val = false;
            return true;
        }
        return false;
    }

    bool muteBGMs = false;
    static u16 BGM_INVALID_ID;
    bool isBackgroundMusicPlaying() const { return _CurrentBackgroundMusic != BGM_INVALID_ID; }
    u16 getCurrentBackgroundMusic() const { return _CurrentBackgroundMusic; }
    const std::string& getCurrentBackgroundMusicFilePath() const { return _CurrentBackgroundMusicFilepath; }
    u16 getBackgroundMusicToStop() const { return _BackgroundMusicToStop; }
    u32 getBackgroundMusicFadeOutToApply() const { return _BgmFadeOutDurationMs; }
    u8 getCurrentBgmMusicVolume() const { return _BackgroundMusicVolume; }
    u32 getBgmDelayAtStart() const { return _BackgroundMusicDelayAtStart; }
    bool getStoreBackgroundMusicPosition() const { return _StoreBackgroundMusicPosition; }
    bool getResumeFromPositionBackgroundMusic() const { return _ResumeBackgroundMusicPosition; }
    std::vector<std::string> audioPackNames();

    std::string getReplacementBackgroundMusicFilePath(u16 id);

    virtual bool isBackgroundMusicReplacementImplemented() const { return false; }
    virtual u16 getMidiBgmId() { return 0; }
    virtual u16 getMidiBgmToResumeId() { return BGM_INVALID_ID; }
    virtual u32 getMidiSequenceAddress(u16 bgmId) { return 0; }
    virtual u16 getMidiSequenceSize(u16 bgmId) { return 0; }
    virtual u32 getStreamBgmAddress() { return 0; }
    virtual u16 getStreamBgmCustomIdFromDsId(u8 dsId, u32 numSamples) { return BGM_INVALID_ID; }
    virtual u8 getMidiBgmState() { return 0; }
    virtual u8 getMidiBgmVolume() { return 0; }
    virtual u32 getBgmFadeOutDuration() { return 0; }
    virtual std::string getBackgroundMusicName(u16 soundtrackId) { return ""; }
    virtual int delayBeforeStartReplacementBackgroundMusic(u16 bgmId) { return 0; }

    void loadBgmRedirections();
    void refreshBackgroundMusic();
    std::string getBackgroundMusicName(u16 soundtrackId) const;
    void startBackgroundMusic(u16 bgmId, u8 bgmState);
    void stopBackgroundMusic(u16 fadeOutDuration);

    void refreshStreamedMusic();
    virtual void onStreamBgmReplacementStarted() {}
    virtual void muteStreamedMusic();
    void stopReplacementStreamBgm(u32 fadeOutDuration);

    virtual void refreshMouseStatus() {}

    bool ShouldGrabMouseCursor();
    bool ShouldReleaseMouseCursor();
    bool isMouseCursorGrabbed();


    virtual const char* getGameSceneName() = 0;

    bool _superShouldRenderFrame();
    virtual bool shouldRenderFrame() {
        return _superShouldRenderFrame();
    }

    virtual int detectGameScene() {return -1;}
    bool setGameScene(int newGameScene);
    bool refreshGameScene();
    void refreshGamePauseMenuOverlay();

    virtual u32 getAspectRatioAddress() {return 0;}
    virtual void setAspectRatio(float aspectRatio);
    virtual void setInternalResolutionScale(int scale);

    void _superLoadConfigs(
        std::function<bool(std::string)> getBoolConfig,
        std::function<int(std::string)> getIntConfig,
        std::function<std::string(std::string)> getStringConfig
    );
    virtual void loadConfigs(
        std::function<bool(std::string)> getBoolConfig,
        std::function<int(std::string)> getIntConfig,
        std::function<std::string(std::string)> getStringConfig
    );
    virtual void overrideConfigs(
        std::function<void(std::string, bool)> setBoolConfig,
        std::function<void(std::string, int)> setIntConfig,
        std::function<void(std::string, std::string)> setStringConfig
    ) {}

    virtual void overrideJoystickMappings(
        std::function<void(std::string, int)> setIntConfig
    ) {}

    virtual void applyRecommendedJoystickMappings(
        std::function<void(std::string, int)> setIntConfig
    ) {}

    virtual bool supportsKHExtendedSettings() const { return false; }
    virtual bool supportsDisableHisMemories() const { return false; }
    virtual bool shouldOpenKHExtendedSettings() { return false; }
    virtual void applyGameSettingsKeepAliveToInputMask(u32* InputMask) { }

    float getHudScale() const {
        return (((float)UIScale) - 4) / 2 + 4;
    }
    virtual void hudToggle() {}

    void replacementTexturesToggle() {
        DisableReplacementTextures = !DisableReplacementTextures;
        texturesIndex.clear();
    }
    bool areReplacementTexturesDisabled() {return DisableReplacementTextures;}

    virtual void debugLogs(int gameScene) {}

    static void errorLog(const char* format, ...);

    // Returns line advanced past a UTF-8 BOM, if it has one. Only meaningful on the first
    // line of a file. Windows editors (Notepad among them) write that BOM; it is not part
    // of the first entry's name, and leaving it in makes the entry fail to parse.
    static const char* skipUtf8Bom(const char* line);

    u32 LastMainRAM[0xFFFFFF];
    bool MainRAMState[0xFFFFFF];

    void ramSearch(melonDS::NDS* nds, u32 HotkeyPress);
protected:
    std::map<GLuint, GLuint[20]> CompGpuLoc{};
    std::map<GLuint, GLuint> CompUboLoc{};

    std::map<u32, std::map<u32, GLuint[20]>> CompGpu3DLoc{};
    std::map<u32, std::map<u32, int[20]>> CompGpu3DLastValues{};
    std::map<u32, GLuint> CompUbo3DLoc{};
    bool CompUbo3DLocInit = false;

    std::vector<ShapeData2D> current2DShapes;
    std::vector<ShapeData3D> current3DShapes;

    int InternalResolutionScale = 1;
    float AspectRatio = 0;
    int PriorGameScene = -1;
    int GameScene = -1;
    int GameSceneState = -1;
    int HUDState = -1;
    int UIScale = 4;

    int CameraSensitivity = 0;
    bool EnhancedGraphics = true;
    bool SingleScreenMode = true;
    bool AutomaticallyMapJoysticks = false;
    bool JoystickDefaultsApplied = false;
    bool DisableReplacementTextures = false;
    bool FastForwardLoadingScreens = false;
    bool DaysDisableHisMemories = false;
    bool ExportTextures = false;
    bool FullscreenOnStartup = false;
    bool SyncSettingsWithHDCollection = true;
    bool HDCutscenesEnabled = true;
    bool SubtitlesEnabled = true;
    int JoystickConfirmIndex = 0;
    std::string SelectedAudioPack = "";

    bool _LastTouchScreenMovementWasByPlugin = false;

    std::map<std::string, TextureEntry> texturesIndex;
    std::map<std::string, pugi::xml_document> uiFilesByPath;
    std::vector<std::pair<std::string, pugi::xml_document*>> uiFiles;

    int _APressCount = 0;
    int _StartPressCount = 0;
    int _PlayFrameLimitCount = 0;
    int _ReplayFrameLimitCount = 0;
    int _PostVideoFrameCount = 0;
    bool _SkipDsCutscene = false;
    bool _IsUnskippableCutscene = false;
    bool _IsMobiCutsceneRunning = false;
    bool _IsInEngineCutsceneRunning = false;
    bool _IsReplacementCutsceneRunning = false;
    bool _IsIngameOrReplacementCutsceneRunning = false;
    bool _DidReplacementCutsceneFailedToPlay = false;
    bool _ReplacementCutsceneIsPaused = false;

    bool _ShowingCutsceneSkipMenu = false;
    int _CutsceneSkipMenuSelection = 0; // 0 = Continue, 1 = Skip
    u32 _LastCutsceneMenuButtons = 0; // held-button snapshot for rising-edge detection
    int _CutsceneMenuSoundRequest = 0; // 1=enter, 2=move, 3=continue, 4=select; 0=none

    bool _ShowingGamePauseMenuOverlay = false;
    int _GamePauseMenuSelection = 0; // 0 = Continue, 1 = Skip
    u32 _LastGamePauseMenuButtons = 0; // held-button snapshot for rising-edge detection

    int _CurrentCutsceneIndex = 0;
    std::vector<CutsceneEntry*> _CutscenesQueue = {};
    std::vector<CutsceneEntry*> _CutscenesBlacklist = {};
    CutsceneEntry* _LastCutscene = nullptr;


    bool _PausedReplacementBgmMusic = false;
    bool _ShouldPauseReplacementBgmMusic = false;
    bool _ShouldUnpauseReplacementBgmMusic = false;
    bool _PendingReplacmentBgmMusicStart = false;
    bool _ShouldStartReplacementBgmMusic = false;
    bool _ShouldStopReplacementBgmMusic = false;
    bool _ShouldUpdateReplacementBgmMusicVolume = false;
    u16 _CurrentBackgroundMusic = BGM_INVALID_ID;
    std::string _CurrentBackgroundMusicFilepath;
    u32 _BackgroundMusicDelayAtStart = 0;
    u16 _BackgroundMusicToStop = 0;
    u8 _SoundtrackState = 0;
    u32 _BgmFadeOutDurationMs = 0;
    u8 _BackgroundMusicVolume = 0x7f;
    bool _StoreBackgroundMusicPosition = false;
    bool _ResumeBackgroundMusicPosition = false;
    std::map<std::string, std::string> _BgmRedirectors;

    u8 _BgmStreamState = 0;
    bool _BgmStreamMuted = false;
    u32 _CurrentStreamAddress = 0;
    bool _CurrentBgmIsStream = false;

    bool _ShouldGrabMouseCursor = false;
    bool _ShouldReleaseMouseCursor = false;
    bool _MouseCursorIsGrabbed = false;

public:
    bool isReady() { return GameCode != 0 && nds != nullptr && nds->NDSCartSlot.GetCart() != nullptr; };
};
}

#endif
