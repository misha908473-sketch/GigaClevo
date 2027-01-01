#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -eu
root=$(mktemp -d "$PWD/.build/mock.XXXXXX")
cd "$root"
mkdir -p control/hwmon/hwmon0 led state
sed -e 's|^control=.*|control=control|' -e 's|^led=.*|led=led|' \
    -e 's|^state=.*|state=state/rgb|' -e 's/^ *pid=$(systemctl .*/        pid=123/' \
    ../../gigaclevo > cli
! grep -Eq '/sys/|systemctl|/var/' cli || exit 1
echo 'fans=EC rgb=EC mode=manual owner=123 watchdog=active fault=none' > control/status
hw=control/hwmon/hwmon0
echo tuxedo > "$hw/name"
for i in 1 2; do
    echo 128 > "control/fan${i}_pwm"
    echo 3000 > "$hw/fan${i}_input"
    echo 43000 > "$hw/temp${i}_input"
    echo "fan$i" > "$hw/fan${i}_label"
done
echo '255 0 128' > led/multi_intensity
echo 255 > led/brightness
bash cli status > result
grep -Fx 'TCC control: active' result
grep -Fx 'fan2  43°C  3000 RPM  50% PWM' result
grep -Fx 'RGB #FF0080  brightness 100%' result
bash cli save-rgb
echo 0 > led/brightness
bash cli restore-rgb
[[ $(<led/brightness) == 255 ]]
echo '256 0 0 123' > state/rgb
if bash cli restore-rgb; then exit 1; fi
[[ $(<led/brightness) == 255 ]]
sed -i s/owner=123/owner=12/ control/status
bash cli status | grep -Fx 'TCC control: not confirmed'

echo clevo > control/rgb_profile
echo 1 > control/boot_effect_supported
touch control/boot_effect
echo '255 0 128' > led/multi_intensity
echo 123 > led/brightness
bash cli rgb-profile balanced
[[ $(<control/rgb_profile) == balanced && $(<led/brightness) == 123 ]]
if bash cli rgb-profile invalid; then exit 1; fi
bash cli boot-effect override
[[ $(<control/boot_effect) == 1 ]]
bash cli boot-effect default
[[ $(<control/boot_effect) == 0 ]]
echo 0 > control/boot_effect_supported
if bash cli boot-effect override; then exit 1; fi
[[ $(<control/boot_effect) == 0 ]]
bash cli save-rgb
echo native > control/rgb_profile
echo 0 > led/brightness
bash cli restore-rgb
[[ $(<control/rgb_profile) == balanced && $(<led/brightness) == 123 ]]
echo 0 > led/rgb_ready
echo '255 255 255' > led/multi_intensity
echo 99 > led/brightness
bash cli save-rgb
[[ $(<state/rgb) == '255 0 128 123' ]]
bash cli status | grep -Fx 'RGB: firmware color preserved until first explicit color'
echo 1 > led/rgb_ready
echo '163 95 17' > led/multi_intensity
bash cli save-rgb
[[ $(<state/rgb) == '163 95 17 99' ]]

# An old 0.3 snapshot cannot override the firmware on first 0.4 boot.
echo '255 255 255' > led/multi_intensity
echo 12 > led/brightness
bash cli restore-tracked-rgb
[[ $(<led/brightness) == 12 ]]
# Run the tracker only against mock files, then verify its persistent output.
echo '163 95 17' > led/multi_intensity
echo 99 > led/brightness
timeout 3 bash cli track-rgb || [[ $? == 124 ]]
[[ -f state/rgb.tracked && $(<state/rgb) == '163 95 17 99' ]]
echo 0 > led/brightness
bash cli restore-tracked-rgb
[[ $(<led/brightness) == 99 && $(<led/multi_intensity) == '163 95 17' ]]
