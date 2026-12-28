# Карта проекта prusaslicer

Личный форк PrusaSlicer - программы, которая превращает 3D-модель в команды для принтера
(G-code). Код на C++17, интерфейс на wxWidgets, OpenGL и ImGui.

Карта нужна, чтобы новый агент понял цели, сделанные изменения и устройство кода, не
перечитывая проект целиком. Правила её ведения записаны в `.claude/CLAUDE.md`.

## Цели владельца

- Дорабатывать слайсер самостоятельно, начиная с последней стабильной версии 2.9.8.
- При необходимости вливать к себе новые наработки основного репозитория Prusa. Собственные
  изменения при этом должны сохраняться.
- Фиксировать в этой карте сделанные изменения и сведения, которые владелец попросил запомнить.

## Сделанные изменения

Здесь перечислено всё, чем проект отличается от кода Prusa.

- **27.12.2026, документация для агентов.** Добавлены `PROJECT_MAP.md` и `.claude/CLAUDE.md`.
  Код слайсера не менялся.
- **28.12.2026, меню вместо заголовка окна (Linux).** Раньше GNOME рисовал над меню отдельную
  строку с названием программы. Теперь меню и кнопки окна стоят в одной строке, а название видно
  только в панели задач и при переключении окон. Там же остались имя проекта и звёздочка
  несохранённых изменений. Новый класс `MenuTitleBarFrame`
  (`src/slic3r/GUI/MenuTitleBarFrame.cpp`, `src/slic3r/GUI/MenuTitleBarFrame.hpp`) стоит между
  `DPIFrame` и `MainFrame`, поэтому в `src/slic3r/GUI/MainFrame.hpp` и
  `src/slic3r/GUI/MainFrame.cpp` изменён только базовый класс. На Windows, macOS и GTK 2 он равен
  `DPIFrame`. Файлы добавлены в `src/slic3r/CMakeLists.txt`. Настроек и автоматических тестов нет.
- **28.12.2026, выбор видеокарты (Linux).** Раньше на ноутбуке с двумя видеокартами программа
  рисовала на встроенной Intel. Теперь карту задаёт список "Видеокарта" в настройках приложения, на
  вкладке "Общие": "NVIDIA" (по умолчанию) или "Встроенная". Ключ `graphics_card` в
  `PrusaSlicer.ini`, значения `nvidia` и `integrated`, у просмотрщика G-code свой такой же ключ в
  `PrusaSlicerGcodeViewer.ini`. Список виден, только если загружен драйвер NVIDIA. Выбор
  срабатывает после перезапуска, потому что OpenGL читает его один раз.
  - `select_graphics_card` (`src/slic3r/GUI/GraphicsCard.cpp`, `src/slic3r/GUI/GraphicsCard.hpp`)
    задаёт или убирает переменные `__NV_PRIME_RENDER_OFFLOAD` и `__GLX_VENDOR_LIBRARY_NAME`. Её
    вызывает `GUI_Run` (`src/slic3r/GUI/GUI_Init.cpp`) после чтения настроек и до первого окна.
  - Если на NVIDIA программа не запускается, её можно запустить с
    `__GLX_VENDOR_LIBRARY_NAME=mesa`.
  - Список создаёт `PreferencesDialog::build` (`src/slic3r/GUI/Preferences.cpp`), значение по
    умолчанию задаёт `AppConfig::set_defaults` (`src/libslic3r/AppConfig.cpp`). Автоматических
    тестов нет.
- **28.12.2026, диалоги не тянут за собой главное окно (Linux).** GNOME прикрепляет к главному окну
  диалоги с пометкой "модальный" (настройка `org.gnome.mutter attach-modal-dialogs`, в Ubuntu
  включена). Раньше при перетаскивании такого диалога двигалось и главное окно, а развёрнутое на
  весь экран уменьшалось. Теперь `detach_dialogs_from_parent_windows`
  (`src/slic3r/GUI/DetachedDialogs.cpp`, `src/slic3r/GUI/DetachedDialogs.hpp`) снимает эту пометку
  со всех окон программы. Ввод в главное окно при открытом диалоге по-прежнему блокирует GTK.
  Вызов стоит в `GUI_App::on_init_inner` (`src/slic3r/GUI/GUI_App.cpp`), файлы добавлены в
  `src/slic3r/CMakeLists.txt`. Настроек и автоматических тестов нет.
