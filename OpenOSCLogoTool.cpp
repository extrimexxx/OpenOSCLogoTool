#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <commdlg.h>
#include <wincodec.h>
#include <d2d1.h>
#include <windowsx.h>
#include <shellapi.h>
#include <wrl/client.h>
#include <zlib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

using Microsoft::WRL::ComPtr;

namespace {
constexpr int kOutW = 320;
constexpr int kOutH = 240;
constexpr int kPreviewW = 640;
constexpr int kPreviewH = 480;
constexpr int kIdOpen = 1001;
constexpr int kIdSave = 1002;
constexpr int kIdMode = 1003;
constexpr int kIdReset = 1004;
constexpr int kIdPreview = 1005;
constexpr int kIdCompression = 1006;
constexpr int kIdAppIcon = 101;
constexpr int kIdLanguageLabel = 1008;
constexpr int kIdLanguage = 1007;
constexpr int kIdOutputFormat = 1009;

enum class UiLanguage { Russian, English };
enum class OutputFormat { LogoPng = 0, BootRgb = 1 };
UiLanguage g_language = UiLanguage::English;
OutputFormat g_outputFormat = OutputFormat::LogoPng;

struct UiStrings {
    const wchar_t* appName;
    const wchar_t* windowTitlePng;
    const wchar_t* windowTitleBootRgb;
    const wchar_t* openButton;
    const wchar_t* noFile;
    const wchar_t* processingLabel;
    const wchar_t* modeFill;
    const wchar_t* modeFit;
    const wchar_t* resetButton;
    const wchar_t* instruction1;
    const wchar_t* instruction2;
    const wchar_t* formatPng;
    const wchar_t* formatBootRgb;
    const wchar_t* saveButtonPng;
    const wchar_t* saveButtonBootRgb;
    const wchar_t* outputTitlePng;
    const wchar_t* outputTitleBootRgb;
    const wchar_t* outputParamsPng;
    const wchar_t* outputParamsBootRgb;
    const wchar_t* formatHelp;
    const wchar_t* compressionLabel;
    const wchar_t* compressionFast;
    const wchar_t* compressionBalanced;
    const wchar_t* compressionMax;
    const wchar_t* languageLabel;
    const wchar_t* languageRussian;
    const wchar_t* languageEnglish;
    const wchar_t* statusEmptyFormat;
    const wchar_t* statusLoadedFormat;
    const wchar_t* statusEmptyBootRgb;
    const wchar_t* statusLoadedBootRgbFormat;
    const wchar_t* previewHint;
    const wchar_t* openFilter;
    const wchar_t* openDialogTitle;
    const wchar_t* openErrorFormat;
    const wchar_t* dropErrorTitle;
    const wchar_t* dropErrorFormat;
    const wchar_t* dropMultipleFiles;
    const wchar_t* noImageToSave;
    const wchar_t* saveFilter;
    const wchar_t* saveDialogTitle;
    const wchar_t* saveBootRgbFilter;
    const wchar_t* saveBootRgbDialogTitle;
    const wchar_t* saveErrorTitle;
    const wchar_t* saveSuccessFormat;
    const wchar_t* zlibInputError;
    const wchar_t* zlibInitError;
    const wchar_t* zlibBoundError;
    const wchar_t* zlibCompressError;
    const wchar_t* zlibHeaderError;
    const wchar_t* noPreparedImageError;
    const wchar_t* createFileError;
    const wchar_t* writeFileError;
    const wchar_t* flushFileError;
    const wchar_t* closeFileError;
    const wchar_t* comInitError;
    const wchar_t* wicInitError;
    const wchar_t* d2dInitWarning;
    const wchar_t* previewClassError;
    const wchar_t* mainClassError;
    const wchar_t* mainWindowError;
};

const UiStrings& S() {
    static const UiStrings ru{
        L"OpenOSC Logo Tool",
        L"OpenOSC Logo Tool — PNG 320×240",
        L"OpenOSC Logo Tool — BOOT.RGB 320×240",
        L"Открыть изображение…",
        L"Файл не выбран",
        L"Обработка:",
        L"Заполнить кадр (обрезать лишнее)",
        L"Вписать целиком (чёрные поля)",
        L"Сбросить кадр",
        L"В режиме кадрирования: перетаскивайте изображение мышью; колесо — масштаб.",
        L"Файл можно перетащить в область предпросмотра.",
        L"logo.png",
        L"BOOT.RGB",
        L"Сохранить logo.png",
        L"Сохранить BOOT.RGB",
        L"Параметры выходного PNG",
        L"Параметры выходного BOOT.RGB",
        L"320 × 240 RGB24 | Bicubic\nБез Alpha | без Interlace\nDEFLATE: windowBits = 11\nОкно 2 КиБ | PNG filter None",
        L"320 × 240 RGB565 | Bicubic\nЗаголовок: OSCRGB1 (16 Б)\nCRC32 по пикселям (LE)\nБез сжатия | 150,0 КиБ",
        L"WIC: PNG, JPEG, BMP, GIF, TIFF, ICO и другие.",
        L"Уровень сжатия Zlib:",
        L"Быстрое (1)",
        L"Сбалансированное (6)",
        L"Максимальное (9)",
        L"Язык / Language:",
        L"Русский (RU)",
        L"English (EN)",
        L"PNG 320×240 RGB24 | Zlib 2 КиБ | L%d",
        L"%u×%u → 320×240 RGB24 | Zlib L%d",
        L"BOOT.RGB 320×240 RGB565 | OSCRGB1 | 150 КиБ",
        L"%u×%u → 320×240 RGB565 | BOOT.RGB",
        L"Нажмите «Открыть изображение» или\nперетащите файл сюда",
        L"Изображения (*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.ico;*.wdp)\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.ico;*.wdp\0Все файлы (*.*)\0*.*\0\0",
        L"Открыть изображение",
        L"Не удалось открыть изображение.\nКод ошибки: 0x%08X",
        L"Не удалось открыть перетаскиваемый файл",
        L"Этот файл не является поддерживаемым изображением или не может быть прочитан.\nКод ошибки: 0x%08X\n\nПоддерживаемые типы зависят от установленных WIC-кодеков (например, PNG, JPEG, BMP, GIF, TIFF, ICO и WDP).",
        L"Перетаскивайте по одному файлу. Для загрузки нескольких изображений используйте кнопку «Открыть изображение» по очереди.",
        L"Сначала откройте изображение.",
        L"PNG для OpenOSC (*.png)\0*.png\0\0",
        L"Сохранить совместимый logo.png",
        L"BOOT.RGB для OpenOSC (*.rgb)\0*.rgb\0Все файлы (*.*)\0*.*\0\0",
        L"Сохранить совместимый BOOT.RGB",
        L"Ошибка сохранения",
        L"Файл успешно сохранён.\n\n320 × 240\nРазмер: %.1f КБ",
        L"Недопустимый размер данных для Zlib.",
        L"Не удалось инициализировать Zlib.",
        L"Слишком большой результат сжатия Zlib.",
        L"Ошибка при сжатии PNG-данных алгоритмом DEFLATE.",
        L"Zlib сформировал заголовок с неподходящим размером окна.",
        L"Нет подготовленного изображения.",
        L"Не удалось создать файл. Проверьте путь и права записи.",
        L"Ошибка при записи файла.",
        L"Не удалось завершить запись файла.",
        L"Не удалось закрыть сохранённый файл.",
        L"Не удалось инициализировать COM.",
        L"Не удалось создать Windows Imaging Component (WIC).",
        L"Не удалось создать Direct2D. Предпросмотр будет работать через GDI.",
        L"Не удалось зарегистрировать класс окна предпросмотра.",
        L"Не удалось зарегистрировать главное окно.",
        L"Не удалось создать главное окно."
    };
    static const UiStrings en{
        L"OpenOSC Logo Tool",
        L"OpenOSC Logo Tool — PNG 320×240",
        L"OpenOSC Logo Tool — BOOT.RGB 320×240",
        L"Open image…",
        L"No file selected",
        L"Mode:",
        L"Fill frame (crop excess)",
        L"Fit entire image (black bars)",
        L"Reset crop",
        L"In Fill mode: drag the image to position it; use the mouse wheel to zoom.",
        L"You can drop an image onto the preview.",
        L"logo.png",
        L"BOOT.RGB",
        L"Save logo.png",
        L"Save BOOT.RGB",
        L"Output PNG settings",
        L"Output BOOT.RGB settings",
        L"320 × 240 RGB24 | Bicubic\nNo alpha | no interlace\nDEFLATE: windowBits = 11\n2 KiB window | PNG filter None",
        L"320 × 240 RGB565 | Bicubic\nHeader: OSCRGB1 (16 B)\nPixel CRC32 (little-endian)\nUncompressed | 150.0 KiB",
        L"WIC: PNG, JPEG, BMP, GIF, TIFF, ICO and more.",
        L"Zlib compression:",
        L"Fast (1)",
        L"Balanced (6)",
        L"Maximum (9)",
        L"Язык / Language:",
        L"Русский (RU)",
        L"English (EN)",
        L"PNG 320×240 RGB24 | Zlib 2 KiB | L%d",
        L"%u×%u → 320×240 RGB24 | Zlib L%d",
        L"BOOT.RGB 320×240 RGB565 | OSCRGB1 | 150 KiB",
        L"%u×%u → 320×240 RGB565 | BOOT.RGB",
        L"Click “Open image” or\ndrop a file here",
        L"Images (*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.ico;*.wdp)\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.ico;*.wdp\0All files (*.*)\0*.*\0\0",
        L"Open image",
        L"Could not open the image.\nError code: 0x%08X",
        L"Could not open the dropped file",
        L"This file is not a supported image or could not be decoded.\nError code: 0x%08X\n\nSupported types depend on the installed WIC codecs (for example, PNG, JPEG, BMP, GIF, TIFF, ICO and WDP).",
        L"Drop one file at a time. To load multiple images, use the “Open image” button for each file.",
        L"Please open an image first.",
        L"OpenOSC PNG (*.png)\0*.png\0\0",
        L"Save compatible logo.png",
        L"OpenOSC BOOT.RGB (*.rgb)\0*.rgb\0All files (*.*)\0*.*\0\0",
        L"Save compatible BOOT.RGB",
        L"Save error",
        L"File saved successfully.\n\n320 × 240\nSize: %.1f KB",
        L"Invalid data size for Zlib.",
        L"Could not initialize Zlib.",
        L"Zlib output is too large.",
        L"Failed to compress PNG data with DEFLATE.",
        L"Zlib produced a header with an unsupported window size.",
        L"There is no prepared image.",
        L"Could not create the file. Check the path and write permissions.",
        L"An error occurred while writing the file.",
        L"Could not flush the file to disk.",
        L"Could not close the saved file.",
        L"Could not initialize COM.",
        L"Could not create Windows Imaging Component (WIC).",
        L"Could not create Direct2D. The preview will use GDI instead.",
        L"Could not register the preview window class.",
        L"Could not register the main window class.",
        L"Could not create the main window."
    };
    return g_language == UiLanguage::Russian ? ru : en;
}

UiLanguage DetectUserLanguage() {
    // Follow the current user's Windows display language. Non-Russian users get English.
    const LANGID language = GetUserDefaultUILanguage();
    return PRIMARYLANGID(language) == LANG_RUSSIAN
        ? UiLanguage::Russian : UiLanguage::English;
}

constexpr wchar_t kPreviewClass[] = L"OpenOSCLogoPreview";
constexpr wchar_t kMainClass[] = L"OpenOSCLogoToolMain";

ComPtr<IWICImagingFactory> g_wic;
ComPtr<ID2D1Factory> g_d2dFactory;
ComPtr<ID2D1HwndRenderTarget> g_previewTarget;
ComPtr<ID2D1Bitmap> g_sourceBitmap;
HICON g_appIconSmall = nullptr;

HWND g_mainWnd = nullptr;
HWND g_previewWnd = nullptr;
HWND g_fileLabel = nullptr;
HWND g_statusLabel = nullptr;
HWND g_modeCombo = nullptr;
HWND g_formatCombo = nullptr;
HWND g_compressionCombo = nullptr;
HWND g_languageLabel = nullptr;
HWND g_languageCombo = nullptr;
HFONT g_font = nullptr;
UINT g_dpi = 96;

// All child controls receive the same DPI-scaled UI font.
std::vector<HWND> g_controls;
bool g_controlsCreated = false;

HWND g_openButton = nullptr;
HWND g_resetButton = nullptr;
HWND g_saveButton = nullptr;
HWND g_instructionLabel = nullptr;
HWND g_instructionLabel2 = nullptr;
HWND g_processLabel = nullptr;
HWND g_outputTitle = nullptr;
HWND g_outputParams = nullptr;
HWND g_formatHelp = nullptr;
HWND g_compressionLabel = nullptr;

// Source is top-down BGRA, with transparency composited over black.
std::vector<uint8_t> g_source;
UINT g_sourceW = 0;
UINT g_sourceH = 0;
std::vector<uint8_t> g_preview(static_cast<size_t>(kOutW) * kOutH * 4, 0);
std::wstring g_loadedPath;

// mode 0: Fill/crop; mode 1: Fit/letterbox.
int g_mode = 0;
int g_compressionLevel = 6; // Balanced default; selectable levels: 1, 6, 9.
double g_panX = 0.5;
double g_panY = 0.5;
double g_zoom = 1.0;
bool g_dragging = false;
POINT g_dragStart{};
double g_dragPanX = 0.5;
double g_dragPanY = 0.5;

void SetControlFont(HWND control) {
    if (control && g_font) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
}

void UpdateStatus() {
    if (!g_statusLabel) return;
    wchar_t text[512]{};
    if (g_outputFormat == OutputFormat::BootRgb) {
        if (g_source.empty()) {
            wcscpy_s(text, S().statusEmptyBootRgb);
        } else {
            swprintf_s(text, S().statusLoadedBootRgbFormat, g_sourceW, g_sourceH);
        }
    } else {
        if (g_source.empty()) {
            swprintf_s(text, S().statusEmptyFormat, g_compressionLevel);
        } else {
            swprintf_s(text, S().statusLoadedFormat,
                g_sourceW, g_sourceH, g_compressionLevel);
        }
    }
    SetWindowTextW(g_statusLabel, text);
}

void UpdateOutputFormatUi() {
    const UiStrings& ui = S();
    const bool isBootRgb = (g_outputFormat == OutputFormat::BootRgb);
    if (g_mainWnd) SetWindowTextW(g_mainWnd, isBootRgb ? ui.windowTitleBootRgb : ui.windowTitlePng);
    if (g_saveButton) SetWindowTextW(g_saveButton, isBootRgb ? ui.saveButtonBootRgb : ui.saveButtonPng);
    if (g_outputTitle) SetWindowTextW(g_outputTitle, isBootRgb ? ui.outputTitleBootRgb : ui.outputTitlePng);
    if (g_outputParams) SetWindowTextW(g_outputParams, isBootRgb ? ui.outputParamsBootRgb : ui.outputParamsPng);
    if (g_compressionLabel) EnableWindow(g_compressionLabel, isBootRgb ? FALSE : TRUE);
    if (g_compressionCombo) EnableWindow(g_compressionCombo, isBootRgb ? FALSE : TRUE);
    UpdateStatus();
}

void ApplyLanguage() {
    const UiStrings& ui = S();
    if (g_openButton) SetWindowTextW(g_openButton, ui.openButton);
    if (g_fileLabel) SetWindowTextW(g_fileLabel,
        g_loadedPath.empty() ? ui.noFile : g_loadedPath.c_str());
    if (g_processLabel) SetWindowTextW(g_processLabel, ui.processingLabel);
    if (g_resetButton) SetWindowTextW(g_resetButton, ui.resetButton);
    if (g_instructionLabel) SetWindowTextW(g_instructionLabel, ui.instruction1);
    if (g_instructionLabel2) SetWindowTextW(g_instructionLabel2, ui.instruction2);
    if (g_formatHelp) SetWindowTextW(g_formatHelp, ui.formatHelp);
    if (g_compressionLabel) SetWindowTextW(g_compressionLabel, ui.compressionLabel);
    if (g_languageLabel) SetWindowTextW(g_languageLabel, ui.languageLabel);

    if (g_modeCombo) {
        SendMessageW(g_modeCombo, CB_RESETCONTENT, 0, 0);
        SendMessageW(g_modeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.modeFill));
        SendMessageW(g_modeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.modeFit));
        SendMessageW(g_modeCombo, CB_SETCURSEL, g_mode, 0);
    }
    if (g_formatCombo) {
        SendMessageW(g_formatCombo, CB_RESETCONTENT, 0, 0);
        SendMessageW(g_formatCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.formatPng));
        SendMessageW(g_formatCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.formatBootRgb));
        SendMessageW(g_formatCombo, CB_SETCURSEL, static_cast<int>(g_outputFormat), 0);
    }
    if (g_compressionCombo) {
        SendMessageW(g_compressionCombo, CB_RESETCONTENT, 0, 0);
        SendMessageW(g_compressionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.compressionFast));
        SendMessageW(g_compressionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.compressionBalanced));
        SendMessageW(g_compressionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.compressionMax));
        const int compressionIndex = g_compressionLevel == 1 ? 0 : (g_compressionLevel == 9 ? 2 : 1);
        SendMessageW(g_compressionCombo, CB_SETCURSEL, compressionIndex, 0);
    }
    if (g_languageCombo) {
        SendMessageW(g_languageCombo, CB_RESETCONTENT, 0, 0);
        SendMessageW(g_languageCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.languageRussian));
        SendMessageW(g_languageCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ui.languageEnglish));
        SendMessageW(g_languageCombo, CB_SETCURSEL,
            g_language == UiLanguage::Russian ? 0 : 1, 0);
    }

    UpdateOutputFormatUi();
    if (g_previewWnd) InvalidateRect(g_previewWnd, nullptr, FALSE);
}

