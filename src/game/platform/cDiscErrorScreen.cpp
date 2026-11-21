// The disc-error screen. While the drive reports a missing disc, an open cover or a fatal error, cDiscErrorScreen::update takes
// over the frame: it shows the message in the console's language and a spinning disc icon until the drive is fine again.
#include "game/version.h"
#include "game/net/cDiscErrorScreen.h"
#include "game/net/gcnConsoleReset.h"
#include "game/net/cMoviePlayer.h"
#include "game/net/os_time.h"
#include "game/net/os_types.h"
#include "game/cViewer.h"
#include "game/sUV16.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/sU8Color.h"
#include "game/net/sVec2.h"
#include "game/net/cControllerSlots.h"
#include "game/cControllerTable.h"
#include "game/gamefile_calls.h"
#include "game/cGameFile.h"
#include "game/boot_screens_calls.h"
#include "game/sprite_calls.h"
#include "game/cSceneRenderer.h"
#include "revolution/GX.h"
#include "game/sGraphicsState.h"
#include "game/sLanguageText.h"
#include "game/msl_math_calls.h"
#include "game/sSprite.h"
#include "game/video.h"
#include "game/soundEngine.h"
#include "game/cAsyncFile.h"
#include "game/cDiscErrorScreenFont.h"
#include "game/fxMath.h"
#include "game/gxTevCache.h"
#include "revolution/DVD.h"
#include "revolution/WPAD.h"
#include "game/engine_core_calls.h"
#include "game/texture_layer_calls.h"
#include "game/drawState.h"
#include "game/cShoreGrids.h"
#include "game/textureLayer.h"

extern "C" {
int DVDCheckDiskAsync(DVDCommandBlock* block, DVDCBCallback callback);   // BW2's SDK has it; the headers do not
}

// Functions and data of other files.
struct sRenderScreen {
  u8 pad_00[4];
  cViewer* mpView;                // the full-screen view
};

extern "C" {
sRenderScreen* viewGetFreelist();
}
extern u8 gHomeMenuUp;
extern u8 gWiiRemoteLibraryUp;
extern u32 gRetracesPerFrame;
extern const f32 kPlayerFlashOffsetX;

