<h1 align="center">⚡ VIBE CODED / ВАЙБ-КОД ⚡</h1>
<p align="center"><strong>🇷🇺 Русский</strong> · <a href="README.md">English</a></p>

# GigaClevo 0.4

**Симбиоз clevo-drivers и gigactl для оригинального TUXEDO Control Center.**

✅ Проверено на **GIGABYTE G6 KF** с Arch Linux (0.4-1).

GigaClevo — Linux-драйвер DKMS для управления RGB-подсветкой, вентиляторами и мониторингом оборудования ноутбуков Gigabyte на базе Clevo.

## Как это работает

- **clevo-drivers** предоставляет управление оборудованием через ACPI/WMI и интерфейсы Linux, используемые TUXEDO Control Center.
- **gigactl** предоставляет исследованный протокол EC для чтения температур, оборотов и PWM, а также опционального прямого управления RGB.
- **GigaClevo** объединяет эти возможности в одном драйвере. Вентиляторы управляются через ACPI, RGB по умолчанию также через ACPI. Интерфейсы Linux LED и hwmon совместимы с оригинальным TCC.

## Преимущества

- Бесшовная подсветка от включения до рабочего стола, автоматическое сохранение цвета и отсутствие белой вспышки на проверенном G6 KF.
- Профили коррекции RGB для более естественных цветов.
- Независимое управление CPU/GPU-вентиляторами, мониторинг температур и оборотов через TCC.
- Возврат к автоматическому охлаждению прошивки при обнаружении ошибок датчиков или управления.

Для лучшего пользовательского опыта установите оригинальный [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center). Он предоставляет графические настройки подсветки и кривых вентиляторов. Базовые интерфейсы Linux и автоматическое охлаждение прошивки доступны без TCC, но самостоятельный режим пока не проверен полностью.

## Скачать

[Последний релиз и контрольные суммы](https://github.com/misha908473-sketch/GigaClevo/releases/latest)

| Дистрибутив | Установка пакета 0.4-2 |
|---|---|
| Arch Linux x86_64 | `sudo pacman -U ./gigaclevo-dkms-0.4-2-x86_64.pkg.tar.zst` |
| Debian amd64 | `sudo apt install ./gigaclevo-dkms_0.4-2_amd64.deb` |
| Fedora x86_64 | `sudo dnf install ./gigaclevo-dkms-0.4-2.fc.x86_64.rpm` |

Нужны DKMS и подходящие заголовки ядра. Сохраните рабочий пакет драйвера, остановите TCC перед обновлением и удалите конфликтующие модули, установленные вручную. Перед перезагрузкой проверьте `dkms status` для своего ядра. При Secure Boot может понадобиться подпись модулей. Для отката доступен проверенный пакет Arch 0.4-1.

Все три пакета 0.4-2 собраны и проверены на имитации оборудования. Установка на Debian/Fedora и аппаратное испытание этой ревизии пока не проводились.

## Полезные команды

- `gigaclevo status` — текущее состояние оборудования и RGB.
- `gigaclevo rgb-profile` — текущий профиль коррекции.
- `sudo gigaclevo rgb-profile balanced` — выбор промежуточного профиля; также доступны clevo и native.

Обычные изменения и сохранение цвета выполняются автоматически через TCC. Для разработки используйте `make test` и `make modules KDIR=/path/to/kernel/headers`.

## Благодарности

[tuxedo-drivers](https://gitlab.com/tuxedocomputers/development/packages/tuxedo-drivers) · [clevo-drivers](https://github.com/nick42d/clevo-drivers) · [gigactl](https://github.com/smairio/gigactl) · [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center)

GPL-2.0-or-later. Лицензия в [LICENSE](LICENSE).