// Bicubic Catmull-Rom reconstruction kernel (Keys cubic convolution, a = -0.5).
// Compared with Lanczos, it has compact support and avoids the wider sinc ringing.
inline double CubicKernel(double x) {
    x = std::abs(x);
    constexpr double a = -0.5;
    if (x < 1.0) {
        return ((a + 2.0) * x - (a + 3.0)) * x * x + 1.0;
    }
    if (x < 2.0) {
        return (((a * x - 5.0 * a) * x + 8.0 * a) * x - 4.0 * a);
    }
    return 0.0;
}

struct ResampleTap {
    int index;
    double weight;
};

// Build normalized one-dimensional filter taps. When reducing an image, the
// kernel is widened by 1/scale, which provides low-pass filtering and greatly
// reduces aliasing. Edge coordinates are clamped to the nearest source pixel.
std::vector<ResampleTap> BuildCubicTaps(double center, double scale, UINT sourceSize) {
    std::vector<ResampleTap> taps;
    if (sourceSize == 0) return taps;

    const double filterScale = std::min(1.0, std::max(scale, 1e-9));
    const double support = 2.0 / filterScale;
    const int first = static_cast<int>(std::ceil(center - support));
    const int last = static_cast<int>(std::floor(center + support));
    const int maxIndex = static_cast<int>(sourceSize) - 1;

    if (last >= first) {
        taps.reserve(static_cast<size_t>(last - first + 1));
        for (int i = first; i <= last; ++i) {
            const double weight = CubicKernel((center - i) * filterScale) * filterScale;
            if (std::abs(weight) < 1e-15) continue;
            const int clampedIndex = std::clamp(i, 0, maxIndex);
            taps.push_back({clampedIndex, weight});
        }
    }

    double weightSum = 0.0;
    for (const auto& tap : taps) weightSum += tap.weight;
    if (std::abs(weightSum) < 1e-12) {
        taps.clear();
        const int nearest = std::clamp(static_cast<int>(std::floor(center + 0.5)), 0, maxIndex);
        taps.push_back({nearest, 1.0});
        return taps;
    }

    for (auto& tap : taps) tap.weight /= weightSum;
    return taps;
}