- **28.12.2026, просмотрщик G-code не падает при запуске.** Ошибка Prusa, есть с версии 2.9.5.
  Раньше после загрузки нового `workflows.json` (список режимов для SLA-принтеров)
  `Sidebar::update_workflow_combobox_if_needed` (`src/slic3r/GUI/Sidebar.cpp`) обращался к вкладке
  принтера, которой в просмотрщике нет. Теперь `Plater::priv::fetch_workflows_file_online_start`
  (`src/slic3r/GUI/Plater.cpp`) в просмотрщике этот файл не скачивает. Настроек и автоматических
  тестов нет.
- **28.12.2026, язык интерфейса не зависит от локалей системы (Linux).** Раньше без установленной
  локали выбранного языка программа показывала "Switching language failed" и не переключалась, а
  при запуске закрывалась. Настроек и автоматических тестов у изменения нет. Теперь:
  - `GUI_App::load_language` (`src/slic3r/GUI/GUI_App.cpp`) берёт перевод из словаря программы, а
    формат чисел и дат - из системной локали. Если локаль языка установлена, используется она, как
    и раньше. Язык интерфейса хранится отдельно от локали в `GUI_App::m_language_info`
    (`src/slic3r/GUI/GUI_App.hpp`), от него зависят шрифты, ссылки и отметка в списке языков.
  - `replace_missing_system_locale` (`src/CLI/Setup.cpp`) подставляет `C.UTF-8`, если локаль из
    настроек системы не установлена. Раньше программа в этом случае не запускалась.
  - `I18N::translate_standard_buttons` (`src/slic3r/GUI/I18N.cpp`, `src/slic3r/GUI/I18N.hpp`)
    берёт тексты кнопок вроде "Отмена" из словаря программы, а не из словарей GTK.
- **28.12.2026, сочетания клавиш работают после смены языка (Linux).** Ошибка Prusa, повторена на
  чистой 2.9.8. Раньше дерево разделов на скрытой вкладке настроек забирало фокус, и нажатия
  клавиш терялись до щелчка мышью. Теперь обработчик выбора раздела в `Tab::create_preset_tab`
  (`src/slic3r/GUI/Tab.cpp`) ставит фокус, только если дерево видно на экране. Настроек и
  автоматических тестов нет.
- **28.12.2026, удалено окно "Send system info" и отправка сведений о компьютере.** Раньше при
  первом запуске новой версии программа предлагала отправить в Prusa данные о системе, процессоре,
  мониторах и OpenGL. Теперь удалены `src/slic3r/GUI/SendSystemInfoDialog.cpp` и
  `src/slic3r/GUI/SendSystemInfoDialog.hpp`, их вызов в `GUI_App::post_init`
  (`src/slic3r/GUI/GUI_App.cpp`), записи в `src/slic3r/CMakeLists.txt` и
  `resources/localization/list.txt`, а также функция `platform_flavor_to_string`
  (`src/libslic3r/Platform.cpp`, `src/libslic3r/Platform.hpp`), которую вызывало только это окно.
  Ключ `version_system_info_sent` в `PrusaSlicer.ini` больше не читается и не пишется. Окно
  "System Info" в меню Help осталось, оно ничего не отправляет. Если Prusa изменит удалённые
  файлы, при слиянии будет конфликт, его решение - оставить их удалёнными. Автоматических тестов
  нет.
