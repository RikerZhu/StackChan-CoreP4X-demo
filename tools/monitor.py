import serial, sys, time, os
with serial.Serial(os.environ['PORT'],115200,timeout=.2) as port:
    end=time.time()+float(sys.argv[1])
    if len(sys.argv)>2: port.write(sys.argv[2].encode())
    while time.time()<end:
        print(port.read(1024).decode(errors="replace"),end="",flush=True)