inline uint8_t ToByte(double value) {
    value = std::clamp(value, 0.0, 255.0);
    return static_cast<uint8_t>(value + 0.5);
}

// Interactive preview is rendered directly from the original BGRA image by Direct2D.
// No CPU resampling is performed while dragging or using the mouse wheel.
void RenderPreview() {
    if (g_previewWnd) InvalidateRect(g_previewWnd, nullptr, FALSE);
}

void RenderFinalOutput() {
    std::fill(g_preview.begin(), g_preview.end(), 0);
    for (size_t i = 3; i < g_preview.size(); i += 4) g_preview[i] = 255;
    if (g_source.empty() || !g_sourceW || !g_sourceH) return;

    double scale = 1.0;
    double offsetX = 0.0;
    double offsetY = 0.0;
    double cropLeft = 0.0;
    double cropTop = 0.0;

    if (g_mode == 0) {
        scale = std::max(static_cast<double>(kOutW) / g_sourceW,
                         static_cast<double>(kOutH) / g_sourceH) * g_zoom;
        const double cropW = kOutW / scale;
        const double cropH = kOutH / scale;
        const double maxLeft = std::max(0.0, static_cast<double>(g_sourceW) - cropW);
        const double maxTop = std::max(0.0, static_cast<double>(g_sourceH) - cropH);
        cropLeft = maxLeft * g_panX;
        cropTop = maxTop * g_panY;
    } else {
        scale = std::min(static_cast<double>(kOutW) / g_sourceW,
                         static_cast<double>(kOutH) / g_sourceH);
        const double drawW = g_sourceW * scale;
        const double drawH = g_sourceH * scale;
        offsetX = (kOutW - drawW) * 0.5;
        offsetY = (kOutH - drawH) * 0.5;
    }

    // Precompute the separable X/Y filter weights once per destination coordinate.
    // This avoids recalculating cubic polynomials for every color channel.
    std::array<std::vector<ResampleTap>, kOutW> xTaps;
    std::array<std::vector<ResampleTap>, kOutH> yTaps;
    std::array<bool, kOutW> validX{};
    std::array<bool, kOutH> validY{};

    for (int x = 0; x < kOutW; ++x) {
        double sx = 0.0;
        if (g_mode == 0) {
            sx = cropLeft + (x + 0.5) / scale - 0.5;
        } else {
            const double pixelCenter = x + 0.5;
            const double drawW = g_sourceW * scale;
            if (pixelCenter < offsetX || pixelCenter >= offsetX + drawW) continue;
            sx = (pixelCenter - offsetX) / scale - 0.5;
        }
        xTaps[x] = BuildCubicTaps(sx, scale, g_sourceW);
        validX[x] = !xTaps[x].empty();
    }

    for (int y = 0; y < kOutH; ++y) {
        double sy = 0.0;
        if (g_mode == 0) {
            sy = cropTop + (y + 0.5) / scale - 0.5;
        } else {
            const double pixelCenter = y + 0.5;
            const double drawH = g_sourceH * scale;
            if (pixelCenter < offsetY || pixelCenter >= offsetY + drawH) continue;
            sy = (pixelCenter - offsetY) / scale - 0.5;
        }
        yTaps[y] = BuildCubicTaps(sy, scale, g_sourceH);
        validY[y] = !yTaps[y].empty();
    }

    for (int y = 0; y < kOutH; ++y) {
        if (!validY[y]) continue; // Letterbox rows remain black.
        const auto& verticalTaps = yTaps[y];
        for (int x = 0; x < kOutW; ++x) {
            if (!validX[x]) continue; // Letterbox columns remain black.
            const auto& horizontalTaps = xTaps[x];

            double blue = 0.0;
            double green = 0.0;
            double red = 0.0;
            for (const auto& ty : verticalTaps) {
                const size_t sourceRow = static_cast<size_t>(ty.index) * g_sourceW;
                for (const auto& tx : horizontalTaps) {
                    const double weight = ty.weight * tx.weight;
                    const size_t sourcePixel = (sourceRow + static_cast<size_t>(tx.index)) * 4;
                    blue += static_cast<double>(g_source[sourcePixel + 0]) * weight;
                    green += static_cast<double>(g_source[sourcePixel + 1]) * weight;
                    red += static_cast<double>(g_source[sourcePixel + 2]) * weight;
                }
            }

            const size_t dst = (static_cast<size_t>(y) * kOutW + x) * 4;
            g_preview[dst + 0] = ToByte(blue);
            g_preview[dst + 1] = ToByte(green);
            g_preview[dst + 2] = ToByte(red);
            g_preview[dst + 3] = 255;
        }
    }
}