- **28.12.2026, новые версии проверяются в этом форке.** Раньше программа читала список версий с
  сайта Prusa и предлагала чужие выпуски, например 3.0.0-beta1. Теперь она читает файл
  `PrusaSlicer.version` из ветки `main` репозитория `availov/PrusaSlicer`. Адрес задан в
  `VERSION_CHECK_URL` (`src/libslic3r/AppConfig.cpp`), ссылка в уведомлении о предварительной
  версии - в `GUI_App::on_init_inner` (`src/slic3r/GUI/GUI_App.cpp`). Обе ведут в форк. Формат
  файла прежний, его разбирает `AppUpdater::priv::parse_version_string`
  (`src/slic3r/Utils/AppUpdater.cpp`). Профили принтеров по-прежнему обновляются с сайта Prusa.
  Новых настроек и автоматических тестов нет.
- **28.12.2026, колесо мыши не меняет значения в полях.** Раньше при прокрутке страницы настроек
  менялось числовое поле или список, над которым оказался указатель. Теперь прокручивается страница,
  а значение остаётся прежним. Из `SpinInput` и `SpinInputDouble`
  (`src/slic3r/GUI/Widgets/SpinInput.cpp`) обработчик колеса удалён, а
  `ComboBox::mouseWheelMoved` (`src/slic3r/GUI/Widgets/ComboBox.cpp`) передаёт событие странице. Эти
  классы используются во всех настройках. Системное поле положения цвета в
  `FullSpectrumDialog::rebuild_stop_rows` (`src/slic3r/GUI/FullSpectrumDialog.cpp`) колесо
  игнорирует. Настроек и автоматических тестов нет.
- **28.12.2026, отдельный словарь форка.** Тексты, которых нет у Prusa, лежат в
  `resources/localization/ru/SlicerFork.po` и `resources/localization/ru/SlicerFork.mo`. Словарь
  подключает `GUI_App::load_language`. Файлы Prusa не меняются, поэтому при слиянии не конфликтуют.

## Важные сведения

- **Интерфейс 2.9.x не переходит в 3.0.** В ветке `upstream/master` (3.0.0-beta1) каталог
  `src/slic3r` остался в репозитории, но не подключён в `src/CMakeLists.txt` и не собирается.
  Интерфейс там написан заново в `src/slic3r-shared`, `src/slic3r-app-yoga`,
  `src/slic3r-app-desktop` и соседних каталогах. Доработки в `src/slic3r` при переходе на 3.0
  придётся писать заново.
- **Ядро в 3.0 сильно переработано.** `src/libslic3r` собирается и там, но отличается от 2.9.8
  в 635 файлах, а стандарт языка повышен до C++20. Доработки ядра придётся переносить вручную.
- **Папка настроек общая с обычным PrusaSlicer.** Собственная сборка читает и пишет ту же папку
  `~/.config/PrusaSlicer`, что и официальная программа. Отдельную папку задаёт параметр запуска
  `--datadir`.
- **Внутренние надписи окна выбора файлов рисует GTK.** Это "Recent", "Home", "Name" и подобные.
  Они переводятся, только если в системе есть словарь GTK для нужного языка (для русского пакет
  `language-pack-gnome-ru`). Словарь PrusaSlicer на них не влияет.

## Репозиторий и слияния

База: тег `version_2.9.8` (коммит `9d6d12461f`). Всё, что отличается от неё, сделано в этом
форке.

| Имя | Что это |
|---|---|
| `origin` | форк https://github.com/availov/PrusaSlicer, публичный |
| `upstream` | репозиторий Prusa https://github.com/prusa3d/PrusaSlicer |
| `main` | рабочая ветка с доработками |
| `upstream/stable` | стабильная линия 2.9.x, сейчас совпадает с `version_2.9.8` |
| `upstream/master` | разработка 3.0, сейчас 3.0.0-beta1 |

Линии 2.9.x и 3.0 разошлись после `version_2.9.6`. Обновления 2.9.x берутся из `stable`:

```
git fetch upstream --tags && git merge upstream/stable
```

