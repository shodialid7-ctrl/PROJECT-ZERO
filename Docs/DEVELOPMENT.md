# PROJECT ZERO на Windows x64

## Запуск из исходников

1. Скачайте [ZIP рабочей ветки](https://github.com/shodialid7-ctrl/PROJECT-ZERO/archive/refs/heads/feature/ue5-foundation.zip) из своего аккаунта GitHub и распакуйте его целиком в доступную для записи папку. Для Git подойдёт команда `git clone --branch feature/ue5-foundation https://github.com/shodialid7-ctrl/PROJECT-ZERO.git`.
2. В Epic Games Launcher откройте **Unreal Engine → Библиотека** и посмотрите номер установленного движка. Для этой ветки ориентиром служит UE 5.9. В Visual Studio Installer проверьте «Разработка игр на C++», средства MSVC x64/x86 и Windows SDK.
3. Закройте другие экземпляры редактора с этим проектом. Дважды щёлкните **Start-ProjectZero.cmd** рядом с `PROJECT_ZERO.uproject`. Дождитесь компиляции модуля. Первая загрузка может занять дополнительное время из-за шейдеров.
4. Скрипт запускает игру через UnrealEditor с флагом `-game` в окне 1280 × 720. Для этого режима нужен установленный движок. Самостоятельная сборка описана ниже.

Конфигурация для проверки взята из [примечаний Epic к UE 5.9, Platform SDK Upgrades](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-9-release-notes#platformsdkupgrades). Epic рекомендует Visual Studio 2026, MSVC 14.50 и указывает Windows SDK 10.0.26100.0 по умолчанию. Для VS 2026 указан .NET 10. Минимальные версии для Windows включают VS 2022 17.14, MSVC 14.38 и Windows SDK 10.0.22621.0. Дополнительный старый набор v143 сам по себе не гарантирует совместимость.

**Статус проверки.** В рабочей среде Linux нет Windows, Visual Studio и UE. Команды ниже требуют проверки на ПК с UE 5.9. Успех сборки, запуск карты, прохождение и FPS пока не подтверждены.

## Как выбрать движок или открыть редактор

В адресной строке Проводника в папке проекта введите `cmd` и нажмите Enter. Ниже приведены независимые варианты. Замените путь на свой, указывая папку, внутри которой находится каталог `Engine`.

```bat
Start-ProjectZero.cmd "D:\Epic Games\UE_5.9"
Start-ProjectZero.cmd -editor "D:\Epic Games\UE_5.9"
```

Для повторных запусков из того же окна можно задать переменную.

```bat
set "UE_ROOT=D:\Epic Games\UE_5.9"
Start-ProjectZero.cmd
```

Порядок выбора движка такой — аргумент, затем `UE_ROOT`, затем путь установки 5.9 из реестра и, наконец, `%ProgramFiles%\Epic Games\UE_5.9`. При явном выборе используется именно эта папка. Скрипт не устанавливает компоненты, не правит файл проекта и не выполняет миграцию. В режиме `-editor` нажмите **Play** на карте `/Engine/Maps/Entry`. Геометрия тестового сектора создаётся кодом при старте игры. Вручную расставлять двери и источники света не требуется.

## Если возникла ошибка

| Наблюдение | Что проверить |
| --- | --- |
| Не найдены UnrealEditor.exe или Build.bat | В выбранной папке должны существовать `Engine\Binaries\Win64\UnrealEditor.exe` и `Engine\Build\BatchFiles\Build.bat`. Точный номер версии есть в `Engine\Build\Build.version`. |
| Не создаётся журнал | Распакуйте проект в локальную папку с правами записи и свободным местом для промежуточной сборки. |
| Build failed | Откройте `Saved\Logs\Start-ProjectZero-build.log` и найдите первую ошибку сборки. При повторном запуске журнал заменяется. Передайте код выхода, номер UE и строки вокруг первой ошибки, скрыв личные пути. |
| Ошибка toolchain, SDK или .NET | В Visual Studio Installer выберите «Изменить» и проверьте требуемую версию из сообщения UnrealBuildTool. При ошибке Live Coding закройте редактор и запустите скрипт снова. |
| Игра закрылась или экран пуст | Проверьте `Saved\Logs\PROJECT_ZERO.log`, текущую карту и `GlobalDefaultGameMode` в `Config\DefaultEngine.ini`. Для отчёта сохраните первые сообщения с Error или Fatal. |

Для диагностики можно выполнить сборку отдельно из корня проекта в `cmd.exe`. Задайте `UE_ROOT` командой выше.

```bat
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" PROJECT_ZEROEditor Win64 Development -Project="%CD%\PROJECT_ZERO.uproject" -WaitMutex
```

## Самостоятельная Windows-сборка

1. Проверьте запуск из исходников, затем закройте игру и редактор. Убедитесь, что на диске проекта хватает места и для промежуточных файлов, и для полной копии игры.
2. Дважды щёлкните **Package-Windows.cmd**. Если движок установлен в другой папке, из окна `cmd.exe` выполните `Package-Windows.cmd "D:\Epic Games\UE_5.9"`. Выбор движка работает так же, как при запуске.
3. Скрипт компилирует модуль редактора, затем запускает Unreal Automation Tool (UAT) в режиме **Win64 Development**. Каждая попытка получает отдельный каталог `Artifacts\Development-<число>-<число>`. В нём лежит общий журнал `Package.log`, а файлы игры попадают в подпапку `Game`. Если каталог уже существует, скрипт останавливается до записи.
4. После успешной упаковки консоль покажет путь к `PROJECT_ZERO.exe`. Скрипт проверяет код выхода UAT, ненулевой размер файла запуска и наличие соседней папки `PROJECT_ZERO\Content\Paks`. Игра не запускается автоматически. Проверьте её вручную и копируйте всю папку, где находится файл запуска.

Если сборка прервана, сохраните код выхода и первую ошибку из `Package.log`. Ошибка подготовки возвращает код 2, отсутствие файла запуска или папки данных после успешного UAT — код 3. При ошибках компилятора или UAT скрипт передаёт их код выхода. Старые сборки и журналы остаются на диске.

### Упаковка вручную и Shipping

При необходимости используйте команды ниже вместо кнопки упаковки. Откройте `cmd.exe` в корне проекта, задайте `UE_ROOT` и выберите для `OUT` новый каталог вне репозитория.

```bat
set "CONFIG=Development"
set "OUT=D:\ZeroBuilds\Test01"
call "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\PROJECT_ZERO.uproject" -noP4 -platform=Win64 -clientconfig=%CONFIG% -build -cook -map=/Engine/Maps/Entry -stage -pak -package -prereqs -archive -archivedirectory="%OUT%" -utf8output
echo Exit code: %ERRORLEVEL%
```

Для проверки Shipping повторите блок с `set "CONFIG=Shipping"` и новым `OUT`. [Операции сборки в документации Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine) объясняют этапы BuildCookRun.

После кода выхода 0 найдите `PROJECT_ZERO.exe` в полученном каталоге. Перенесите всю папку сборки вместе с содержимым `Engine` и `PROJECT_ZERO` на другой ПК. На нём проверьте запуск без редактора, появление геометрии и света, взаимодействие, восстановление после поражения, сохранение после выхода и финал. Зафиксируйте версию движка, конфигурацию и результаты отдельно для каждого запуска.
