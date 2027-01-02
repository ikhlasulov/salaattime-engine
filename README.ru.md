<p align="center">
  <img src="README/logo.png" alt="Salaat Time Engine" width="160"/>
</p>

<h1 align="center">Salaat Time Engine</h1>

<p align="center">
  Движок расчёта времени молитв для Salaat Time 3.0.<br>
  Нативная DLL на C, построенная на Islamic Tools and Libraries (ITL).
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="Лицензия: GPL v3"/></a>
  <a href="itl/COPYING"><img src="https://img.shields.io/badge/ITL-LGPL--2.1-orange.svg" alt="ITL: LGPL-2.1"/></a>
  <a href="https://www.gnu.org/software/make/"><img src="https://img.shields.io/badge/build-MinGW%20%2F%20zig-007ACC" alt="Сборка: MinGW / zig"/></a>
  <a href="https://github.com/ikhlasulov/salaattime-engine/releases"><img src="https://img.shields.io/github/v/release/ikhlasulov/salaattime-engine?label=release" alt="Последний релиз"/></a>
</p>

<p align="center">
  <a href="README.md">English</a> · <a href="README.ru.md">Русский</a>
</p>

## Обзор

**Salaat Time Engine** — 32-битная Windows DLL, которая рассчитывает время
молитв для **Salaat Time 3.0**. Это drop-in замена оригинальной
`SalaatTime.dll`: те же шесть экспортов, те же VB6-структуры и тот же
интерфейс `__stdcall`, поэтому немодифицированное приложение загружает её без
изменений.

Движок собран из исходников Islamic Tools and Libraries (ITL), которые лежат
в `itl/`. Обёртка в `src/` преобразует упакованную VB6-структуру `Method`
поле за полем, сохраняет знаковую конвенцию Киблы, которую ожидает интерфейс,
и кэширует результаты на один день.