// the disc icon, 48 x 48 CMPR
static const u32 sDiscIcon[] __attribute__((aligned(32))) = {   // GX texels: 32-byte aligned
    0x00000001, 0x00000000, 0x00000001, 0x00000000, 0x00000001, 0x00000000, 0x0000BE37, 0x00000209,
    0x634C0000, 0x5555555C, 0xB5F60000, 0x555EE000, 0xA5D51862, 0x78C00000, 0xA5D5654E, 0x2DBDFDFF,
    0x959208E1, 0x5E00002A, 0xD65A4469, 0xE0AA5757, 0x650D3C68, 0xB5B52D2D, 0x650D3427, 0x5C5C5C5C,
    0xCE997C2F, 0x0BAA8080, 0xCE5910A2, 0xB5020000, 0xD6BA9DF3, 0x60606060, 0xDEDBD6BA, 0xFFFF5756,
    0xC6380000, 0x55F50B00, 0x634C0000, 0x55555535, 0xE73CBDF7, 0xAD828000, 0xCE790841, 0x2D030000,
    0x00000001, 0x00000000, 0x00000001, 0x00000000, 0x0000CE99, 0x00008060, 0x00000001, 0x00000000,
    0x634C0000, 0x55555754, 0xAE1600A1, 0x70C28A0A, 0xB5D60000, 0x5C587060, 0xA5B55CCF, 0x35BDBFAA,
    0x755054CD, 0x20785E5E, 0x7D916D4F, 0x0282E060, 0x7D3154CE, 0x5FFFAA00, 0x7D716D30, 0x707070E0,
    0x6D4F448A, 0x2D2D0B0B, 0x64ED3C68, 0x545C5CDC, 0x85925D0D, 0xAD2B0A02, 0x752F4CAB, 0x56D6BC28,
    0xD69A9DD3, 0x60606060, 0xEF5DD6BA, 0x57565C78, 0xE71CA5D4, 0x7A7A7A78, 0xEF7DDEDB, 0x7860C080,
    0xEF7DE71C, 0xE5B5B6B8, 0xF7BEDEFB, 0xFDEA8000, 0xFFDFE75C, 0x5E7AE8A0, 0xFFFFF7BE, 0xEAAAABBD,
    0xD6BA0020, 0x0D030200, 0x634C0000, 0x5555D515, 0xF79EBDF7, 0x0903020A, 0xC6380000, 0x35250D0D,
    0xBDF718C3, 0x6040C080, 0xB6179594, 0xD5AF0A00, 0xD6BAA514, 0x7AFABA3A, 0xC658C638, 0xF5FD57FF,
    0xADF68573, 0x55FF2A00, 0xA5D57D52, 0x57FFAA00, 0xCE59BE17, 0xD5FFAAAA, 0xC638ADF6, 0xF5AA0000,
    0xE6DC95B3, 0x55575E78, 0xDEFBA5B4, 0x57E00000, 0xDEFBBDF7, 0x50706040, 0xF7DEAD55, 0xAAADB595,
    0xEF7DBDF7, 0x5EAAA0A0, 0xF7BEE75C, 0xEA7858D7, 0xFFFFAD55, 0xAA7A5E56, 0xE75CC618, 0x0A0BA9A9,
    0xF7BEE73C, 0x0002AFD5, 0xEF9DD69A, 0x000AAFF5, 0xDEFBCE59, 0x0ABFD555, 0xD69AC638, 0x0ABFFF55,
    0xE73CCE79, 0x0AAFFD55, 0xC63818A3, 0x09010302, 0xCE59C638, 0x02AAFFFF, 0xD6DAA514, 0xADAFAEAC,
    0xD6BAA514, 0x3ABAFA7A, 0xC638C618, 0x0022A8A0, 0xC61818A3, 0x80C04060, 0xE73CC638, 0x555FFAA0,
    0xCE79C638, 0x55555FE8, 0xDEFBC638, 0x577FFAA0, 0xEF7DCE79, 0x5FFAA000, 0xF79EDF1B, 0x5FEA0A0B,
    0xE73CC618, 0x6A60E0A0, 0xFFFFAD55, 0x95B5ADAA, 0xE73CDEDB, 0x38262FFA, 0xE71CB5B6, 0x0000AAB5,
    0xFFFFAD55, 0x565E7AAA, 0xDEFBBDD6, 0x01090B0F, 0xDEFBCDB4, 0x00002B55, 0xE5D0D6FD, 0x7AEAA000,
    0xCE14C638, 0x5555FF02, 0xC638C615, 0x0028AA5F, 0xDDAECDF2, 0x55FFAA00, 0xD5ADC614, 0xF5BFAB0A,
    0xC638C617, 0x008AAAFF, 0xD6BAA514, 0xACAEAFAD, 0xD5EEC615, 0x55F5BF2A, 0xC61618C3, 0x02030109,
    0xC6180000, 0x6070585C, 0xF7DEC618, 0xA880C060, 0x634C0000, 0x54575555, 0xD6BA0020, 0x0080C070,
    0xFFDFE75C, 0xAA0A0B2D, 0xEF9DD69A, 0x0B2DB5D5, 0xF79ECE79, 0x0B2DB555, 0xDEDBC638, 0xBCD87062,
    0xDEFBC618, 0x0083090D, 0xCD31BE5A, 0x78F8F8F8, 0xD6DABDD7, 0x2D35B5D5, 0xCCCFBDD7, 0x5C5C5C5C,
    0xEBE5DCEC, 0xFDEB8280, 0xEDAEECA9, 0x80E0785E, 0xF322DBE8, 0x6B6242C0, 0xF50BF3A4, 0xE078785E,
    0xEDADDDAC, 0xBD2B0A00, 0xE569D5AC, 0xF5AFAA00, 0xF5ADF4EB, 0x80A0EA7A, 0xED8BED28, 0x2B2B2DB7,
    0xDD88CDEF, 0xF5AD2909, 0xBDD50000, 0x090D2535, 0xCDB00884, 0x0002030D, 0x634C0000, 0x15D55555,
    0x00000001, 0x00000000, 0x0000CE59, 0x09020000, 0x00000001, 0x00000000, 0x00000001, 0x00000000,
    0xBE170841, 0x0000C078, 0xDEDBBDF7, 0xC389AD55, 0x634C0000, 0x5C555555, 0xB5B60000, 0x00E05E55,
    0xBDD7B5B6, 0x2EFFFF75, 0xCC8FB5B6, 0x5C5C5C5C, 0xBDD718C3, 0x0000805E, 0xBE59B490, 0xADADAA60,
    0xF281DB87, 0x6A626040, 0xF427F2E2, 0xE0785E5F, 0xEA82B5F8, 0x80825F57, 0xD4CF30A0, 0xA80000B5,
    0xFC06DD6F, 0xBFAF2B2D, 0xD57000A4, 0x0000032D, 0xBD530000, 0x000BB555, 0x634C0000, 0x35555555,
    0x0000CDF5, 0x60800000, 0x00000001, 0x00000000, 0x00000001, 0x00000000, 0x00000001, 0x00000000,
};

