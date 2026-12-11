# Vehicle Occupant Detection

ATmega128 기반 차량 탑승자 감지 시스템

## 1. Development Environment

- MCU: ATmega128
- Clock: 14.7456 MHz
- Compiler: AVR-GCC
- Build System: GNU Make
- IDE: Visual Studio Code
- Python: 3.14
- Serial Library: pyserial 3.5

## 2. Project Structure

- src/: C source files
- tools/: Python bootloader uploader
- .vscode/: VS Code configuration
- Makefile: Build configuration

## 3. Build

```powershell
make
```

## 4. Flash

```powershell
make flash PORT=COM3
```

## 5. Clean

```powershell
make clean
```

## 6. Dependencies

- AVR-GCC
- GNU Make
- Python
- pyserial