HRESULT LoadImageWic(const std::wstring& path) {
    if (!g_wic) return E_FAIL;

    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr = g_wic->CreateDecoderFromFilename(
        path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr)) return hr;

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, &frame); // First frame for animated formats.
    if (FAILED(hr)) return hr;

    UINT width = 0, height = 0;
    hr = frame->GetSize(&width, &height);
    if (FAILED(hr) || !width || !height) return FAILED(hr) ? hr : E_FAIL;

    const uint64_t pixelCount = static_cast<uint64_t>(width) * height;
    if (pixelCount > 100000000ULL || pixelCount > (std::numeric_limits<size_t>::max() / 4))
        return E_OUTOFMEMORY;

    ComPtr<IWICFormatConverter> converter;
    hr = g_wic->CreateFormatConverter(&converter);
    if (FAILED(hr)) return hr;
    hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) return hr;

    const UINT stride = width * 4;
    const UINT bufferSize = stride * height;
    std::vector<uint8_t> pixels(static_cast<size_t>(bufferSize));
    hr = converter->CopyPixels(nullptr, stride, bufferSize, pixels.data());
    if (FAILED(hr)) return hr;

    // OpenOSC logo is RGB without alpha. Composite transparent source pixels over black.
    for (size_t i = 0; i < pixels.size(); i += 4) {
        const unsigned a = pixels[i + 3];
        pixels[i + 0] = static_cast<uint8_t>((pixels[i + 0] * a + 127) / 255);
        pixels[i + 1] = static_cast<uint8_t>((pixels[i + 1] * a + 127) / 255);
        pixels[i + 2] = static_cast<uint8_t>((pixels[i + 2] * a + 127) / 255);
        pixels[i + 3] = 255;
    }

    g_source = std::move(pixels);
    g_sourceW = width;
    g_sourceH = height;
    g_sourceBitmap.Reset(); // Bitmap belongs to the D2D render target/device.
    g_loadedPath = path;
    g_panX = 0.5;
    g_panY = 0.5;
    g_zoom = 1.0;
    g_mode = 0;
    if (g_modeCombo) SendMessageW(g_modeCombo, CB_SETCURSEL, 0, 0);
    if (g_fileLabel) SetWindowTextW(g_fileLabel, path.c_str());
    UpdateStatus();
    RenderPreview();
    return S_OK;
}

uint32_t Crc32(const uint8_t* data, size_t size) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

bool CompressZlibWindow11(
    const std::vector<uint8_t>& input,
    std::vector<uint8_t>& output,
    int compressionLevel,
    std::wstring& error) {

    if (input.empty() || input.size() > std::numeric_limits<uInt>::max()) {
        error = S().zlibInputError;
        return false;
    }

    z_stream stream{};
    const int initResult = deflateInit2(
        &stream,
        compressionLevel,
        Z_DEFLATED,
        11,                 // windowBits: 2 KiB, required by OpenOSC.
        8,                  // memLevel: good compression ratio on a PC.
        Z_DEFAULT_STRATEGY);

    if (initResult != Z_OK) {
        error = S().zlibInitError;
        return false;
    }

    const uLong bound = deflateBound(&stream, static_cast<uLong>(input.size()));
    if (bound == 0 || bound > std::numeric_limits<uInt>::max()) {
        deflateEnd(&stream);
        error = S().zlibBoundError;
        return false;
    }

    output.resize(static_cast<size_t>(bound));
    stream.next_in = const_cast<Bytef*>(input.data());
    stream.avail_in = static_cast<uInt>(input.size());
    stream.next_out = output.data();
    stream.avail_out = static_cast<uInt>(output.size());

    const int compressResult = deflate(&stream, Z_FINISH);
    const uLong compressedSize = stream.total_out;
    const uInt remainingInput = stream.avail_in;
    const int endResult = deflateEnd(&stream);

    if (compressResult != Z_STREAM_END || remainingInput != 0 || endResult != Z_OK) {
        output.clear();
        error = S().zlibCompressError;
        return false;
    }

    output.resize(static_cast<size_t>(compressedSize));

    // Validate the zlib CMF/FLG header. CINFO=3 advertises a 2 KiB window.
    if (output.size() < 6 ||
        (output[0] & 0x0Fu) != Z_DEFLATED ||
        (output[0] >> 4) != 3 ||
        ((static_cast<unsigned>(output[0]) << 8) | output[1]) % 31 != 0) {
        output.clear();
        error = S().zlibHeaderError;
        return false;
    }

    return true;
}

void AppendLe16(std::vector<uint8_t>& out, uint16_t value) {
    out.push_back(static_cast<uint8_t>(value & 0xFFu));
    out.push_back(static_cast<uint8_t>((value >> 8) & 0xFFu));
}

void AppendLe32(std::vector<uint8_t>& out, uint32_t value) {
    out.push_back(static_cast<uint8_t>(value & 0xFFu));
    out.push_back(static_cast<uint8_t>((value >> 8) & 0xFFu));
    out.push_back(static_cast<uint8_t>((value >> 16) & 0xFFu));
    out.push_back(static_cast<uint8_t>((value >> 24) & 0xFFu));
}

void AppendBe32(std::vector<uint8_t>& out, uint32_t value) {
    out.push_back(static_cast<uint8_t>(value >> 24));
    out.push_back(static_cast<uint8_t>(value >> 16));
    out.push_back(static_cast<uint8_t>(value >> 8));
    out.push_back(static_cast<uint8_t>(value));
}

void AppendChunk(std::vector<uint8_t>& png, const char type[4], const std::vector<uint8_t>& payload) {
    AppendBe32(png, static_cast<uint32_t>(payload.size()));
    const size_t crcStart = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), payload.begin(), payload.end());
    const uint32_t crc = Crc32(png.data() + crcStart, 4 + payload.size());
    AppendBe32(png, crc);
}

bool WriteBinaryFile(const std::wstring& path, const std::vector<uint8_t>& data, std::wstring& error) {
    // Use the wide-character Win32 API: std::ofstream in MinGW does not
    // accept std::wstring paths, while CreateFileW preserves Unicode paths.
    HANDLE file = CreateFileW(
        path.c_str(),
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);

    if (file == INVALID_HANDLE_VALUE) {
        error = S().createFileError;
        return false;
    }

    size_t fileOffset = 0;
    while (fileOffset < data.size()) {
        const DWORD chunkSize = static_cast<DWORD>(
            std::min<size_t>(data.size() - fileOffset, 0x7FFFFFFFu));
        DWORD bytesWritten = 0;

        if (!WriteFile(file, data.data() + fileOffset, chunkSize, &bytesWritten, nullptr) ||
            bytesWritten == 0) {
            CloseHandle(file);
            error = S().writeFileError;
            return false;
        }

        fileOffset += bytesWritten;
    }

    if (!FlushFileBuffers(file)) {
        CloseHandle(file);
        error = S().flushFileError;
        return false;
    }

    if (!CloseHandle(file)) {
        error = S().closeFileError;
        return false;
    }

    return true;
}

