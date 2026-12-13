# OpenOSC Logo Tool 1.5.2

[Русский](#русский) · [English](#english)
## Русский

OpenOSC Logo Tool — небольшая Windows-программа для подготовки пользовательских загрузочных заставок OpenOSC в форматах `logo.png` и `BOOT.RGB`.

Программа открывает обычные изображения, позволяет кадрировать или вписать их в формат 320×240 и сохраняет либо совместимый PNG для декодера OpenOSC, либо бинарный файл `BOOT.RGB` (RGB565 с заголовком `OSCRGB1` и контрольной суммой CRC32).

### Скриншот программы

![Главное окно OpenOSC Logo Tool — русский интерфейс](https://raw.githubusercontent.com/extrimexxx/OpenOSCLogoTool/master/img/main_ru.png)

### Скачать готовую программу

Готовый скомпилированный файл `OpenOSCLogoTool.exe` (Windows 10/11 x64)
можно скачать на странице [GitHub Releases](https://github.com/extrimexxx/OpenOSCLogoTool/releases).

### Прошивка с поддержкой Custom Boot Logo

Для использования пользовательского загрузочного логотипа необходима версия OpenOSC Firmware с поддержкой соответствующего формата:

- **BOOT.RGB** — поддерживается начиная с версии **OpenOSC 0.23.21**. Скачать официальную прошивку можно на странице [**OpenOSC Releases**](https://github.com/bve/OpenOSC/releases).
- **logo.png** — необходима версия OpenOSC Firmware с поддержкой функции **logo.png** Custom Boot Logo. Скачать совместимую прошивку можно на странице [**OpenOSC Releases**](https://github.com/extrimexxx/OpenOSC/releases).

### Возможности

- Открытие изображений через Windows Imaging Component (WIC): PNG, JPEG, BMP, GIF, TIFF, ICO и другие форматы, для которых в Windows установлен декодер.
- **Drag & Drop:** загрузка изображения перетаскиванием файла из Проводника непосредственно в область предпросмотра.
- При Drag & Drop расширение файла заранее не фильтруется. Программа передаёт файл декодеру WIC: поддерживаемое изображение открывается, а неподдерживаемый или повреждённый файл вызывает сообщение об ошибке с кодом HRESULT.
- За один раз можно перетащить только один файл. При перетаскивании нескольких файлов программа выводит предупреждение; для последовательной загрузки нескольких изображений используйте кнопку «Открыть изображение…».
- Два режима композиции: заполнить кадр с кадрированием или вписать целиком с чёрными полями.
- Перемещение изображения мышью и масштабирование колёсиком.
- Быстрый интерактивный предпросмотр на Direct2D с аппаратным ускорением, если оно доступно; предусмотрен GDI fallback.
- Финальное масштабирование Bicubic.
- **Выбор выходного формата (`logo.png` / `BOOT.RGB`):**
  - **`logo.png`:** PNG 320×240, RGB 24-bit, без alpha и interlace; Zlib/DEFLATE с `windowBits=11` (окно 2 КиБ) и выбором уровня сжатия (1, 6 или 9).
  - **`BOOT.RGB`:** несжатый бинарный формат 320×240 RGB565 (little-endian), 16-байтный заголовок (`OSCRGB1\0`, ширина, высота, CRC32 пиксельных данных), размер файла 150,0 КиБ (153 616 байт).
- Динамическая кнопка сохранения и информационная панель, автоматически подстраивающиеся под выбранный формат вывода.
- Русский и английский интерфейс. При запуске язык выбирается по языку интерфейса Windows текущего пользователя: русский — русский интерфейс, остальные языки — английский. Язык можно переключить в списке «Язык / Language». Выбор действует до закрытия приложения и не записывается в INI или другие файлы.
- Иконка и Windows manifest встроены в EXE.
- Per-Monitor DPI Awareness V2 и Common Controls 6.0 для современных визуальных стилей Windows.

**Примечание о форматах:** набор форматов, доступных для открытия, зависит от декодеров WIC, установленных в Windows. При перетаскивании проверка по расширению не выполняется: файл передаётся WIC, который определяет, может ли он быть декодирован как изображение.

### Требования для сборки

- Windows 10/11 x64.
- Visual Studio 2022 или новее либо Visual Studio Build Tools с workload **Desktop development with C++**.
- Windows 10/11 SDK.
- Локальная библиотека Zlib, уже включённая в репозиторий.

Отдельная установка Git, vcpkg или скачивание дополнительных зависимостей для сборки не требуются.

### Сборка

Откройте меню **Пуск**, найдите и запустите **x64 Native Tools Command Prompt for VS** (консоль разработчика Visual Studio). Затем перейдите в корневой каталог проекта и запустите:

```bat
build_msvc.bat
```

Скрипт автоматически:

1. Проверяет наличие MSVC compiler (`cl.exe`), linker (`link.exe`) и Windows Resource Compiler (`rc.exe`).
2. Проверяет наличие локальных заголовков Zlib (`zlib\include\`) и статической библиотеки (`zlib\lib\libzs.lib`).
3. Компилирует `.rc`-ресурсы — иконку и Windows manifest.
4. Компилирует C++ приложение с использованием `/MT`.
5. Линкует приложение со статической библиотекой Zlib и системными библиотеками Windows.

Готовый файл: `OpenOSCLogoTool.exe`.

Для сборки используется Zlib, расположенная непосредственно в проекте. Менеджеры пакетов и дополнительные настройки переменных окружения не нужны.

### Использование

1. Запустите `OpenOSCLogoTool.exe`.
2. Загрузите изображение одним из двух способов:
   - нажмите **Открыть изображение…** и выберите файл;
   - перетащите один файл из Проводника непосредственно в большую область предпросмотра.
3. Выберите режим кадрирования или вписывания.
4. В режиме заполнения перетаскивайте изображение мышью и меняйте масштаб колёсиком.
5. В выпадающем списке справа выберите выходной формат: **`logo.png`** или **`BOOT.RGB`**.
6. При выборе `logo.png` при необходимости выберите уровень сжатия Zlib.
7. Нажмите **Сохранить logo.png** или **Сохранить BOOT.RGB** и сохраните файл.
8. Поместите полученный файл на накопитель устройства OpenOSC:
   - `logo.png` → `/openosc/bootlogo/logo.png`
   - `BOOT.RGB` → `/openosc/BOOT.RGB`

Если перетащенный файл не является поддерживаемым изображением или не может быть прочитан, программа покажет сообщение об ошибке. Расширение файла само по себе не определяет, сможет ли WIC открыть его.

Рекомендуется проверить результат на целевом устройстве: фактическая поддержка `logo.png` или `BOOT.RGB` зависит от используемой версии прошивки OpenOSC.

### Структура проекта

- `OpenOSCLogoTool.cpp` — приложение, интерфейс, локализация, обработка Drag & Drop, PNG и BOOT.RGB энкодеры.
- `OpenOSCLogoTool.ico` — многоразмерная иконка Windows.
- `OpenOSCLogoTool.manifest` — Common Controls 6.0 и Per-Monitor DPI V2.
- `OpenOSCLogoTool.rc` — включение иконки и манифеста в EXE.
- `build_msvc.bat` — скрипт сборки MSVC.
- `README.md` — описание приложения, возможностей и сборки.
- `img/main_ru.png` и `img/main_en.png` — скриншоты главного окна на русском и английском языках.
- `zlib/include/` — заголовочные файлы Zlib.
- `zlib/lib/libzs.lib` — статическая библиотека Zlib для линковки с MSVC.

### DPI

Приложение использует Per-Monitor DPI Awareness V2. Размеры элементов и шрифт пересчитываются при смене DPI; окно можно перемещать между мониторами с разным масштабом Windows. Проверены конфигурации с масштабированием 100%, 120% и 150%.

## English

OpenOSC Logo Tool is a small Windows utility for preparing custom OpenOSC boot splash images in `logo.png` and `BOOT.RGB` formats.

It opens common image formats, lets you crop or fit an image into a 320×240 frame, and exports either a PNG using the constraints required by the OpenOSC PNG decoder or a binary `BOOT.RGB` image (RGB565 with an `OSCRGB1` header and CRC32 checksum).

### Application screenshot

![OpenOSC Logo Tool main window — English interface](https://raw.githubusercontent.com/extrimexxx/OpenOSCLogoTool/master/img/main_en.png)

### Download the prebuilt application

The ready-to-run `OpenOSCLogoTool.exe` (Windows 10/11 x64)
is available on the [GitHub Releases](https://github.com/extrimexxx/OpenOSCLogoTool/releases) page.

### Firmware with Custom Boot Logo Support

To use a custom boot logo, you need an OpenOSC Firmware version that supports the corresponding format:

- **BOOT.RGB** — supported starting from **OpenOSC 0.23.21**. Download the official firmware from the [**OpenOSC Releases**](https://github.com/bve/OpenOSC/releases) page.
- **logo.png** — requires an OpenOSC Firmware version with **logo.png** Custom Boot Logo support. Download a compatible firmware version from the [**OpenOSC Releases**](https://github.com/extrimexxx/OpenOSC/releases) page.

### Features

- Opens images through Windows Imaging Component (WIC): PNG, JPEG, BMP, GIF, TIFF, ICO, and other formats supported by installed Windows codecs.
- **Drag & Drop:** load an image by dragging a file from Windows Explorer directly onto the preview area.
- Drag-and-drop input is not filtered by file extension. The app passes the dropped file to the WIC decoder: supported images are opened, while unsupported or damaged files produce an error message with the HRESULT code.
- Only one file can be dropped at a time. Dropping multiple files displays a warning; use the **Open image…** button to load multiple images one by one.
- Two composition modes: fill the frame and crop, or fit the full image with black letterboxing.
- Mouse dragging to position the image and mouse-wheel zooming.
- Smooth Direct2D interactive preview with hardware acceleration when available and a GDI fallback.
- Bicubic resampling for final export.
- **Selectable output format (`logo.png` / `BOOT.RGB`):**
  - **`logo.png`:** 320×240, 24-bit RGB PNG, no alpha channel, non-interlaced; Zlib/DEFLATE stream with `windowBits=11` (2 KiB window) and selectable compression levels (1, 6, or 9).
  - **`BOOT.RGB`:** uncompressed 320×240 RGB565 (little-endian) binary format with a 16-byte header (`OSCRGB1\0`, width, height, pixel CRC32), fixed file size 150.0 KiB (153,616 bytes).
- Dynamic Save button label and output info panel that adapt to the selected output format.
- Russian and English UI. On launch, the app checks the current user's Windows display language: Russian Windows UI selects Russian; all other languages select English. The language can be changed using the **Язык / Language** selector. The manual choice lasts for the current session and is not stored in an INI file or any other settings file.
- Application icon and Windows manifest are embedded into the EXE.
- Per-Monitor DPI Awareness V2 and Common Controls 6.0 for modern Windows control styling.

**Format note:** the available image formats depend on the WIC decoders installed in Windows. Drag-and-drop input is not restricted by extension; WIC determines whether the file can be decoded as an image.

### Build requirements

- Windows 10/11 x64.
- Visual Studio 2022 or newer, or Visual Studio Build Tools with the **Desktop development with C++** workload.
- Windows 10/11 SDK.
- Local Zlib library included in the repository.

No separate installation of Git or vcpkg, or downloading of additional dependencies, is required to build the application.

### Build

Open the **Start** menu, search for and launch **x64 Native Tools Command Prompt for VS** (the Visual Studio Developer Command Prompt). Then change to the project root directory and run:

```bat
build_msvc.bat
```

The script automatically:

1. Checks for the MSVC compiler (`cl.exe`), linker (`link.exe`), and Windows Resource Compiler (`rc.exe`).
2. Checks for the local Zlib headers (`zlib\include\`) and static library (`zlib\lib\libzs.lib`).
3. Compiles the `.rc` resources, embedding the application icon and Windows manifest.
4. Compiles the C++ application using `/MT`.
5. Links the application against static Zlib and the required Windows system libraries.

The output executable is `OpenOSCLogoTool.exe`.

The build uses the Zlib library included directly in the project. No package managers or additional environment variable configuration are required.

### Usage

1. Run `OpenOSCLogoTool.exe`.
2. Load an image using either method:
   - click **Open image…** and select a file;
   - drag one file from Windows Explorer directly onto the large preview area.
3. Choose Fill/Crop or Fit mode.
4. In Fill mode, drag the image to reposition it and use the mouse wheel to zoom.
5. In the output format dropdown on the right, select **`logo.png`** or **`BOOT.RGB`**.
6. When `logo.png` is selected, choose the Zlib compression level if needed.
7. Click **Save logo.png** or **Save BOOT.RGB** to export the file.
8. Copy the resulting file to your OpenOSC device storage:
   - `logo.png` → `/openosc/bootlogo/logo.png`
   - `BOOT.RGB` → `/openosc/BOOT.RGB`

If the dropped file is not a supported image or cannot be read, the app displays an error message. The file extension alone does not determine whether WIC can open it.

Please test the exported image on the target device. Support for `logo.png` or `BOOT.RGB` depends on your OpenOSC firmware version.

### Project files

- `OpenOSCLogoTool.cpp` — application, UI, localization, Drag & Drop handling, PNG and BOOT.RGB encoders.
- `OpenOSCLogoTool.ico` — multi-resolution Windows icon.
- `OpenOSCLogoTool.manifest` — Common Controls 6.0 and Per-Monitor DPI V2.
- `OpenOSCLogoTool.rc` — embeds the icon and manifest into the EXE.
- `build_msvc.bat` — MSVC build script.
- `README.md` — application, feature, and build documentation.
- `img/main_ru.png` and `img/main_en.png` — screenshots of the main window in Russian and English.
- `zlib/include/` — Zlib header files.
- `zlib/lib/libzs.lib` — static Zlib library for MSVC linking.

### DPI support

The application uses Per-Monitor DPI Awareness V2. Control dimensions and font sizes are recalculated when the DPI changes, and the window can move between monitors with different Windows scaling settings. 100%, 120% and 150% scaling have been tested.
