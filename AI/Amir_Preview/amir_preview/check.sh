#!/bin/sh
# Read-only checks on the target. No processes are stopped or pins changed.
echo '=== Board ==='
cat /proc/device-tree/model 2>/dev/null
echo
uname -r
echo '=== SPI and GPIO ==='
ls -l /dev/spidev* /sys/class/gpio/export 2>/dev/null
for n in 34 51; do
    if [ -e "/sys/class/gpio/gpio$n" ]; then echo "GPIO $n is already exported"; fi
done
if command -v luckfox-config >/dev/null 2>&1; then luckfox-config show; fi
echo '=== CSI ==='
dmesg | grep -i sc3336 | tail -n 6
for f in /sys/class/video4linux/video*/name; do
    [ -r "$f" ] || continue
    if [ "$(cat "$f")" = rkisp_mainpath ]; then
        base=${f%/name}
        echo "/dev/${base##*/} is rkisp_mainpath"
    fi
done
ls /oem/usr/share/iqfiles/*3336* 2>/dev/null
if pidof rkipc >/dev/null 2>&1; then echo 'rkipc is running'; else echo 'rkipc not found'; fi