static const char* sEnglishMessages[6] = {
    "OK\n",
    "An error has occurred.\nPress the Eject Button, remove the\nGame Disc, and turn the power off.\nPlease read the Wii Operations Manual\nfor more information.",
    "\nPlease insert the Battalion Wars 2\nGame Disc.\n",
    "The Disc Cover is open,\nif you want to continue the game,\nplease close the Disc Cover.\n",
    "\nPlease insert the Battalion Wars 2\nGame Disc.\n",
    "The Game Disc could not be read.\nPlease read the Wii Operations Manual for\nmore information.\n",
};

#if BUILD_VERSION >= BW2_EU
// EU: the PAL languages name the Wii (Eject Button, Wii Operations Manual) instead of the Nintendo GameCube
static const char* sItalianMessages[6] = {
    "OK\n",
    "SI \xC8 VERIFICATO UN ERRORE.\tPREMI\nIL PULSANTE EJECT, ESTRAI IL\nDISCO E SPEGNI LA CONSOLE. PER MAGGIORI\nINFORMAZIONI, CONSULTA IL MANUALE\nDI\tISTRUZIONI DELLA CONSOLE Wii.\n",
    "\nINSERISCI IL DISCO DI\n'BATTALION WARS 2'.",
    "IL COPERCHIO DEL DISCO \xC8 APERTO.\nSE VUOI PROSEGUIRE NEL GIOCO, CHIUDI IL\nCOPERCHIO DEL DISCO.",
    "\nINSERISCI IL DISCO DI\nBATTALION WARS 2.",
    "IMPOSSIBILE LEGGERE IL DISCO.\nPER MAGGIORI INFORMAZIONI, CONSULTA IL\nMANUALE DI ISTRUZIONI DELLA CONSOLE Wii.",
};

static const char* sSpanishMessages[6] = {
    "OK\n",
    "SE HA PRODUCIDO UN ERROR.\nPULSA EL BOT\xD3N EJECT, EXTRAE EL DISCO\nY APAGA LA CONSOLA. CONSULTA EL MANUAL\nDE INSTRUCCIONES DE LA CONSOLA\nWii PARA OBTENER M\xC1S INFORMACI\xD3N.\n",
    "\nINSERTA EL DISCO DE BATTALION WARS 2.\n",
    "LA TAPA EST\xC1 ABIERTA.\nSI QUIERES SEGUIR JUGANDO,\nDEBES CERRAR LA TAPA.\n",
    "\nINSERTA EL DISCO DE BATTALION WARS 2.\n",
    "NO SE PUEDE LEER EL DISCO.\nCONSULTA EL MANUAL DE INSTRUCCIONES DE\nLA CONSOLA Wii PARA OBTENER\nM\xC1S INFORMACI\xD3N.",
};

