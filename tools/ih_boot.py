#!/usr/bin/env python3
"""
ih_boot.py - ATmega128 시리얼 부트로더용 hex 업로더

IH-BOOT-DOWNLOAD.exe (VB6 + MSComm) 의 PC측 동작을 역분석해서 그대로 옮긴 것.
보드(부트로더) 펌웨어는 본 적이 없으므로, 아래 의미는 PC가 반응하는 방식에서 추정한 값이다.

시리얼: 19200 8N1, 흐름제어 없음, RTS/DTR assert (원본: RTSEnable=True, DTREnable=기본값 True)

보드 -> PC            PC -> 보드
  '>' (0x3E)           '>' 한 글자 에코
  '@' (0x40)           페이지 주소 3바이트  [pg>>8 &0xF, pg>>4 &0xF, pg &0xF]   (pg = 바이트주소/256)
                       마지막이면 0x1E1 = 01 0E 01 을 보내고 포트를 닫음(원본 동작)
  '=' (0x3D)           페이지 데이터 514바이트
                         256바이트를 바이트당 [상위니블, 하위니블] 2바이트(값 0x00~0x0F, ASCII 아님)
                         + 체크섬(256바이트 합의 하위 8비트)을 같은 방식 2바이트
  ';' (0x3B)           (송신 없음) 다음 페이지로 인덱스 증가, 마지막 페이지면 종료 플래그
PC 쪽 [전송] 버튼       '&' (0x26) 한 글자 = 시작 트리거
"""
import argparse
import sys
import time

try:
    import serial
except ImportError:
    sys.exit("pyserial 필요:  pip install pyserial")

PAGE_SIZE = 256
END_MARK = 0x1E1          # 원본이 종료 신호로 쓰는 페이지 번호
MAX_PAGE = 0x1DF          # 원본 배열 상한(0x1E000 이상은 부트 영역)


def parse_hex(path):
    """Intel HEX -> {page_no: bytearray(256)}  (빈 곳은 0xFF)"""
    pages = {}
    base = 0
    with open(path, "r", encoding="ascii") as f:
        for ln, raw in enumerate(f, 1):
            line = raw.strip()
            if not line:
                continue
            if line[0] != ":":
                raise ValueError(f"{path}:{ln}: ':' 로 시작하지 않음")
            rec = bytes.fromhex(line[1:])
            if sum(rec) & 0xFF:
                raise ValueError(f"{path}:{ln}: 체크섬 오류")
            n, addr, typ = rec[0], (rec[1] << 8) | rec[2], rec[3]
            data = rec[4:4 + n]
            if typ == 0x00:
                for i, b in enumerate(data):
                    a = base + addr + i
                    pg = a >> 8
                    if pg > MAX_PAGE:
                        raise ValueError(
                            f"{path}:{ln}: 주소 0x{a:X} 는 앱 영역(0x1E000 미만) 밖. "
                            ".eeprom/.fuse 섹션이 섞였거나 코드가 너무 큼")
                    pages.setdefault(pg, bytearray(b"\xFF" * PAGE_SIZE))[a & 0xFF] = b
            elif typ == 0x01:
                break
            elif typ == 0x02:
                base = ((data[0] << 8) | data[1]) << 4
            elif typ == 0x04:
                base = ((data[0] << 8) | data[1]) << 16
            # 03/05(시작주소) 는 무시
    if not pages:
        raise ValueError("hex 안에 데이터가 없음")
    return pages


def nibble_bytes(b):
    return bytes([(b >> 4) & 0xF, b & 0xF])


def addr_packet(page):
    return bytes([(page >> 8) & 0xF, (page >> 4) & 0xF, page & 0xF])


def data_packet(buf):
    out = bytearray()
    for b in buf:
        out += nibble_bytes(b)
    out += nibble_bytes(sum(buf) & 0xFF)
    return bytes(out)