Выпуск своей версии: поднять номер в `version.inc` (`SLIC3R_VERSION`), записать тот же номер в
строку `release` файла `PrusaSlicer.version` и отправить `main` в `origin`. Программы с меньшим
номером предложат открыть страницу выпусков форка. Готовые файлы программы, если они нужны,
прикладываются к выпуску на этой странице. Теги `version_3.0.0-*` в `origin` скопированы у Prusa и
на проверку не влияют.

Пробное слияние чистой 2.9.8 с `upstream/master` 27.12.2026 дало 43 конфликта. В
`upstream/master` есть свои `CLAUDE.md` и `.claude/rules/`. Инструкция этого форка лежит в
`.claude/CLAUDE.md`, поэтому с ними не конфликтует.

## Устройство кода

### Каталоги

| Путь | Содержимое |
|---|---|
| `src/PrusaSlicer.cpp`, `src/CLI/` | точка входа и командная строка, начало в `Slic3r::CLI::run` (`src/CLI/Run.cpp`) |
| `src/libslic3r/` | ядро: модель, настройки, нарезка, G-code. От интерфейса не зависит |
| `src/slic3r/GUI/` | окна, 3D-сцена, вкладки настроек |
| `src/slic3r/Utils/` | отправка на принтеры, сеть, обновление профилей, отмена действий |
| `src/libvgcode/` | отрисовка G-code в предпросмотре |
| `src/slic3r-arrange/`, `src/slic3r-arrange-wrapper/` | расстановка моделей на столе |
| `src/libseqarrange/` | расстановка для печати моделей по очереди |
| `src/occt_wrapper/` | чтение файлов STEP |
| `bundled_deps/` | сторонние библиотеки, исходники которых лежат в репозитории |
| `deps/` | сценарии сборки внешних библиотек (Boost, wxWidgets, CGAL и другие) |
| `resources/` | профили принтеров, иконки, шейдеры, переводы |
| `tests/` | тесты на Catch2 |

### Путь от модели до G-code

Для печати пластиком (FFF) работа идёт в таком порядке:

1. `Print::apply` (`src/libslic3r/PrintApply.cpp`) сравнивает новую модель и настройки с
   прежними и сбрасывает только устаревшие шаги расчёта.
2. `Print::process` (`src/libslic3r/Print.cpp`) выполняет шаги для каждой модели:
   - `PrintObject::slice` (`src/libslic3r/PrintObjectSlice.cpp`) режет модель на слои;
   - `PrintObject::make_perimeters` (`src/libslic3r/PrintObject.cpp`) строит периметры;
   - `PrintObject::infill` (`src/libslic3r/PrintObject.cpp`) готовит области и строит заполнение;
   - `PrintObject::ironing`, `PrintObject::generate_support_spots`,
     `PrintObject::generate_support_material` (`src/libslic3r/PrintObject.cpp`) отвечают за
     разглаживание, поиск мест без опоры и поддержки.
3. Там же для всей печати строятся башня очистки, юбка и кайма.
4. `Print::export_gcode` создаёт `GCodeGenerator` (`src/libslic3r/GCode.cpp`). Метод
   `GCodeGenerator::process_layer` пишет G-code одного слоя.
5. Текст слоя проходит обработчики из `src/libslic3r/GCode/` в порядке `SpiralVase`,
   `PressureEqualizer`, `CoolingBuffer`, `GCodeFindReplace`. Первые два и последний включаются
   настройками.

Шаги перечислены в `PrintStep` и `PrintObjectStep` (`src/libslic3r/Print.hpp`). Какие шаги
зависят друг от друга, задают `Print::invalidate_step` и `PrintObject::invalidate_step`.

Фотополимерная печать (SLA) устроена отдельно: `src/libslic3r/SLAPrint.cpp`,
`src/libslic3r/SLAPrintSteps.cpp`, `src/libslic3r/SLA/`.

### Где искать функцию ядра