static const char* sGermanMessages[6] = {
    "OK\n",
    "EIN FEHLER IST AUFGETRETEN. DR\xDC" "CKE\nDEN AUSGABEKNOPF, ENTNIMM DIE DISC\nUND SCHALTE DIE Wii-KONSOLE AUS. BITTE\nLIES DIE Wii-BEDIENUNGSANLEITUNG, UM\nWEITERE INFORMATIONEN ZU ERHALTEN.",
    "\nBITTE SCHIEBE DIE\nBATTALION WARS 2-DISC EIN.\n",
    "DER DISC-DECKEL IST GE\xD6" "FFNET.\nBITTE DEN DISC-DECKEL SCHLIE\xDF" "EN, UM MIT\nDEM SPIEL FORTZUFAHREN.",
    "\nBITTE SCHIEBE DIE\nBATTALION WARS 2-DISC EIN.\n",
    "DIESE DISC KANN NICHT GELESEN WERDEN.\nBITTE LIES DIE Wii-BEDIENUNGSANLEITUNG,\nUM WEITERE INFORMATIONEN ZU ERHALTEN.",
};

static const char* sFrenchMessages[6] = {
    "OK\n",
    "UNE ERREUR EST SURVENUE. APPUYEZ SUR\nLE BOUTON EJECT, RETIREZ LE DISQUE\nET ETEIGNEZ LA CONSOLE. VEUILLEZ\nVOUS REFERER AU MODE D'EMPLOI Wii\nPOUR PLUS DE DETAILS.\n",
    "\nVEUILLEZ INSERER LE DISQUE\nBATTALION WARS 2.",
    "LE COUVERCLE EST OUVERT.\nPOUR CONTINUER \xC0 JOUER, VEUILLEZ FERMER\nLE COUVERCLE.",
    "\nVEUILLEZ INSERER LE DISQUE\nBATTALION WARS 2.",
    "IMPOSSIBLE DE LIRE LE DISQUE.\nVEUILLEZ VOUS REFERER AU MODE D'EMPLOI\nWii POUR PLUS DE DETAILS.\n",
};
#else
static const char* sItalianMessages[6] = {
    "OK\n",
    "SI \xC8 VERIFICATO UN ERRORE.\nSPEGNI E CONSULTA IL MANUALE DI\nDI ISTRUZIONI DEL NINTENDO GAMECUBE\nPER ULTERIORI INDICAZIONI.\n",
    "\nINSERISCI IL DISCO DI GIOCO 'BATTALION WARS 2'.",
    "IL COPERCHIO DEL DISCO \xC8 APERTO.\nSE VUOI PROSEGUIRE NEL GIOCO, CHIUDI IL\nCOPERCHIO DEL DISCO.",
    "\nINSERISCI IL DISCO DI GIOCO 'BATTALION WARS 2'.",
    "IMPOSSIBILE LEGGERE IL DISCO DI GIOCO.\nPER ULTERIORI INDICAZIONI IL\nMANUALE DI ISTRUZIONI DEL\nNINTENDO GAMECUBE.",
};

static const char* sSpanishMessages[6] = {
    "OK\n",
    "SE HA PRODUCIDO UN ERROR.\nAPAGA LA CONSOLA Y CONSULTA EL MANUAL\nDE INSTRUCCIONES DE NINTENDO GAMECUBE\nPARA OBTENER M\xC1S INFORMACI\xD3N.\n",
    "\nCOLOCA EL DISCO DE BATTALION WARS 2.\n",
    "LA TAPA EST\xC1 ABIERTA.\nSI QUIERES SEGUIR JUGANDO,\nDEBES CERRAR LA TAPA.\n",
    "\nCOLOCA EL DISCO DE BATTALION WARS 2.\n",
    "NO SE PUEDE LEER EL DISCO.\nCONSULTA EL MANUAL DE INSTRUCCIONES DE\nNINTENDO GAMECUBE PARA OBTENER\nM\xC1S INFORMACI\xD3N.",
};