bool SaveOpenOscPng(const std::wstring& path, std::wstring& error) {
    if (g_preview.size() != static_cast<size_t>(kOutW) * kOutH * 4) {
        error = S().noPreparedImageError;
        return false;
    }

    // PNG scanlines: one filter byte (0 = None), then RGB bytes.
    std::vector<uint8_t> raw;
    raw.reserve(static_cast<size_t>(kOutH) * (1 + kOutW * 3));
    for (int y = 0; y < kOutH; ++y) {
        raw.push_back(0);
        for (int x = 0; x < kOutW; ++x) {
            const size_t p = (static_cast<size_t>(y) * kOutW + x) * 4;
            raw.push_back(g_preview[p + 2]); // R
            raw.push_back(g_preview[p + 1]); // G
            raw.push_back(g_preview[p + 0]); // B
        }
    }

    // Compress scanlines as a real zlib/DEFLATE stream. windowBits=11
    // is checked in the resulting CMF header before the PNG is written.
    std::vector<uint8_t> zlib;
    if (!CompressZlibWindow11(raw, zlib, g_compressionLevel, error)) {
        return false;
    }

    std::vector<uint8_t> png;
    const uint8_t signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
    png.insert(png.end(), std::begin(signature), std::end(signature));

    std::vector<uint8_t> ihdr;
    AppendBe32(ihdr, kOutW);
    AppendBe32(ihdr, kOutH);
    ihdr.push_back(8); // bit depth
    ihdr.push_back(2); // colour type: truecolour RGB
    ihdr.push_back(0); // compression method
    ihdr.push_back(0); // filter method
    ihdr.push_back(0); // interlace method: none
    AppendChunk(png, "IHDR", ihdr);
    AppendChunk(png, "IDAT", zlib);
    AppendChunk(png, "IEND", {});

    return WriteBinaryFile(path, png, error);
}

bool SaveOpenOscBootRgb(const std::wstring& path, std::wstring& error) {
    if (g_preview.size() != static_cast<size_t>(kOutW) * kOutH * 4) {
        error = S().noPreparedImageError;
        return false;
    }

    // OpenOSC BOOT.RGB format: 16-byte header ("OSCRGB1\0", uint16 width,
    // uint16 height, uint32 CRC32 of pixel data) followed by 320x240 RGB565 LE pixels.
    std::vector<uint8_t> pixels;
    pixels.reserve(static_cast<size_t>(kOutW) * kOutH * 2);
    for (int y = 0; y < kOutH; ++y) {
        for (int x = 0; x < kOutW; ++x) {
            const size_t p = (static_cast<size_t>(y) * kOutW + x) * 4;
            const uint16_t r = g_preview[p + 2];
            const uint16_t g = g_preview[p + 1];
            const uint16_t b = g_preview[p + 0];
            const uint16_t rgb565 = static_cast<uint16_t>(
                ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
            AppendLe16(pixels, rgb565);
        }
    }

    const uint32_t crc = Crc32(pixels.data(), pixels.size());
    std::vector<uint8_t> out;
    out.reserve(16 + pixels.size());
    const uint8_t magic[8] = {'O', 'S', 'C', 'R', 'G', 'B', '1', '\0'};
    out.insert(out.end(), std::begin(magic), std::end(magic));
    AppendLe16(out, static_cast<uint16_t>(kOutW));
    AppendLe16(out, static_cast<uint16_t>(kOutH));
    AppendLe32(out, crc);
    out.insert(out.end(), pixels.begin(), pixels.end());

    return WriteBinaryFile(path, out, error);
}

void ChooseAndLoadImage(HWND owner) {
    std::vector<wchar_t> filename(32768, L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = S().openFilter;
    ofn.lpstrFile = filename.data();
    ofn.nMaxFile = static_cast<DWORD>(filename.size());
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrTitle = S().openDialogTitle;
    if (!GetOpenFileNameW(&ofn)) return;

    const HRESULT hr = LoadImageWic(filename.data());
    if (FAILED(hr)) {
        wchar_t message[512]{};
        swprintf_s(message, S().openErrorFormat, static_cast<unsigned>(hr));
        MessageBoxW(owner, message, S().appName, MB_ICONERROR | MB_OK);
    }
}

// WM_DROPFILES is delivered only to the preview child window. We deliberately
// do not filter by extension: WIC decides whether the dropped file is an image.
// This lets the user receive a useful error for arbitrary non-image files.
void HandleDroppedFiles(HWND owner, HDROP drop) {
    if (!drop) return;

    const UINT fileCount = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    if (fileCount != 1) {
        DragFinish(drop);
        if (fileCount > 1) {
            MessageBoxW(owner, S().dropMultipleFiles, S().appName, MB_ICONINFORMATION | MB_OK);
        }
        return;
    }

    const UINT pathLength = DragQueryFileW(drop, 0, nullptr, 0);
    if (pathLength == 0) {
        DragFinish(drop);
        return;
    }

    std::vector<wchar_t> pathBuffer(static_cast<size_t>(pathLength) + 1, L'\0');
    const UINT copied = DragQueryFileW(
        drop, 0, pathBuffer.data(), static_cast<UINT>(pathBuffer.size()));
    DragFinish(drop);

    if (copied == 0) return;

    const std::wstring path(pathBuffer.data());
    const HRESULT hr = LoadImageWic(path);
    if (FAILED(hr)) {
        wchar_t message[768]{};
        swprintf_s(message, S().dropErrorFormat, static_cast<unsigned>(hr));
        MessageBoxW(owner, message, S().dropErrorTitle, MB_ICONWARNING | MB_OK);
    }
}

void ChooseAndSave(HWND owner) {
    if (g_source.empty()) {
        MessageBoxW(owner, S().noImageToSave, S().appName, MB_ICONINFORMATION | MB_OK);
        return;
    }
    const bool isBootRgb = (g_outputFormat == OutputFormat::BootRgb);
    std::vector<wchar_t> filename(32768, L'\0');
    wcscpy_s(filename.data(), filename.size(), isBootRgb ? L"BOOT.RGB" : L"logo.png");
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = isBootRgb ? S().saveBootRgbFilter : S().saveFilter;
    ofn.lpstrFile = filename.data();
    ofn.nMaxFile = static_cast<DWORD>(filename.size());
    ofn.lpstrDefExt = isBootRgb ? L"RGB" : L"png";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrTitle = isBootRgb ? S().saveBootRgbDialogTitle : S().saveDialogTitle;
    if (!GetSaveFileNameW(&ofn)) return;

    std::wstring path = filename.data();
    const size_t slash = path.find_last_of(L"\\/");
    const size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) {
        path += isBootRgb ? L".RGB" : L".png";
    }

    // Final export uses high-quality bicubic Catmull-Rom resampling.
    // The live preview remains GPU-rendered with fast linear interpolation.
    RenderFinalOutput();

    std::wstring error;
    const bool saved = isBootRgb
        ? SaveOpenOscBootRgb(path, error)
        : SaveOpenOscPng(path, error);
    if (!saved) {
        MessageBoxW(owner, error.c_str(), S().saveErrorTitle, MB_ICONERROR | MB_OK);
        return;
    }
    ULARGE_INTEGER savedSize{};
    WIN32_FILE_ATTRIBUTE_DATA fileInfo{};
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fileInfo)) {
        savedSize.HighPart = fileInfo.nFileSizeHigh;
        savedSize.LowPart = fileInfo.nFileSizeLow;
    }
    wchar_t success[448]{};
    swprintf_s(success, S().saveSuccessFormat,
        static_cast<double>(savedSize.QuadPart) / 1024.0);
    MessageBoxW(owner, success, S().appName, MB_ICONINFORMATION | MB_OK);
}

HRESULT EnsurePreviewTarget(HWND hwnd) {
    if (g_previewTarget) return S_OK;
    if (!g_d2dFactory) return E_FAIL;

    RECT rc{};
    GetClientRect(hwnd, &rc);
    const UINT width = static_cast<UINT>(std::max<LONG>(1, rc.right - rc.left));
    const UINT height = static_cast<UINT>(std::max<LONG>(1, rc.bottom - rc.top));

    const D2D1_RENDER_TARGET_PROPERTIES targetProps = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN),
        96.0f, 96.0f,
        D2D1_RENDER_TARGET_USAGE_NONE,
        D2D1_FEATURE_LEVEL_DEFAULT);
    const D2D1_HWND_RENDER_TARGET_PROPERTIES hwndProps =
        D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(width, height));

    const HRESULT hr = g_d2dFactory->CreateHwndRenderTarget(
        targetProps, hwndProps, g_previewTarget.GetAddressOf());
    if (SUCCEEDED(hr)) {
        g_previewTarget->SetDpi(static_cast<FLOAT>(g_dpi), static_cast<FLOAT>(g_dpi));
    }
    return hr;
}

