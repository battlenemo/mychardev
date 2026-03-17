#!/bin/bash
# Bash script to test partial read of /dev/mychardev

DEVICE=/dev/mychardev

# 檢查 device 是否存在
if [ ! -e "$DEVICE" ]; then
    echo "Error: $DEVICE not found. Make sure the driver is loaded."
    exit 1
fi

# 打開 fd 3
exec 3<"$DEVICE"

echo "Reading 5 bytes at a time from $DEVICE:"

while true; do
    # 讀 5 bytes
    read -n 5 chunk <&3

    # 如果沒資料就跳出
    if [ -z "$chunk" ]; then
        echo "EOF reached."
        break
    fi

    echo "Chunk read: $chunk"
done

# 關閉 fd 3
exec 3<&-