static const char* sGermanMessages[6] = {
    "OK\n",
    "EIN FEHLER IST AUFGETRETEN.\nBITTE SCHALTEN SIE DEN NINTENDO\nGAMECUBE AUS UND LESEN SIE\nDIE BEDIENUNGSANLEITUNG, UM WEITERE\nINFORMATIONEN ZU ERHALTEN.",
    "\nBITTE LEGEN SIE DIE 'BATTALION WARS 2'\nGAME DISC EIN.\n",
    "DER DISC-DECKEL IST GE\xD6" "FFNET.\nBITTE DEN DISC-DECKEL SCHLIE\xDF" "EN, UM MIT\nDEM SPIEL FORTZUFAHREN.",
    "\nBITTE LEGEN SIE DIE 'BATTALION WARS 2'\nGAME DISC EIN.\n",
    "DIESE GAME DISC KANN NICHT GELESEN\nWERDEN. BITTE LESEN SIE DIE\nBEDIENUNGSANLEITUNG DES\nNINTENDO GAMECUBE, UM WEITERE\nINFORMATIONEN ZU ERHALTEN.",
};

static const char* sFrenchMessages[6] = {
    "OK\n",
    "UNE ERREUR EST SURVENUE.   ETEIGNEZ LA\nCONSOLE ET R\xC9" "F\xC9REZ-VOUS AU MANUEL\nD'INSTRUCTIONS NINTENDO GAMECUBE\nPOUR DE PLUS AMPLES INFORMATIONS.\n",
    "\nVEUILLEZ INS\xC9RER LE DISQUE:\nBATTALION WARS 2.",
    "LE COUVERCLE EST OUVERT.\nPOUR CONTINUER \xC0 JOUER, VEUILLEZ FERMER\nLE COUVERCLE.",
    "\nVEUILLEZ INS\xC9RER LE DISQUE: BATTALION WARS 2.\n",
    "LA LECTURE DU DISQUE A \xC9" "CHOU\xC9.\nVEUILLEZ VOUS R\xC9" "F\xC9RER AU MANUEL\nD'INSTRUCTIONS NINTENDO GAMECUBE\nPOUR DE PLUS AMPLES INFORMATIONS.\n",
};
#endif

// Japanese, 256-byte Shift-JIS buffers
static char sJapaneseCoverOpen[0x100] = "ディスクカバーが開いています。\r\nゲームを続けるには\r\nディスクカバーを閉めてください。";
#if BUILD_VERSION >= BW2_JP
// JP: "Please insert the 'Totsugeki!! Famicom Wars VS' disc" (the title with VS)
static char sJapaneseInsertDisc[0x100] =
    "\x81u\x93\xCB\x8C\x82\x81I\x81I\x83t\x83@\x83~\x83R\x83\x93\x83" "E\x83H\x81[\x83Y\x82u\x82r\x81v\x82\xCC\r\n"
    "\x83" "f\x83" "B\x83X\x83N\x82\xF0\x83Z\x83" "b\x83g\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B";
#else
static char sJapaneseInsertDisc[0x100] = "「突撃！！ファミコンウォーズ」の\r\nディスクをセットしてください。";
#endif
static char sJapaneseUnreadable[0x100] = "ディスクが読めませんでした。\r\n詳しくは、本体の取扱説明書を\r\nお読みください。";
#if BUILD_VERSION >= BW2_JP
// JP: "An error occurred. Press the eject button, take the disc out, then turn the console OFF and follow its manual"
static char sJapaneseError[0x100] =
    "\x83G\x83\x89\x81[\x82\xAA\x94\xAD\x90\xB6\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81" "B\r\n"
    "\r\n"
    "\x83" "C\x83W\x83" "F\x83N\x83g\x83{\x83^\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC4\x83" "f\x83" "B\x83X\x83N\x82\xF0\x8E\xE6\x82\xE8\x8Fo\x82\xB5\x82\xC4\x82\xA9\x82\xE7\x81" "A\r\n"
    "\x96{\x91\xCC\x82\xCC\x93" "d\x8C\xB9\x82\xF0\x82n\x82" "e\x82" "e\x82\xC9\x82\xB5\x82\xC4\x81" "A\x96{\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xCC\x8Ew\x8E\xA6\x82\xC9\r\n"
    "\x8F]\x82\xC1\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81" "B";