| Что | Где |
|---|---|
| Периметры | `src/libslic3r/PerimeterGenerator.cpp`: `process_arachne` (переменная ширина линии), `process_classic` |
| Алгоритм Arachne | `src/libslic3r/Arachne/` |
| Рисунки заполнения | `src/libslic3r/Fill/`, выбор класса в `Fill::new_from_type` (`src/libslic3r/Fill/FillBase.cpp`) |
| Обычные поддержки | `src/libslic3r/Support/SupportMaterial.cpp` |
| Древовидные и органические поддержки | `src/libslic3r/Support/TreeSupport.cpp`, `src/libslic3r/Support/OrganicSupport.cpp` |
| Шов | `src/libslic3r/GCode/SeamPlacer.cpp` и файлы `Seam*.cpp` в том же каталоге |
| Перемещения без печати | `src/libslic3r/GCode/Travels.cpp`, `src/libslic3r/GCode/AvoidCrossingPerimeters.cpp` |
| Охлаждение и замедление слоя | `src/libslic3r/GCode/CoolingBuffer.cpp` |
| Башня очистки и порядок инструментов | `src/libslic3r/GCode/WipeTower.cpp`, `src/libslic3r/GCode/ToolOrdering.cpp` |
| Расчёт времени печати и данные предпросмотра | `src/libslic3r/GCode/GCodeProcessor.cpp` |
| Кайма | `src/libslic3r/Brim.cpp` |
| Нечёткая поверхность | `src/libslic3r/Feature/FuzzySkin/` |
| Смешивание цветов виртуальными экструдерами | `src/libslic3r/Feature/FullSpectrum/` |
| Модель и её части | `src/libslic3r/Model.hpp`: `Model`, `ModelObject`, `ModelVolume`, `ModelInstance` |
| Чтение и запись файлов | `src/libslic3r/Format/`, проекты в `src/libslic3r/Format/3mf.cpp` |

Координаты ядра - целые 32-битные числа `coord_t`, единица равна 1 нм. В миллиметры и обратно их
переводят `unscale` и `scale_` (`src/libslic3r/libslic3r.h`). Предел координаты - около 2147 мм
в каждую сторону.

### Как добавить настройку печати

1. Описать ключ, тип, подпись и значение по умолчанию в `PrintConfigDef::init_fff_params`
   (`src/libslic3r/PrintConfig.cpp`).
2. Добавить поле в класс настроек (`src/libslic3r/PrintConfig.hpp`): `PrintRegionConfig` для
   части модели, `PrintObjectConfig` для модели, `PrintConfig` или `GCodeConfig` для всей печати.
3. Добавить ключ в список профиля (`src/libslic3r/Preset.cpp`): `s_Preset_print_options`,
   `s_Preset_filament_options` или `s_Preset_printer_options`.
4. Указать, какие шаги пересчитывать: в `PrintObject::invalidate_state_by_config_options`
   (`src/libslic3r/PrintObject.cpp`) для модели и её частей, в
   `Print::invalidate_state_by_config_options` (`src/libslic3r/Print.cpp`) для всей печати. Если
   ключа там нет, при его изменении пересчитываются все шаги.
5. Вывести поле на вкладку в `TabPrint::build`, `TabFilament::build` или `TabPrinter::build_fff`
   (`src/slic3r/GUI/Tab.cpp`).
6. Если поле зависит от других настроек, включать и выключать его в
   `ConfigManipulation::toggle_print_fff_options` (`src/slic3r/GUI/ConfigManipulation.cpp`).

Для настройки со списком значений нужны ещё `enum` в `src/libslic3r/PrintConfig.hpp` и таблица
имён через `CONFIG_OPTION_ENUM_DEFINE_STATIC_MAPS` в `src/libslic3r/PrintConfig.cpp`. Старые
имена ключей переводит в новые `PrintConfigDef::handle_legacy`.

### Интерфейс