def upload(ser, pages, args):
    order = sorted(pages)
    n = len(order)
    p = 0
    end = False

    log = (lambda *a: print(*a, flush=True)) if not args.quiet else (lambda *a: None)

    ser.reset_input_buffer()

    # 1. 부트로더 접속 신호 대기
    log("[wait] 부트로더 접속 신호 대기")

    deadline = time.monotonic() + args.timeout

    while True:
        c = ser.read(1)

        if c and c[0] == 0x3E:  # '>'
            ser.write(b">")
            ser.flush()

            log("[rx] '>' -> [tx] '>' (부트로더 접속 확인)")
            break

        if time.monotonic() >= deadline:
            raise TimeoutError("부트로더 접속 신호 '>' 수신 실패")

    # 2. 실제 전송 시작 명령
    ser.write(b"&")
    ser.flush()

    log("[tx] '&' (전송 시작)")

    t_rx = time.monotonic()

    # 3. 페이지 전송 프로토콜
    while True:
        c = ser.read(1)
        now = time.monotonic()

        if not c:
            if now - t_rx > args.timeout:
                raise TimeoutError(
                    f"{args.timeout:.0f}초 동안 보드 응답 없음 "
                    f"(page index {p}/{n - 1})"
                )
            continue

        t_rx = now
        ch = c[0]

        if ch == 0x3E:  # '>'
            ser.write(b">")
            ser.flush()
            log("[rx] '>' -> [tx] '>'")

        elif ch == 0x40:  # '@'
            if end:
                ser.write(addr_packet(END_MARK))
                ser.flush()

                log(f"[rx] '@' -> [tx] 종료 주소 0x{END_MARK:03X}")

                time.sleep(0.05)
                return

            ser.write(addr_packet(order[p]))
            ser.flush()

            log(
                f"[rx] '@' -> [tx] 페이지 주소 "
                f"0x{order[p]:03X}"
            )

        elif ch == 0x3D:  # '='
            packet = data_packet(pages[order[p]])
            ser.write(packet)
            ser.flush()

            log(
                f"[rx] '=' -> [tx] 데이터 "
                f"{p + 1}/{n} "
                f"({(p + 1) * 100 // n}%)"
            )

        elif ch == 0x3B:  # ';'
            if p == n - 1:
                end = True
                log("[rx] ';' 마지막 페이지 완료")
            else:
                p += 1
                log("[rx] ';' 다음 페이지")

        else:
            log(f"[rx] 알 수 없는 바이트 0x{ch:02X}")




def main():
    ap = argparse.ArgumentParser(description="ATmega128 IH 부트로더 hex 업로더")
    ap.add_argument("hex")
    ap.add_argument("-p", "--port", required=True, help="예: COM5, /dev/ttyUSB0")
    ap.add_argument("-b", "--baud", type=int, default=19200)
    ap.add_argument("--timeout", type=float, default=5.0, help="무응답 허용 시간(초)")
    ap.add_argument("--start-retry", type=float, default=0.5,
                    help="첫 응답 전까지 '&' 재전송 간격(초). 0이면 원본처럼 1회만")
    ap.add_argument("--dtr", type=int, choices=(0, 1), default=1)
    ap.add_argument("--rts", type=int, choices=(0, 1), default=1)
    ap.add_argument("-q", "--quiet", action="store_true")
    args = ap.parse_args()

    pages = parse_hex(args.hex)
    last = max(pages)
    print(f"{args.hex}: {len(pages)} pages, 최고 주소 0x{(last << 8) + 0xFF:05X}")

    ser = serial.Serial()
    ser.port, ser.baudrate = args.port, args.baud
    ser.bytesize, ser.parity, ser.stopbits = serial.EIGHTBITS, serial.PARITY_NONE, serial.STOPBITS_ONE
    ser.xonxoff = ser.rtscts = ser.dsrdtr = False
    ser.timeout = 0.05
    ser.dtr, ser.rts = bool(args.dtr), bool(args.rts)     # open() 전에 지정
    ser.open()
    try:
        upload(ser, pages, args)
    finally:
        ser.close()
    print("완료")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, TimeoutError, serial.SerialException) as e:
        sys.exit(f"오류: {e}")