#else
static char sJapaneseError[0x100] = "エラーが発生しました。\r\n本体のパワーボタンを押して電源を\r\nＯＦＦにし、本体の取扱説明書の指示に\r\n従ってください。";
#endif

cDiscErrorScreen* gDiscErrorScreen;         // the instance (sDiscErrorScreen)
static u8 sRunning;                 // update() is running
static u32 sSpeakerRetries;         // times the speaker was asked again (onSpeakerControlled)
static char sJapaneseOk[4];         // first Japanese message, never filled

static const char* sJapaneseMessages[6] = {
    sJapaneseOk, sJapaneseError, sJapaneseInsertDisc, sJapaneseCoverOpen, sJapaneseInsertDisc, sJapaneseUnreadable,
};

// indexed by getLanguageIndex(): English, French, German, Spanish, Italian, Japanese
static sLanguageText sLanguageTexts[6] = {
    {0, sEnglishMessages}, {0, sFrenchMessages}, {0, sGermanMessages},
    {0, sSpanishMessages}, {0, sItalianMessages}, {1, sJapaneseMessages},
};

// volatile: the DVDCheckDiskAsync callback writes it while update() polls
static volatile s32 sDiskCheckResult = -2;  // last DVDCheckDiskAsync: 0 no disc, 1 disc, -1 asked, -2 not asked
static s32 sLastStatus = 100000;            // the status update() returned last

static cDiscErrorScreen sDiscErrorScreen;     // constructed by the static initialiser
static GXTexObj sIconTexObj;
static DVDCommandBlock sDiskCheckBlock;

// Callback of DVDCheckDiskAsync: keeps the result.
void cDiscErrorScreen::onDiskChecked(s32 result, DVDCommandBlock*) {
    sDiskCheckResult = result;
}

// Callback of WPADControlSpeaker: asks again (up to three times) when the controller was busy.
void cDiscErrorScreen::onSpeakerControlled(s32 channel, s32 result) {
    if (sRunning) {
        return;
    }
    if (result == 0) {
        sSpeakerRetries = 0;
        return;
    }
    // WPAD_ERR_TRANSFER (-3) or WPAD_ERR_BUSY (-2)
    if (result == -3 || result == -2) {
        if (sSpeakerRetries < 3) {
            sSpeakerRetries++;
            WPADControlSpeaker(channel, 3, onSpeakerControlled);
        }
    }
}

cDiscErrorScreen::cDiscErrorScreen() {
    mpStatusCallback = 0;
    mLanguage = -1;
    mHoldClock = 0;
    mpFontData = 0;
    gDiscErrorScreen = this;
}

cDiscErrorScreen::~cDiscErrorScreen() {
    gDiscErrorScreen = 0;
    mLanguage = -1;
    mpStatusCallback = 0;
}

const sLanguageText* cDiscErrorScreen::getLanguageText() const {
    return &sLanguageTexts[mLanguage != -1 ? mLanguage : getLanguageIndex()];
}

void cDiscErrorScreen::showStatus(s32 status) {
    if (mpStatusCallback) {
        mpStatusCallback(status);
    }
    gxWaitForDrawDone();
    cViewer* savedView = gCurrentView;
    frameBegin();
    cViewer* screen = viewGetFreelist()->mpView;
    viewMakeCurrent(screen);
    viewSetClearColour(screen, kColourByteBlack);
    screenDrawDriveStatusPicture(this, status);
    viewClearCurrent(screen);
    frameDrawFinish();
    frameEnd();
    gCurrentView = savedView;
}