| Что | Где |
|---|---|
| Запуск приложения | `GUI_App::on_init_inner` (`src/slic3r/GUI/GUI_App.cpp`) |
| Главное окно | `src/slic3r/GUI/MainFrame.cpp` |
| Строка с меню и кнопками окна в Linux | `src/slic3r/GUI/MenuTitleBarFrame.cpp` |
| Отвязка диалогов от главного окна в Linux | `src/slic3r/GUI/DetachedDialogs.cpp` |
| Выбор видеокарты в Linux | `src/slic3r/GUI/GraphicsCard.cpp` |
| Настройки приложения | `src/slic3r/GUI/Preferences.cpp` |
| Числовые поля и списки | `src/slic3r/GUI/Widgets/SpinInput.cpp`, `src/slic3r/GUI/Widgets/ComboBox.cpp` |
| Рабочий стол: модели, загрузка, экспорт | `src/slic3r/GUI/Plater.cpp`, логика в `Plater::priv` |
| Боковая панель | `src/slic3r/GUI/Sidebar.cpp` |
| Вкладки настроек | `src/slic3r/GUI/Tab.cpp` |
| 3D-сцена | `src/slic3r/GUI/GLCanvas3D.cpp` |
| Предпросмотр G-code | `src/slic3r/GUI/GUI_Preview.cpp`, `src/slic3r/GUI/GCodeViewer.cpp` |
| Инструменты над моделью | `src/slic3r/GUI/Gizmos/`, список в `src/slic3r/GUI/Gizmos/GLGizmosManager.hpp` |
| Долгие фоновые операции | `src/slic3r/GUI/Jobs/` |
| Уведомления | `src/slic3r/GUI/NotificationManager.cpp` |
| Отправка на принтер | `PrintHost::get_print_host` (`src/slic3r/Utils/PrintHost.cpp`) |

Нарезка идёт в отдельном потоке. `Plater::priv::update_background_process` передаёт модель и
настройки в `Print::apply`, `Plater::priv::restart_background_process` запускает поток, а
`BackgroundSlicingProcess::process_fff` (`src/slic3r/GUI/BackgroundSlicingProcess.cpp`) выполняет
расчёт и экспорт. Результат приходит в окно событиями `on_slicing_update`,
`on_slicing_completed` и `on_process_completed` класса `Plater::priv`.

Тексты интерфейса оборачиваются в `_L` или `_u8L` (`src/slic3r/GUI/I18N.hpp`). Язык загружает
`GUI_App::load_language`. Переводы лежат в
`resources/localization/`, порядок работы с ними описан в `doc/Localization_guide.md`.

Перевод новых текстов форка дописывается в `resources/localization/ru/SlicerFork.po`. После этого
словарь собирается командой из пакета `gettext`:

```
msgfmt --check-format -o resources/localization/ru/SlicerFork.mo resources/localization/ru/SlicerFork.po
```

### Данные на диске

- `~/.config/PrusaSlicer/PrusaSlicer.ini` хранит настройки программы, их читает
  `src/libslic3r/AppConfig.cpp`.
- Каталоги `print`, `filament`, `printer` и `physical_printer` рядом с этим файлом хранят
  профили пользователя, каталог `vendor` - установленные профили производителей.
- `resources/profiles/` содержит профили производителей, которые поставляются с программой.
- Проект `.3mf` - это архив. Настройки печати лежат в нём в `Metadata/Slic3r_PE.config`,
  настройки моделей - в `Metadata/Slic3r_PE_model.config`.

## Сборка и запуск

Полная инструкция Prusa: `doc/How to build - Linux et al.md`. Команды выполняются из корня
проекта.

Сборка лежит вне проекта, в `/media/yura/data/prusaslicer-build`. Если раздел `/media/yura/data` не
подключён, программа не запустится.

Пакеты для Ubuntu 24.04. `libtool` и `libhidapi-dev` в инструкции Prusa не указаны, но без первого
не собирается MPFR, а без второго не настраивается слайсер:

```
sudo apt-get install -y git build-essential autoconf libtool cmake libglu1-mesa-dev libgtk-3-dev libdbus-1-dev libwebkit2gtk-4.1-dev libhidapi-dev texinfo
```