HRESULT EnsureSourceBitmap() {
    if (g_source.empty()) return S_OK;
    if (g_sourceBitmap) return S_OK;
    if (!g_previewTarget || !g_sourceW || !g_sourceH) return E_FAIL;

    const D2D1_BITMAP_PROPERTIES bitmapProps = D2D1::BitmapProperties(
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE),
        96.0f, 96.0f);

    return g_previewTarget->CreateBitmap(
        D2D1::SizeU(g_sourceW, g_sourceH),
        g_source.data(),
        g_sourceW * 4,
        bitmapProps,
        g_sourceBitmap.GetAddressOf());
}

void DrawPreviewHint(HDC dc, const RECT& rc) {
    const int oldBkMode = SetBkMode(dc, TRANSPARENT);
    const COLORREF oldTextColor = SetTextColor(dc, RGB(210, 210, 210));
    HGDIOBJ oldFont = nullptr;
    if (g_font) oldFont = SelectObject(dc, g_font);
    RECT calcRect = rc;
    const int textHeight = DrawTextW(dc, S().previewHint, -1, &calcRect,
                                     DT_CENTER | DT_CALCRECT | DT_NOPREFIX);
    RECT textRect = rc;
    const int rectHeight = rc.bottom - rc.top;
    if (textHeight > 0 && rectHeight > textHeight) {
        textRect.top = rc.top + (rectHeight - textHeight) / 2;
        textRect.bottom = textRect.top + textHeight;
    }
    DrawTextW(dc, S().previewHint, -1, &textRect,
              DT_CENTER | DT_NOPREFIX);
    if (oldFont) SelectObject(dc, oldFont);
    SetTextColor(dc, oldTextColor);
    SetBkMode(dc, oldBkMode);
}

void DrawPreviewGdiFallback(HDC dc, const RECT& rc) {
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = kOutW;
    bmi.bmiHeader.biHeight = -kOutH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    if (!g_source.empty()) {
        // Rare fallback path only: use the same bicubic CPU output if D2D is unavailable.
        RenderFinalOutput();
        StretchDIBits(dc, 0, 0, rc.right, rc.bottom,
            0, 0, kOutW, kOutH, g_preview.data(), &bmi, DIB_RGB_COLORS, SRCCOPY);
    } else {
        DrawPreviewHint(dc, rc);
    }
}