// Services the drive until it is fine: while the disc is missing, the cover open or the drive failed, shows the message
// and the spinner every frame. Returns the drive status.
// The speaker flag is kept per Wii Remote, and the game drives one: a one-element array walked by one-trip loops.
enum { kWiiRemotes = 1 };

s32 cDiscErrorScreen::update() {
    static s32 sShownStatus = 1000;
    if (sRunning) {
        return sLastStatus;
    }
    if (GXGetCurrentGXThread() != OSGetCurrentThread()) {
        return sLastStatus;
    }
    sDiskCheckResult = -2;
    sRunning = 1;
    bool speakerWasOn[kWiiRemotes];
    for (int chan = 0; chan < kWiiRemotes; chan++) {
        speakerWasOn[chan] = false;
    }
    bool shown = false;
    bool coverOpened = false;
    bool waiting = true;
    int volume = -1;
    openingBannerReadIfDue();
    s32 status = DVDGetDriveStatus();
    bool firstFrame = true;
    while (waiting) {
        switch (status) {
        case 5:     // cover open
            coverOpened = true;
        case 4:     // no disc
        case 6:     // wrong disc
        case 11:    // disc error
            if (gHomeMenuUp) {
                sRunning = 0;
                return sLastStatus;
            }
        case -1:    // fatal error
            sShownStatus = status;
            shown = true;
            mHoldClock = 1;
            if (gMoviePlayer) {
                gMoviePlayer->suspend();
            }
            showStatus(status);
            if (status == -1) {
                gResetHandler->mbEnabled = 0;
            }
            break;
        case 2:     // waiting
            if (gHomeMenuUp) {
                sRunning = 0;
                return sLastStatus;
            }
            if (sShownStatus != 1000) {
                shown = true;
                if (gMoviePlayer) {
                    gMoviePlayer->suspend();
                }
                showStatus(sShownStatus);
            } else {
                waiting = false;
            }
            break;
        case 1:     // busy
            if (!gHomeMenuUp) {
                DVDCheckDiskAsync(&sDiskCheckBlock, onDiskChecked);
                if (sDiskCheckResult == 0) {
                    shown = true;
                }
            }
        default:
            waiting = false;
            break;
        }
        if (shown && firstFrame) {
            if (gAudioPlayer) {
                volume = gAudioPlayer->pushPauseAll();
            }
            soundStartFadeOut(1);
            soundUpdateThunk();
            gControllerTable.resetStates();
            if (gWiiRemoteLibraryUp) {
                for (int chan = 0; chan < kWiiRemotes; chan++) {
                    speakerWasOn[chan] = WPADIsSpeakerEnabled(chan) != 0;
                    if (speakerWasOn[chan]) {
                        WPADControlSpeaker(chan, 2, 0);
                    }
                }
            }
            firstFrame = false;
        }
        if (shown && !waiting) {
            if (sDiskCheckResult == -2) {
                sDiskCheckResult = -1;
                DVDCheckDiskAsync(&sDiskCheckBlock, onDiskChecked);
            }
            if (sDiskCheckResult != 1) {
                if (sDiskCheckResult == 0 && status == 0) {
                    openingBannerStartRead();
                }
                waiting = true;
                drawSpinner();
                if (sDiskCheckResult != -1) {
                    sDiskCheckResult = -1;
                    DVDCheckDiskAsync(&sDiskCheckBlock, onDiskChecked);
                }
            }
        }
        if (waiting) {
            status = DVDGetDriveStatus();
        } else {
            soundCancelFadeOut();
        }
        if (resetIsMainThread(gResetHandler) && shown) {
            if (status != -1) {
                resetUpdate(gResetHandler);
            } else {
                gResetHandler->mbPowerOffAllowed = 0;
            }
        }
    }
    if (shown) {
        if (coverOpened) {
            openingBannerStartRead();
        }
        videoEndFrame();
        cStreamedAudioPlayerBase* audio = gAudioPlayer;
        if (audio) {
            audio->setValue((u32)(1.0f / (gVideoFrameSeconds * (f32)gRetracesPerFrame)));
        }
        if (gAudioPlayer) {
            gAudioPlayer->removePausedState((s8)volume);
        }
        if (gMoviePlayer) {
            gMoviePlayer->restartSuspendTimer();
        }
        if (sLastStatus != status) {
            sLastStatus = status;
        }
        sRunning = 0;
        sSpeakerRetries = 0;
        for (int chan = 0; chan < kWiiRemotes; chan++) {
            if (speakerWasOn[chan]) {
                WPADControlSpeaker(chan, 3, onSpeakerControlled);
            }
        }
        return status;
    }
    if (sLastStatus != status) {
        sLastStatus = status;
    }
    sRunning = 0;
    return status;
}

