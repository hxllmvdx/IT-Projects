# Breadboard

Гитарная педаль в формате VST3 для FL Studio и REAPER. В каждом из трёх режимов можно заменить входной конденсатор, выбрать вариант клиппинга и включить или отключить дополнительный выходной фильтр.

| Режим | Клиппинг | Дополнительная ручка |
| --- | --- | --- |
| Fuzz | Мягкое или сильное смещение | Bias |
| Distortion | Симметричное или асимметричное жёсткое ограничение | Threshold |
| Overdrive | Мягкое ограничение с низким или высоким порогом | Threshold |

Во всех режимах работают **Drive**, **Tone**, **Level** и **Bypass**. Через **Open circuit → Custom control** можно вывести на корпус ручку из таблицы или частоту среза выходного фильтра. Чтобы убрать её, выбери **None**. У каждого режима свои настройки цепи и назначение ручки. Они сохраняются в проекте DAW. Дополнительная ручка использует общий параметр автоматизации **Custom control**.

## Сборка

Нужны CMake 3.24+ и компилятор C++20. Для команд macOS ниже также нужен Ninja. CMake скачает зафиксированную версию JUCE. Если копия JUCE уже есть локально, передай `-DFETCHCONTENT_SOURCE_DIR_JUCE=/путь/к/JUCE` при конфигурации.

### macOS

Установи Xcode Command Line Tools, затем из корня проекта выполни:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --target Breadboard_VST3
```

Скопируй `build/Breadboard_artefacts/Release/VST3/Breadboard.vst3` целиком в `~/Library/Audio/Plug-Ins/VST3` и обнови список плагинов в DAW.

### Windows x64

Установи Visual Studio 2022 или Build Tools 2022 с MSVC и Windows SDK. В PowerShell из корня проекта выполни команды

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64
```

Скопируй папку `build\msvc\Breadboard_artefacts\Release\VST3\Breadboard.vst3` целиком в `C:\Program Files\Common Files\VST3` и обнови список плагинов. В FL Studio открой **Options → Manage plugins → Find installed plugins**. В REAPER сканирование VST находится в **Preferences → Plug-ins → VST**.

## Проверка на слух

Импортируй DI WAV на дорожку, добавь Breadboard первым эффектом и зацикли фрагмент. Начни с [Guitar-TECHS](https://zenodo.org/records/14963133) (DI из `P3_music.zip`, CC BY 4.0) или [FreePats Electric Guitar Direct](https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html#FSBS_Electric_Guitar_Direct) (CC0). При сравнении настроек выровняй громкость ручкой **Level**. Для звука полного гитарного тракта можно поставить симулятор усилителя и кабинета после педали.

## DSP

Последовательность обработки: однополюсный входной ФВЧ → усиление → нелинейный клиппинг → удаление DC → Tone → опциональный ФНЧ → Level. Номинал входного конденсатора задаёт частоту среза RC-фильтра с сопротивлением 82 кОм. Нелинейные каскады используют аналитические приближения. Обработка выполняется с оверсемплингом 4×. Переключения режимов и параметров сглаживаются, а bypass учитывает задержку оверсемплинга.

## Лицензия

Код Breadboard распространяется под [GNU AGPL-3.0](LICENSE). [JUCE](https://github.com/juce-framework/JUCE/blob/8.0.12/LICENSE.md) используется по условиям AGPLv3. Встроенный в JUCE [VST3 SDK](https://github.com/juce-framework/JUCE/blob/8.0.12/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt) распространяется по MIT. Условия и уведомления зависимостей доступны в их исходниках.
