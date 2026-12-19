# S31 进 app 复位时序 + 抓 6 秒日志（DTR 下降沿、沿时 RTS=False）
import serial, time, sys

port = sys.argv[1] if len(sys.argv) > 1 else 'COM15'
secs = float(sys.argv[2]) if len(sys.argv) > 2 else 6.0

p = serial.Serial(port, 115200, timeout=0.2)
p.rts = False
p.dtr = True
p.rts = False
time.sleep(0.1)
p.dtr = False          # 下降沿触发复位，RTS=False -> 进 app
p.close()

p = serial.Serial(port, 115200, timeout=0.2)
p.dtr = False          # 开口默认置位会按住复位，立即释放
p.rts = False
t = time.time()
buf = b''
while time.time() - t < secs:
    buf += p.read(4096)
p.dtr = False
p.rts = False
p.close()
print(buf.decode('utf-8', 'replace'))