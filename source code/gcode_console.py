"""
gcode_console.py
Chuong trinh gui G-code toi board MKS Gen L (Marlin firmware) qua Serial.
Nguoi dung nhap G-code tu ban phim (X Y Z E...), chuong trinh gui va cho phan hoi "ok".

Yeu cau: pip install pyserial
"""

import serial
import serial.tools.list_ports
import time
import sys


class GcodeSender:
    def __init__(self, port=None, baudrate=115200, timeout=5):
        self.baudrate = baudrate
        self.timeout = timeout
        self.port = port or self._choose_port()
        self.ser = None
        self._connect()

    def _choose_port(self):
        ports = list(serial.tools.list_ports.comports())
        if not ports:
            print("Khong tim thay cong serial nao. Cam board va kiem tra driver CH340/FTDI.")
            sys.exit(1)
        print("Danh sach cong serial phat hien:")
        for i, p in enumerate(ports):
            print(f"  [{i}] {p.device} - {p.description}")

        # Loc bo cac cong Bluetooth ao neu co cong cam day / USB thuc te
        non_bt = [
            p for p in ports
            if "bluetooth" not in (p.description or "").lower()
            and "bthenum" not in (p.hwid or "").lower()
        ]

        search_pool = non_bt if non_bt else ports

        # Tu khoa nhan dien chip USB-Serial thuong dung cho board 3D printer / MKS Gen L
        keywords = [
            "ch340", "ch341", "ftdi", "cp210", "usb serial",
            "usb-serial", "arduino", "mks", "silicon labs"
        ]

        # 1. Uu tien cong khop tu khoa chip USB Serial
        for p in search_pool:
            info = f"{p.description} {getattr(p, 'manufacturer', '') or ''} {p.hwid or ''}".lower()
            if any(k in info for k in keywords):
                print(f"-> Tu dong chon cong (khop USB Serial): {p.device} ({p.description})")
                return p.device

        # 2. Neu co cong cam day non-bluetooth
        if non_bt:
            chosen = non_bt[0]
            print(f"-> Tu dong chon cong: {chosen.device} ({chosen.description})")
            return chosen.device

        # 3. Fallback neu chi co cong Bluetooth
        chosen = ports[0]
        print(f"-> [Canh bao] Chi co cong Bluetooth, tu dong chon: {chosen.device} ({chosen.description})")
        return chosen.device

    def _connect(self):
        print(f"Dang ket noi {self.port} @ {self.baudrate} baud ...")
        try:
            self.ser = serial.Serial(self.port, self.baudrate, timeout=self.timeout)
        except serial.SerialException as e:
            print(f"Loi mo cong serial: {e}")
            sys.exit(1)

        # Marlin thuong reset board khi mo serial (do DTR toggle) -> can cho firmware boot xong
        time.sleep(2.5)
        self.ser.reset_input_buffer()

        # "Wake up" giong cach cac gcode sender pho bien lam, phong truong hop board can ky tu khoi dong
        self.ser.write(b"\r\n\r\n")
        time.sleep(2)
        self.ser.reset_input_buffer()

        # Doc cac dong bao hieu Marlin da san sang (thuong co chuoi "Marlin" va thong tin firmware)
        self._drain_startup_message()

        # --- TAT COLD EXTRUSION PREVENTION ---
        # Mac dinh Marlin chan lenh G1 E... (di chuyen truc E) neu hotend chua dat nhiet do
        # toi thieu (co che an toan chong day nhua khi con lanh, PREVENT_COLD_EXTRUSION).
        # Neu truc E dung cho muc dich khac ngoai in 3D (bom syringe, co cau rieng, v.v.)
        # khong lien quan nhiet do hotend, phai tat kiem tra nay ngay tu dau. Neu khong,
        # lenh G1 E... se bi Marlin am tham bo qua / tu choi ma khong bao loi ro rang,
        # rat de gay nham lan khi debug.
        print("Dang tat kiem tra cold extrusion (M302 S0) ...")
        self.send("M302 S0")

        print("Da ket noi. Go 'help' de xem huong dan, 'exit' de thoat.\n")

    def _drain_startup_message(self, wait=1.5):
        end_time = time.time() + wait
        while time.time() < end_time:
            if self.ser.in_waiting: # type: ignore
                line = self.ser.readline().decode(errors="ignore").strip() # type: ignore
                if line:
                    print(f"[BOARD] {line}")
            else:
                time.sleep(0.05)

    def send(self, line, verbose=True):
        """Gui mot dong G-code, cho phan hoi 'ok' hoac 'error' truoc khi tra ve."""
        line = line.strip()
        if not line:
            return

        # Bo comment kieu ';' hoac '()' theo chuan gcode
        clean = line.split(";")[0].strip()
        if not clean:
            return

        cmd = (clean + "\n").encode("ascii", errors="ignore")
        self.ser.write(cmd) # type: ignore
        if verbose:
            print(f">> {clean}")

        return self._wait_ok()

    def _wait_ok(self, max_wait=30):
        """Doc phan hoi tu Marlin cho den khi gap 'ok' hoac 'Error' hoac het thoi gian."""
        start = time.time()
        responses = []
        while time.time() - start < max_wait:
            if self.ser.in_waiting: # type: ignore
                raw = self.ser.readline().decode(errors="ignore").strip() # type: ignore
                if not raw:
                    continue
                print(f"<< {raw}")
                responses.append(raw)
                low = raw.lower()
                if low.startswith("ok"):
                    return responses
                if "error" in low or "resend" in low:
                    return responses
            else:
                time.sleep(0.02)
        print("[WARN] Khong nhan duoc 'ok' trong thoi gian cho - kiem tra ket noi/baudrate.")
        return responses

    def close(self):
        if self.ser and self.ser.is_open:
            self.ser.close()
            print("Da dong cong serial.")