extern "C" void discIconInitTexObj() {
    GXInitTexObj(&sIconTexObj, (void*)sDiscIcon, 0x30, 0x30, GX_TF_CMPR, GX_CLAMP, GX_CLAMP, 0);
}

static inline sVec2 operator+(const sVec2& a, const sVec2& b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 operator-(const sVec2& a, const sVec2& b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

void cDiscErrorScreen::drawSpinner() {
    gxWaitForDrawDone();
    cViewer* savedView = gCurrentView;
    frameBegin();
    cViewer* screen = viewGetFreelist()->mpView;
    viewMakeCurrent(screen);
    viewSetClearColour(screen, kColourByteBlack);
    textureLoadDummyInSlot(0);
    tevSetUpSingleStage();
    drawStateSetDepthUpdate(0);
    drawStateSetDepthTest(0);
    drawStateSetBlendMode(1);
    tevStageSetInputsForMode(0, 0);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_8_8);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_8_8);

    // dim the screen
    s16 topLeft[2];
    s16 bottomRight[2];
    sUV16 uvOrigin = {0, 0};
    sUV16 uvSize = {1, 1};
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    screenGetCorners(topLeft, bottomRight);
    setTevColorIn(15, 12, 15, 15);
    setTevAlphaIn(7, 7, 7, 5);
    draw2dTexturedBoxS16(topLeft, bottomRight, (u16)(gDrawLayerCount - 1), &uvOrigin, &uvSize, &colour);

    // the icon, one turn every 500 ms
    sVec2 center;
    f32 height = (f32)(bottomRight[1] - topLeft[1]);
    f32 width = (f32)(bottomRight[0] - topLeft[0]);
    center.x = width / 2.0f + (f32)topLeft[0];
    center.y = height / 2.0f + (f32)topLeft[1];
    u32 phase = (u32)(OSTicksToMilliseconds(OSGetTime()) % 500);
    static f32 sqrtTwo = (f32)sqrt(2.0);
    f32 cosine = mathCosine(6.2831855f * (f32)phase / 500.0f);
    f32 sine = mathSine(6.2831855f * (f32)phase / 500.0f);
    f32 radius = kPlayerFlashOffsetX * sqrtTwo;
    sVec2 right;
    right.x = cosine * radius;
    right.y = sine * radius;
    sVec2 up;
    up.x = sine * radius;
    up.y = -(cosine * radius);
    sVec2 corner[4] = {center + right, center + up, center - right, center - up};
    GXLoadTexObj(&sIconTexObj, GX_TEXMAP0);
    if (gGraphicsState.mTexCoordGen[0] != 0x01F47841) {
        gGraphicsState.mTexCoordGen[0] = 0x01F47841;
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, 0, 0x7D);
    }
    setTevColorIn(15, 15, 15, 8);
    setTevAlphaIn(7, 7, 7, 5);
    static const sVec2 uv[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
    draw2dTexturedQuad(&corner[0], &corner[1], &corner[2], &corner[3], &uv[0], &uv[1], &uv[2], &uv[3],
                (u16)(gDrawLayerCount - 1), &colour);
    textureClearBoundSlots();
    spriteResetDrawState();
    viewClearCurrent(screen);
    frameDrawFinish();
    frameEnd();
    gCurrentView = savedView;
}