Репозиторий содержит исходники DLL движка, базу городов (`SalaatTime.xml`)
и архивную копию оригинального бинарника `SalaatTime.exe` с альтернативной
папкой `audio/` (см. [Архив оригинального бинарника](#архив-оригинального-бинарника)).
Установщик — отдельная часть реконструкции. Портативная сборка приложения
находится в папке `Salaat Time/`; её компоненты VB6/ActiveX нужно один раз
зарегистрировать в COM (см. [Портативная сборка](#портативная-сборка)).

## Возможности

- **Оригинальный интерфейс**: `getPrayer`, `getNorthQibla` и четыре COM-заглушки,
  все 32-битные `__stdcall`.
- **Методы расчёта**: Custom, Egyptian, Karachi Shafi, Karachi Hanafi, ISNA,
  MWL и Umm al-Qura, с мазхабом Shafi/Hanafi для Асра.
- **Umm al-Qura**: официальный угол Фаджра 18.5° и 90 минут для Иши после
  Магриба.
- **Свои углы**: заданные пользователем углы Фаджра и Иши сохраняются, а смена
  метода не оставляет значения предыдущего метода.
- **Высокие широты**: методы экстремальных широт ITL 0..15, где `0` — без
  коррекции.
- **Кибла**: знаковый угол, который ожидает немодифицированный интерфейс,
  поэтому компас показывает правильное направление.
- **Астрономия**: движок ITL на основе VSOP87 с поправкой ΔT.
- **Дальние даты**: нет `time_t` и 32-битного epoch, поэтому даты после 2038
  работают.
- **App-local**: без `regsvr32`, без TypeLib и без прав администратора.

## Совместимость

**Salaat Time Engine 3.1.6** заменяет оригинальную `SalaatTime.dll` 2013 года
и экспортирует те же шесть имён:

```text
getPrayer, getNorthQibla,
DllCanUnloadNow, DllGetClassObject, DllRegisterServer, DllUnregisterServer
```

`getPrayer` — `__stdcall` с шестью аргументами; `getNorthQibla` — `__stdcall`
с одним. `SalaatLocation`, `SalaatMethod`, `SalaatDate` и `SalaatPrayerOut`
сохраняют раскладку VB6. Смещения, таблица методов и отличия от бинарника
2013 года описаны в [TECHNICAL.md](TECHNICAL.md).

## Архив оригинального бинарника

Для сохранения в репозитории лежит неизменённый оригинальный `SalaatTime.exe`
из Salaat Time 3.0, база городов `SalaatTime.xml` и альтернативная папка
`audio/` с более качественными WAV-файлами азана и чтения. Они расположены
рядом в корне репозитория:

```text
SalaatTime.exe
SalaatTime.xml
audio/
  Athan Al-Nufais.wav
  Al-Ikhlas Mishary.wav
  Bismi Allah Mishary.wav
```

Оригинальное приложение и его встроенные ресурсы принадлежат их
правообладателю (см. [NOTICE](NOTICE)). Файлы в `audio/` — альтернативное
аудио, предоставленное автором репозитория. На архивный бинарник лицензия GPL
этого репозитория не распространяется.

SHA-256 архивных файлов и данных:

```text
9080bfe996d4f1f9fc7b0be2e3189ce6a0810456278d431c70843c94062be7a5  SalaatTime.exe
7129988920488259fb845330a44059071d8d0fc82ee5ae03893c834d6686e51b  SalaatTime.xml
cd1ca1973c94f597f609e9962f80eb3b9b6c53624fdf797cbaaa9cf32ebff689  audio/Athan Al-Nufais.wav
33a433e10a99480736f7c85110187cafaaabf8c1cd002b7ea0734b92531ad593  audio/Al-Ikhlas Mishary.wav
fe57dfb7158a0517a1735f560a86ed2f87bc041c6c2bce035063d1db604259f6  audio/Bismi Allah Mishary.wav
```

## Установка

### Портативная сборка

В репозитории есть портативная сборка в папке `Salaat Time/`. В ней лежат
`SalaatTime.exe`, `SalaatTime.xml`, последняя `SalaatTime.dll`, необходимые
файлы среды выполнения VB6/OLE и OCX, а также альтернативная папка `audio/`
с WAV-файлами азана и чтения.

Файлы необязательно копировать в системные папки Windows, но компоненты
VB6/ActiveX (`MSCOMCTL.OCX`, `MSCOMCT2.OCX`, `tabctl32.ocx`, `MSSTDFMT.DLL`
и `SalaatTime.dll`) должны быть зарегистрированы в COM, иначе на чистой
Windows или в новом префиксе Wine приложение не запустится:

- **Windows:** нажмите правой кнопкой на `Register.bat` и выберите
  *Запуск от имени администратора*, затем запустите `SalaatTime.exe`. Если
  перенести папку в другое место, запустите `Register.bat` ещё раз.
- **Wine:** запустите `WINE=/path/to/wine ./salaat-time-wine.sh` (или
  `./salaat-time-wine.sh`, если `wine` есть в `PATH`). Скрипт регистрирует
  компоненты в текущем `WINEPREFIX` и запускает `SalaatTime.exe`.

Оригинальный установщик делает то же самое и дополнительно копирует файлы
среды выполнения и OCX в `SysWOW64`/`System32`, а также создаёт записи для
удаления.

### Обновление существующей установки

Скачайте `SalaatTime.dll` из
[релизов](https://github.com/ikhlasulov/salaattime-engine/releases) и
скопируйте рядом с `SalaatTime.exe`:

```text
C:\Program Files (x86)\Salaat Time\SalaatTime.dll
```

Windows загружает DLL из папки приложения раньше системной копии.
Регистрация не нужна: приложение загружает DLL через `LoadLibrary`.

База городов находится в `SalaatTime.xml` в корне репозитория; скопируйте её
рядом с `SalaatTime.exe`, если её ещё нет в папке установки.

Оригинальный установщик также клал копию в `C:\Windows\SysWOW64` (64-битная
Windows) или `C:\Windows\System32` (32-битная Windows). Эта копия не
обязательна: app-local DLL имеет приоритет, а старую системную копию можно
удалить.

## Обновление

Замените `SalaatTime.dll` файлом из нового релиза и перезапустите Salaat Time.
DLL не хранит настройки, поэтому замена файла не меняет конфигурацию
приложения.

## Сборка из исходников

Требования: Linux с `i686-w64-mingw32-gcc` (MinGW-w64) или `zig`; либо Windows
с MinGW-w64. Обычный хостовый `gcc` не создаёт Windows PE DLL.

```bash
git clone https://github.com/ikhlasulov/salaattime-engine.git
cd salaattime-engine
./build.sh
```

Результат: `build/SalaatTime.dll` (32-битная). Скрипт выбирает сначала
`zig cc`, затем `i686-w64-mingw32-gcc`. Для трассировки через
`OutputDebugString` запустите `TRACE=1 ./build.sh`.

Тесты в Linux с Wine:

```bash
tests/run.sh
```

Тест покрывает 16 случаев: встроенные методы, свои углы, полярные широты,
Киблу и даты вокруг 2038 и 2100. В Windows соберите `tests/dllhost.c` с MinGW
и запустите `dllhost.exe SalaatTime.dll <case>`.

## Структура проекта

```text
src/          публичный ABI и обёртка над ITL
itl/          исходники ITL (ревизия в itl/COMMIT.txt)
tests/        регрессионный тест и запуск
TECHNICAL.md  ABI, отличия в поведении и заметки по сборке
build.sh      скрипт 32-битной сборки
SalaatTime.exe  архивный оригинальный бинарник Salaat Time 3.0
SalaatTime.xml  база городов
Salaat Time/  портативная сборка (приложение, база, среда выполнения, DLL движка и лаунчеры)
audio/        альтернативные WAV-файлы азана и чтения
```

## Благодарности

Salaat Time Engine — общественная реконструкция, опубликованная с разрешения
правообладателя. Это не официальный релиз, и проект не связан с авторами
оригинала и не поддерживается ими.

- **Движок молитв**: [Islamic Tools and Libraries (ITL)](itl/) от Arabeyes /
  Thamer Mahmoud (LGPL-2.1-or-later).
- **Умм аль-Кура и хиджра**: Fayez Alhargan (KACST).
- **Библиотека хиджры**: Nadim Shaikli.
- **Система сборки**: Samy Al Bahra.
- **Астрономия**: VSOP87 и Jean Meeus, *Astronomical Algorithms*.
- **Основа хиджры**: Nachum Dershowitz и Edward Reingold, *Calendrical
  Calculations*; GNU Emacs `cal-islam.el`.

Оригинальное приложение Salaat Time и его ресурсы принадлежат их
правообладателю. См. [NOTICE](NOTICE).

## Лицензия

Copyright (C) 2026 Ikhlasulov.

Обёртка (`src/`) — свободное ПО по лицензии **GNU General Public License,
версия 3 или новее**; см. [LICENSE](LICENSE). ITL (`itl/`) распространяется
по лицензии **GNU Lesser General Public License, версия 2.1**; см.
[itl/COPYING](itl/COPYING).

## Автор

**Ikhlasulov** — [github.com/ikhlasulov](https://github.com/ikhlasulov)

Предложения, сообщения об ошибках и переводы приветствуются.
