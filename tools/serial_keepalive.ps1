# S31 串口保持器：打开 COM 口并释放复位（DTR/RTS=False），保持不关闭。
# 作用：防止串口工具开口/闭口把芯片按在复位里导致屏灭。
# 用法：pwsh -NoProfile -File tools\serial_keepalive.ps1 [COM15]
# 停止：关闭该进程窗口，或 taskkill /FI "WINDOWTITLE eq serial_keepalive*"；
#       烧录前必须先停掉本进程（否则端口被占用）。
param([string]$Port = 'COM15')
$py = 'C:\Users\chenenke\.espressif\python_env\idf6.1_py3.11_env\Scripts\python.exe'
$code = @'
import serial, sys, time, os
port = sys.argv[1]
log = sys.argv[2]
s = serial.Serial(port, 115200, timeout=0.5)
s.dtr = False; s.rts = False   # 释放复位；相对开口默认电平的 DTR 下降沿会复位进 app
with open(log, 'a', encoding='utf-8') as f:
    f.write('\n==== keepalive start ' + time.strftime('%H:%M:%S') + ' ====\n')
    f.flush()
    while True:
        buf = s.read(4096)
        if buf:
            f.write(buf.decode('utf-8', 'replace'))
            f.flush()
'@
& $py -c $code $Port 'D:\hardware\esp32s31zero\tools\keepalive_log.txt'