HELP_TEXT = """
=== HUONG DAN NHAP LENH ===
Go truc tiep G-code chuan, VD:
  G28              -> Home tat ca truc
  G28 X Y          -> Home rieng truc X, Y
  G90              -> Che do toa do tuyet doi
  G91              -> Che do toa do tuong doi
  G1 X10 Y5 F1500   -> Di chuyen X=10 Y=5, feedrate 1500 mm/min
  G1 Z2 F600        -> Di chuyen truc Z
  G1 E5 F300        -> Day extruder (E) 5mm
  M114              -> Hoi vi tri hien tai
  M503              -> Xem cau hinh hien tai
  M302 S0           -> (Da tu dong goi luc khoi dong) Tat kiem tra cold extrusion

Lenh tat (khong phai G-code, do script xu ly rieng):
  jog X 10          -> Di chuyen tuong doi truc X +10mm (tu dong G91 -> G1 -> G90)
  jog Y -5
  jog Z 2
  jog E 20
  feed 1500         -> Doi feedrate mac dinh cho lenh jog (mm/min)
  home              -> Tuong duong G28
  pos               -> Tuong duong M114
  help              -> Hien lai huong dan nay
  exit / quit       -> Thoat chuong trinh
=============================
"""


def run_console(sender: GcodeSender):
    default_feed = 1500  # mm/min, dung cho lenh jog
    print(HELP_TEXT)

    while True:
        try:
            raw = input("gcode> ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\nDang thoat...")
            break

        if not raw:
            continue

        low = raw.lower()

        if low in ("exit", "quit"):
            break

        if low == "help":
            print(HELP_TEXT)
            continue

        if low == "home":
            sender.send("G28")
            continue

        if low == "pos":
            sender.send("M114")
            continue

        if low.startswith("feed"):
            parts = raw.split()
            if len(parts) == 2 and parts[1].replace('.', '', 1).isdigit():
                default_feed = float(parts[1])
                print(f"Feedrate mac dinh cho jog: {default_feed} mm/min")
            else:
                print("Cu phap: feed <so>  VD: feed 2000")
            continue

        if low.startswith("jog"):
            parts = raw.split()
            if len(parts) != 3 or parts[1].upper() not in ("X", "Y", "Z", "E"):
                print("Cu phap: jog <X|Y|Z|E> <khoang_cach_mm>  VD: jog X 10")
                continue
            axis = parts[1].upper()
            try:
                dist = float(parts[2])
            except ValueError:
                print("Khoang cach phai la so, VD: jog X -5.5")
                continue

            # Chuyen tam thoi ve tuong doi, di chuyen, roi tra ve tuyet doi
            sender.send("G91", verbose=False)
            sender.send(f"G1 {axis}{dist} F{default_feed}")
            sender.send("G90", verbose=False)
            continue

        # Neu khong khop lenh tat -> gui thang nhu G-code
        sender.send(raw)

    sender.close()


if __name__ == "__main__":
    target_port = None
    baud = 115200

    # Cho phep truyen tham so: python gcode_console.py [COMx] [baudrate]
    args = sys.argv[1:]
    for arg in args:
        if arg.isdigit():
            baud = int(arg)
        else:
            target_port = arg

    if not any(a.isdigit() for a in args):
        baud_input = input("Baudrate (Enter = 115200, hoac go 250000 neu Marlin dat vay): ").strip()
        if baud_input.isdigit():
            baud = int(baud_input)

    sender = GcodeSender(port=target_port, baudrate=baud)
    try:
        run_console(sender)
    finally:
        sender.close()
