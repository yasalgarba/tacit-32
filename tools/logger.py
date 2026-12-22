"""Save everything a board prints on its serial port.

Usage:  python logger.py COM5 data/lab_E1_run01.log
        python logger.py /dev/ttyUSB0 data/lab_E1_run02.log
Install: pip install pyserial

Two files are written:
  <name>.log     the raw lines exactly as the board printed them (this is what analyze.py reads)
  <name>.ts.log  the same lines, each prefixed with the laptop's clock in milliseconds: "<host_ms>,<line>"
Start the logger, reset the board, run the experiment, stop with Ctrl+C."""
import sys
import time
import serial

port, outfile = sys.argv[1], sys.argv[2]
ser = serial.Serial(port, 115200, timeout=1)
base = outfile[:-4] if outfile.endswith(".log") else outfile
print(f"Logging {port} -> {outfile} (+ {base}.ts.log)   Ctrl+C to stop")
with open(outfile, "w") as f, open(base + ".ts.log", "w") as g:
    try:
        while True:
            line = ser.readline().decode(errors="ignore").strip()
            if line:
                t = int(time.time() * 1000)
                print(line)
                f.write(line + "\n")
                g.write(f"{t},{line}\n")
                f.flush()
                g.flush()
    except KeyboardInterrupt:
        print("Stopped.")