Внешние библиотеки. Команда нужна при первой сборке и после изменений в `deps/`, например после
слияния с Prusa. Готовый каталог `deps/destdir` внутри сборки нельзя перемещать:

```
cmake -S deps -B /media/yura/data/prusaslicer-build/deps -DDEP_WX_GTK3=ON && cmake --build /media/yura/data/prusaslicer-build/deps
```

Слайсер, первая сборка:

```
cmake -S . -B /media/yura/data/prusaslicer-build/app -DSLIC3R_STATIC=1 -DSLIC3R_GTK=3 -DSLIC3R_PCH=OFF -DCMAKE_PREFIX_PATH=/media/yura/data/prusaslicer-build/deps/destdir/usr/local && cmake --build /media/yura/data/prusaslicer-build/app -j10
```

Пересборка после изменения кода:

```
cmake --build /media/yura/data/prusaslicer-build/app -j10
```

Запуск - из меню приложений, пункт PrusaSlicer, или командой:

```
/media/yura/data/prusaslicer-build/app/src/prusa-slicer
```

Пункт меню задаёт файл `~/.local/share/applications/PrusaSlicer.desktop`. В нём полные пути к
программе в папке сборки и к значку `resources/icons/PrusaSlicer_192px.png`, поэтому после
пересборки из меню сразу открывается новая версия. При переносе сборки или проекта пути нужно
исправить. Имя файла то же, что у встроенной функции интеграции
(`DesktopIntegrationDialog::perform_desktop_integration` в
`src/slic3r/GUI/DesktopIntegrationDialog.cpp`): она перезапишет этот файл, а не создаст второй.

- Состояние на 27.12.2026: версия 2.9.8 собрана, все 7 наборов тестов проходят, окно открывается,
  тестовый кубик нарезается из окна и из командной строки.
- Промежуточные файлы внешних библиотек (5,5 ГБ) удалены, пересборке слайсера они не нужны.
  Архивы исходников сохранены в `deps/downloads` внутри сборки. При пересборке библиотек все они
  компилируются заново, а скачиваются только те, у которых сменилась версия.
- Сборка внешних библиотек оставляет в `~/.cmake/packages` записи `Eigen3` и `OpenCASCADE` со
  ссылками на промежуточные каталоги. После удаления этих каталогов записи тоже нужно удалить.
- Программа берёт ресурсы по ссылке `app/resources` внутри сборки, которая ведёт в каталог
  `resources` проекта. Поэтому каталог проекта нельзя перемещать без пересборки.
- Параметр `-DSLIC3R_GUI=no` собирает только консольную версию, `-DCMAKE_BUILD_TYPE=Debug`
  включает внутренние проверки `assert`.

## Тесты

Тесты собираются вместе со слайсером. Все сразу запускает первая команда, один набор - вторая:

```
ctest --test-dir /media/yura/data/prusaslicer-build/app -j8 --output-on-failure
```

```
/media/yura/data/prusaslicer-build/app/tests/fff_print/fff_print_tests
```

Набор `libseqarrange_tests` при запуске через `ctest` создаёт в `src/libseqarrange/` файлы
`polygon_test_*.svg`, `preprocess_test_*.svg` и `sequential_test_*.svg`. В репозиторий они не
входят, после тестов их нужно удалять.

| Набор | Что проверяет |
|---|---|
| `tests/libslic3r/` | геометрию, настройки, чтение файлов |
| `tests/fff_print/` | нарезку и G-code для печати пластиком |
| `tests/sla_print/` | фотополимерную печать |
| `tests/arrange/`, `src/libseqarrange/test/` | расстановку моделей |
| `tests/thumbnails/` | миниатюры в G-code |
| `tests/slic3rutils/` | вспомогательный код интерфейса |

В `tests/fff_print/test_data.hpp` есть готовые модели `TestMesh` и функция `Slic3r::Test::slice`,
которая нарезает модель с заданными настройками и возвращает G-code текстом.