LRESULT CALLBACK PreviewProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_DROPFILES:
        HandleDroppedFiles(hwnd, reinterpret_cast<HDROP>(wParam));
        return 0;
    case WM_SIZE:
        if (g_previewTarget) {
            const UINT width = LOWORD(lParam);
            const UINT height = HIWORD(lParam);
            if (width && height) {
                g_previewTarget->SetDpi(static_cast<FLOAT>(g_dpi), static_cast<FLOAT>(g_dpi));
                const HRESULT hr = g_previewTarget->Resize(D2D1::SizeU(width, height));
                if (FAILED(hr)) {
                    g_sourceBitmap.Reset();
                    g_previewTarget.Reset();
                }
            }
        }
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);

        HRESULT hr = EnsurePreviewTarget(hwnd);
        if (SUCCEEDED(hr)) {
            hr = EnsureSourceBitmap();
        }

        if (SUCCEEDED(hr)) {
            g_previewTarget->BeginDraw();
            g_previewTarget->Clear(D2D1::ColorF(28.0f / 255.0f, 31.0f / 255.0f, 38.0f / 255.0f));

            if (g_sourceBitmap) {
                const D2D1_SIZE_F targetSize = g_previewTarget->GetSize();
                if (g_mode == 0) {
                    const double scale = std::max(
                        static_cast<double>(kOutW) / g_sourceW,
                        static_cast<double>(kOutH) / g_sourceH) * g_zoom;
                    const double cropW = kOutW / scale;
                    const double cropH = kOutH / scale;
                    const double maxLeft = std::max(0.0, static_cast<double>(g_sourceW) - cropW);
                    const double maxTop = std::max(0.0, static_cast<double>(g_sourceH) - cropH);
                    const double cropLeft = maxLeft * g_panX;
                    const double cropTop = maxTop * g_panY;

                    const D2D1_RECT_F sourceRect = D2D1::RectF(
                        static_cast<float>(cropLeft),
                        static_cast<float>(cropTop),
                        static_cast<float>(cropLeft + cropW),
                        static_cast<float>(cropTop + cropH));
                    const D2D1_RECT_F destRect = D2D1::RectF(
                        0.0f, 0.0f, targetSize.width, targetSize.height);

                    g_previewTarget->DrawBitmap(
                        g_sourceBitmap.Get(), &destRect, 1.0f,
                        D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, &sourceRect);
                } else {
                    const double logicalScale = std::min(
                        static_cast<double>(kOutW) / g_sourceW,
                        static_cast<double>(kOutH) / g_sourceH);
                    const double drawW = g_sourceW * logicalScale;
                    const double drawH = g_sourceH * logicalScale;
                    const double displayScale = std::min(
                        static_cast<double>(targetSize.width) / kOutW,
                        static_cast<double>(targetSize.height) / kOutH);
                    const double destW = drawW * displayScale;
                    const double destH = drawH * displayScale;
                    const double left = (targetSize.width - destW) * 0.5;
                    const double top = (targetSize.height - destH) * 0.5;

                    const D2D1_RECT_F destRect = D2D1::RectF(
                        static_cast<float>(left), static_cast<float>(top),
                        static_cast<float>(left + destW), static_cast<float>(top + destH));
                    g_previewTarget->DrawBitmap(
                        g_sourceBitmap.Get(), &destRect, 1.0f,
                        D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
                }
            }

            hr = g_previewTarget->EndDraw();
            if (hr == D2DERR_RECREATE_TARGET) {
                g_sourceBitmap.Reset();
                g_previewTarget.Reset();
                hr = E_FAIL;
            }
        }

        if (FAILED(hr)) {
            DrawPreviewGdiFallback(dc, rc);
        } else if (g_source.empty()) {
            // Draw the empty-state hint with GDI; the background itself was cleared by Direct2D.
            DrawPreviewHint(dc, rc);
        }

        FrameRect(dc, &rc, static_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        if (g_mode == 0 && !g_source.empty()) {
            g_dragging = true;
            g_dragStart = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            g_dragPanX = g_panX;
            g_dragPanY = g_panY;
            SetCapture(hwnd);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (g_dragging && (wParam & MK_LBUTTON) && g_sourceW && g_sourceH) {
            const int dx = GET_X_LPARAM(lParam) - g_dragStart.x;
            const int dy = GET_Y_LPARAM(lParam) - g_dragStart.y;
            RECT rc{};
            GetClientRect(hwnd, &rc);
            const double dxOutput = rc.right > 0 ? dx * static_cast<double>(kOutW) / rc.right : dx * 0.5;
            const double dyOutput = rc.bottom > 0 ? dy * static_cast<double>(kOutH) / rc.bottom : dy * 0.5;
            const double baseScale = std::max(static_cast<double>(kOutW) / g_sourceW,
                                               static_cast<double>(kOutH) / g_sourceH) * g_zoom;
            const double cropW = kOutW / baseScale;
            const double cropH = kOutH / baseScale;
            const double maxLeft = std::max(0.0, static_cast<double>(g_sourceW) - cropW);
            const double maxTop = std::max(0.0, static_cast<double>(g_sourceH) - cropH);
            if (maxLeft > 0.0) g_panX = std::clamp(g_dragPanX - (dxOutput / baseScale) / maxLeft, 0.0, 1.0);
            if (maxTop > 0.0) g_panY = std::clamp(g_dragPanY - (dyOutput / baseScale) / maxTop, 0.0, 1.0);
            RenderPreview();
        }
        return 0;
    case WM_LBUTTONUP:
        if (g_dragging) {
            g_dragging = false;
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        g_dragging = false;
        return 0;
    case WM_MOUSEWHEEL:
        if (g_mode == 0 && !g_source.empty()) {
            const short delta = GET_WHEEL_DELTA_WPARAM(wParam);
            const double factor = std::pow(1.12, static_cast<double>(delta) / WHEEL_DELTA);
            g_zoom = std::clamp(g_zoom * factor, 1.0, 4.0);
            RenderPreview();
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int ScaleForDpi(int value) {
    return MulDiv(value, static_cast<int>(g_dpi), 96);
}

void RecreateUiFont() {
    // The previous 16-DIP font was roughly 12 pt. Use 11 pt Segoe UI:
    // slightly smaller, but still comfortably readable at 100-200% DPI.
    const int fontHeight = -MulDiv(11, static_cast<int>(g_dpi), 72);
    HFONT newFont = CreateFontW(fontHeight, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (!newFont) return;

    HFONT oldFont = g_font;
    g_font = newFont;
    for (HWND control : g_controls) {
        if (IsWindow(control))
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    }
    if (oldFont) DeleteObject(oldFont);
}

void MoveControl(HWND control, int x, int y, int width, int height) {
    if (!control || !IsWindow(control)) return;
    MoveWindow(control, ScaleForDpi(x), ScaleForDpi(y),
               ScaleForDpi(std::max(1, width)), ScaleForDpi(std::max(1, height)), TRUE);
}

void LayoutChildControls(HWND hwnd) {
    RECT client{};
    GetClientRect(hwnd, &client);
    const int logicalW = std::max(1, MulDiv(client.right - client.left, 96, static_cast<int>(g_dpi)));
    const int logicalH = std::max(1, MulDiv(client.bottom - client.top, 96, static_cast<int>(g_dpi)));

    constexpr int margin = 24;
    constexpr int previewTop = 153;
    constexpr int sideWidth = 245;
    constexpr int gap = 24;
    const int leftAvailable = std::max(260, logicalW - margin * 2 - sideWidth - gap);
    const int heightAvailable = std::max(180, logicalH - previewTop - 48);

    // Keep the preview at the output's 4:3 aspect ratio. It grows on large
    // windows and shrinks on short laptop work areas instead of clipping controls.
    const int previewW = std::max(240, std::min({640, leftAvailable, (heightAvailable * 4) / 3}));
    const int previewH = (previewW * 3) / 4;
    const int sideX = margin + previewW + gap;
    const int sideW = std::max(sideWidth, logicalW - sideX - margin);
    const int languageAreaWidth = 258;
    const int languageX = std::max(446, logicalW - margin - languageAreaWidth);
    const bool compact = logicalH < 581;

    MoveControl(g_openButton, margin, 18, 175, 36);
    MoveControl(g_fileLabel, 214, 20, std::max(160, languageX - 226), 30);
    MoveControl(g_languageLabel, languageX, 20, 120, 26);
    MoveControl(g_languageCombo, languageX + 120, 18, 138, 100);
    MoveControl(g_processLabel, margin, 68, 78, 24);
    MoveControl(g_modeCombo, 108, 62, 250, 90);
    MoveControl(g_resetButton, 374, 62, 132, 32);
    MoveControl(g_instructionLabel, margin, 103, logicalW - margin * 2, 20);
    MoveControl(g_instructionLabel2, margin, 124, logicalW - margin * 2, 20);
    MoveControl(g_previewWnd, margin, previewTop, previewW, previewH);

    // Compact wrapping information panel: it remains legible at higher DPI
    // and fits the shorter work areas common on high-DPI laptop screens.
    MoveControl(g_formatCombo, sideX, previewTop, sideW, 90);
    MoveControl(g_saveButton, sideX, previewTop + 34, sideW, 36);
    if (compact) {
        // Compact vertical arrangement for short laptop work areas.
        MoveControl(g_outputTitle, sideX, previewTop + 76, sideW, 22);
        MoveControl(g_outputParams, sideX, previewTop + 100, sideW, 96);
        MoveControl(g_formatHelp, sideX, previewTop + 200, sideW, 44);
        MoveControl(g_compressionLabel, sideX, previewTop + 248, sideW, 20);
        MoveControl(g_compressionCombo, sideX, previewTop + 271, sideW, 90);
    } else {
        MoveControl(g_outputTitle, sideX, previewTop + 81, sideW, 22);
        MoveControl(g_outputParams, sideX, previewTop + 105, sideW, 114);
        MoveControl(g_formatHelp, sideX, previewTop + 225, sideW, 68);
        MoveControl(g_compressionLabel, sideX, previewTop + 305, sideW, 22);
        MoveControl(g_compressionCombo, sideX, previewTop + 329, sideW, 120);
    }
    MoveControl(g_statusLabel, margin, logicalH - 26,
                compact ? previewW : logicalW - margin * 2, 22);

    for (HWND control : g_controls) SetControlFont(control);
}

void CreateControls(HWND hwnd) {
    g_dpi = GetDpiForWindow(hwnd);
    if (!g_dpi) g_dpi = 96;
    RecreateUiFont();

    auto make = [&](DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style,
                    int x, int y, int w, int h, int id) -> HWND {
        HWND control = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style,
            ScaleForDpi(x), ScaleForDpi(y), ScaleForDpi(w), ScaleForDpi(h), hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);
        if (control) {
            g_controls.push_back(control);
            SetControlFont(control);
        }
        return control;
    };

    constexpr DWORD staticText = SS_LEFT | SS_EDITCONTROL | SS_NOPREFIX;
    constexpr DWORD singleLineStatic = SS_LEFT | SS_CENTERIMAGE | SS_NOPREFIX;

    g_openButton = make(0, L"BUTTON", S().openButton, BS_PUSHBUTTON,
                        24, 18, 175, 36, kIdOpen);
    g_fileLabel = make(0, L"STATIC", S().noFile, singleLineStatic | SS_PATHELLIPSIS,
                       214, 20, 430, 30, -1);
    g_languageLabel = make(0, L"STATIC", S().languageLabel, singleLineStatic,
                           636, 20, 120, 26, kIdLanguageLabel);
    g_languageCombo = make(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                           756, 18, 138, 100, kIdLanguage);

    g_processLabel = make(0, L"STATIC", S().processingLabel, singleLineStatic,
                          24, 68, 78, 24, -1);
    g_modeCombo = make(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                       108, 62, 250, 90, kIdMode);
    SendMessageW(g_modeCombo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(S().modeFill));
    SendMessageW(g_modeCombo, CB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(S().modeFit));
    SendMessageW(g_modeCombo, CB_SETCURSEL, 0, 0);

    g_resetButton = make(0, L"BUTTON", S().resetButton, BS_PUSHBUTTON,
                         374, 62, 132, 32, kIdReset);
    g_instructionLabel = make(0, L"STATIC", S().instruction1,
        singleLineStatic, 24, 103, 850, 20, -1);
    g_instructionLabel2 = make(0, L"STATIC", S().instruction2,
        singleLineStatic, 24, 124, 850, 20, -1);

    g_previewWnd = CreateWindowExW(WS_EX_CLIENTEDGE, kPreviewClass, L"",
        WS_CHILD | WS_VISIBLE,
        ScaleForDpi(24), ScaleForDpi(153), ScaleForDpi(kPreviewW), ScaleForDpi(kPreviewH),
        hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdPreview)),
        GetModuleHandleW(nullptr), nullptr);
    if (g_previewWnd) {
        g_controls.push_back(g_previewWnd);
        SetControlFont(g_previewWnd);
        // Accept all file drops in the preview area. Do not filter extensions here:
        // the WIC decoder below will accept supported images and reject other files.
        DragAcceptFiles(g_previewWnd, TRUE);
    }

    g_formatCombo = make(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                         690, 153, 245, 90, kIdOutputFormat);
    g_saveButton = make(0, L"BUTTON", S().saveButtonPng, BS_DEFPUSHBUTTON,
                        690, 187, 245, 36, kIdSave);
    g_outputTitle = make(0, L"STATIC", S().outputTitlePng, singleLineStatic,
                         690, 234, 245, 22, -1);
    g_outputParams = make(0, L"STATIC", S().outputParamsPng,
        staticText, 690, 258, 245, 114, -1);
    g_formatHelp = make(0, L"STATIC", S().formatHelp,
        staticText, 690, 378, 245, 68, -1);
    g_compressionLabel = make(0, L"STATIC", S().compressionLabel, singleLineStatic,
                              690, 458, 245, 22, -1);
    g_compressionCombo = make(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                              690, 482, 245, 120, kIdCompression);
    SendMessageW(g_compressionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(S().compressionFast));
    SendMessageW(g_compressionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(S().compressionBalanced));
    SendMessageW(g_compressionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(S().compressionMax));
    SendMessageW(g_compressionCombo, CB_SETCURSEL, 1, 0);

    g_statusLabel = make(0, L"STATIC", L"", singleLineStatic,
                         24, 635, 850, 24, -1);
    g_controlsCreated = true;
    LayoutChildControls(hwnd);
    ApplyLanguage();
}

LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        CreateControls(hwnd);
        return 0;
    case WM_SIZE:
        if (g_controlsCreated) {
            LayoutChildControls(hwnd);
            if (g_previewWnd) InvalidateRect(g_previewWnd, nullptr, FALSE);
        }
        return 0;
    case WM_DPICHANGED: {
        g_dpi = HIWORD(wParam);
        if (!g_dpi) g_dpi = 96;
        const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(hwnd, nullptr,
            suggested->left, suggested->top,
            suggested->right - suggested->left,
            suggested->bottom - suggested->top,
            SWP_NOZORDER | SWP_NOACTIVATE);
        RecreateUiFont();
        if (g_previewTarget) g_previewTarget->SetDpi(static_cast<FLOAT>(g_dpi), static_cast<FLOAT>(g_dpi));
        LayoutChildControls(hwnd);
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        const int code = HIWORD(wParam);
        if (id == kIdOpen) {
            ChooseAndLoadImage(hwnd);
            return 0;
        }
        if (id == kIdSave) {
            ChooseAndSave(hwnd);
            return 0;
        }
        if (id == kIdReset) {
            g_panX = g_panY = 0.5;
            g_zoom = 1.0;
            RenderPreview();
            return 0;
        }
        if (id == kIdMode && code == CBN_SELCHANGE) {
            g_mode = static_cast<int>(SendMessageW(g_modeCombo, CB_GETCURSEL, 0, 0));
            g_zoom = 1.0;
            g_panX = g_panY = 0.5;
            RenderPreview();
            return 0;
        }
        if (id == kIdOutputFormat && code == CBN_SELCHANGE) {
            const LRESULT selected = SendMessageW(g_formatCombo, CB_GETCURSEL, 0, 0);
            g_outputFormat = (selected == 1) ? OutputFormat::BootRgb : OutputFormat::LogoPng;
            UpdateOutputFormatUi();
            return 0;
        }
        if (id == kIdCompression && code == CBN_SELCHANGE) {
            const LRESULT selected = SendMessageW(g_compressionCombo, CB_GETCURSEL, 0, 0);
            constexpr int levels[] = {1, 6, 9};
            if (selected >= 0 && selected < 3) {
                g_compressionLevel = levels[selected];
                UpdateStatus();
            }
            return 0;
        }
        if (id == kIdLanguage && code == CBN_SELCHANGE) {
            const LRESULT selected = SendMessageW(g_languageCombo, CB_GETCURSEL, 0, 0);
            g_language = selected == 0 ? UiLanguage::Russian : UiLanguage::English;
            ApplyLanguage();
            return 0;
        }
        break;
    }
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = ScaleForDpi(780);
        mmi->ptMinTrackSize.y = ScaleForDpi(500);
        return 0;
    }
    case WM_DESTROY:
        if (g_font) {
            DeleteObject(g_font);
            g_font = nullptr;
        }
        if (g_appIconSmall) {
            DestroyIcon(g_appIconSmall);
            g_appIconSmall = nullptr;
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    g_language = DetectUserLanguage();
    const HRESULT initHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(initHr)) {
        MessageBoxW(nullptr, S().comInitError, S().appName, MB_ICONERROR | MB_OK);
        return 1;
    }

    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&g_wic));
    if (FAILED(hr)) {
        MessageBoxW(nullptr, S().wicInitError, S().appName, MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 1;
    }

    // Direct2D defaults to hardware acceleration where available and falls back to software.
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, g_d2dFactory.GetAddressOf());
    if (FAILED(hr)) {
        MessageBoxW(nullptr, S().d2dInitWarning,
            S().appName, MB_ICONWARNING | MB_OK);
        g_d2dFactory.Reset();
    }

    WNDCLASSEXW previewClass{};
    previewClass.cbSize = sizeof(previewClass);
    previewClass.hInstance = instance;
    previewClass.lpfnWndProc = PreviewProc;
    previewClass.lpszClassName = kPreviewClass;
    previewClass.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    previewClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassExW(&previewClass)) {
        MessageBoxW(nullptr, S().previewClassError, S().appName, MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 1;
    }

    WNDCLASSEXW mainClass{};
    mainClass.cbSize = sizeof(mainClass);
    mainClass.hInstance = instance;
    mainClass.lpfnWndProc = MainProc;
    mainClass.lpszClassName = kMainClass;
    mainClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    mainClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    mainClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(kIdAppIcon));
    g_appIconSmall = static_cast<HICON>(LoadImageW(instance,
        MAKEINTRESOURCEW(kIdAppIcon), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    mainClass.hIconSm = g_appIconSmall ? g_appIconSmall : mainClass.hIcon;
    if (!RegisterClassExW(&mainClass)) {
        MessageBoxW(nullptr, S().mainClassError, S().appName, MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 1;
    }

    UINT initialDpi = GetDpiForSystem();
    if (!initialDpi) initialDpi = 96;

    // Choose an initial client size that fits the current monitor work area.
    // The window is resizable, and its child layout adapts when it is resized.
    MONITORINFO monitorInfo{sizeof(MONITORINFO)};
    HMONITOR monitor = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    if (!GetMonitorInfoW(monitor, &monitorInfo)) {
        monitorInfo.rcWork = RECT{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    }
    const int workW = MulDiv(monitorInfo.rcWork.right - monitorInfo.rcWork.left,
                             96, static_cast<int>(initialDpi));
    const int workH = MulDiv(monitorInfo.rcWork.bottom - monitorInfo.rcWork.top,
                             96, static_cast<int>(initialDpi));
    const int clientW = std::min(965, std::max(780, workW - 48));
    const int clientH = std::min(706, std::max(456, workH - 64));

    RECT rect{0, 0, MulDiv(clientW, static_cast<int>(initialDpi), 96),
                    MulDiv(clientH, static_cast<int>(initialDpi), 96)};
    const DWORD mainStyle = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectExForDpi(&rect, mainStyle, FALSE, 0, initialDpi);
    const int windowW = rect.right - rect.left;
    const int windowH = rect.bottom - rect.top;
    const int xOffset = static_cast<int>(std::max<LONG>(0,
        ((monitorInfo.rcWork.right - monitorInfo.rcWork.left) - windowW) / 2));
    const int yOffset = static_cast<int>(std::max<LONG>(0,
        ((monitorInfo.rcWork.bottom - monitorInfo.rcWork.top) - windowH) / 2));
    const int x = static_cast<int>(monitorInfo.rcWork.left) + xOffset;
    const int y = static_cast<int>(monitorInfo.rcWork.top) + yOffset;

    g_mainWnd = CreateWindowExW(0, kMainClass, S().windowTitlePng,
        mainStyle, x, y, windowW, windowH,
        nullptr, nullptr, instance, nullptr);
    if (!g_mainWnd) {
        MessageBoxW(nullptr, S().mainWindowError, S().appName, MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 1;
    }

    HICON appIconBig = LoadIconW(instance, MAKEINTRESOURCEW(kIdAppIcon));
    if (appIconBig) SendMessageW(g_mainWnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(appIconBig));
    if (g_appIconSmall) SendMessageW(g_mainWnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(g_appIconSmall));

    ShowWindow(g_mainWnd, show);
    UpdateWindow(g_mainWnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    g_sourceBitmap.Reset();
    g_previewTarget.Reset();
    g_d2dFactory.Reset();
    g_wic.Reset();
    CoUninitialize();
    return static_cast<int>(msg.wParam);
}