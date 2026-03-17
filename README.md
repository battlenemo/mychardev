# MyCharDev - Linux Character Device Driver

## 功能
- 支援 **write()**：將資料寫入 kernel buffer
- 支援 **read()**：
  - Partial read
  - 偏移累積 (`*offset`)
  - EOF 正確處理
- 多個 file descriptor 支援
- Mutex 保護，避免 race condition
- Kernel log (`printk`) 可觀察每次讀寫

---

## 編譯
```bash
make
sudo insmod mychardev.ko
ls -l /dev/mychardev

預設 /dev/mychardev 屬於 root

如果要用普通使用者讀寫，請改權限：

sudo chown $USER /dev/mychardev
sudo chmod 660 /dev/mychardev
卸載
sudo rmmod mychardev
測試方法
1. 寫入資料
echo "ABCDEFGHIJKLMNOPQRST" | sudo tee /dev/mychardev
2. 用 head 測試 partial read
exec 3</dev/mychardev
head -c 5 <&3   # ABCDE
head -c 5 <&3   # FGHIJ
head -c 5 <&3   # KLMNO
head -c 5 <&3   # PQRST
exec 3<&-       # 關閉 fd

注意：必須用同一個 fd (exec 3) 才能測偏移累積
每次用新的 fd（例如單獨執行 head）偏移會從 0 開始

3. 用同一個 fd + read 測試
exec 3</dev/mychardev
read -n 5 chunk1 <&3; echo "$chunk1"
read -n 5 chunk2 <&3; echo "$chunk2"
read -n 5 chunk3 <&3; echo "$chunk3"
read -n 5 chunk4 <&3; echo "$chunk4"
exec 3<&-
4. 使用測試腳本
chmod +x test_partial_read.sh
sudo ./test_partial_read.sh  # 如果權限不足

預期輸出：

Chunk read: ABCDE
Chunk read: FGHIJ
Chunk read: KLMNO
Chunk read: PQRST
EOF reached.
觀察 kernel log
dmesg | tail

會看到類似：

mychardev: Sent 5 bytes to user
mychardev: Sent 5 bytes to user
...
注意事項

不同 fd 各自維持偏移，新的 fd 從 0 開始

read() partial：每次最多回傳 request length 或剩餘 buffer

mutex 保護 → 多個進程同時讀寫安全

權限不足時請使用 sudo 或改 /dev/mychardev 權限
