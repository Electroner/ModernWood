#!/usr/bin/env python3
"""Flashea el firmware de ModernWood por USB.

Uso:
    python3 flash.py                 # firmware recien compilado (o el de ModernWood/bin)
    python3 flash.py --bin           # fuerza el firmware de ModernWood/bin
    python3 flash.py ruta/firmware.bin
    python3 flash.py --restore backup_modernwood.bin   # imagen completa de la flash en 0x0

Pasos:
    1. Lanza el script.
    2. En el teclado: menu Info/Help -> "Update Mode" (o pulsa RESET, el boton mas
       cercano a la pantalla; el script aprovecha los primeros instantes del arranque).
    3. El script detecta el puerto, flashea y reinicia el teclado.

Solo se escribe la aplicacion (0x10000): la configuracion, las teclas y las macros
guardadas en el teclado se conservan.
"""
import argparse
import os
import sys
import time

ROOT = os.path.dirname(os.path.abspath(__file__))
BUILD_FW = os.path.join(ROOT, "ModernWood", ".pio", "build", "esp32-s3-devkitc-1", "firmware.bin")
REPO_FW = os.path.join(ROOT, "ModernWood", "bin", "firmware.bin")

ESPRESSIF_VID = 0x303A
APP_OFFSET = "0x10000"

try:
    import esptool
    from serial.tools import list_ports
except ImportError:
    print("Falta esptool. Instalalo con:\n    pip3 install --user esptool")
    sys.exit(1)


def describe(path):
    t = time.strftime("%d/%m/%Y %H:%M", time.localtime(os.path.getmtime(path)))
    return f"{os.path.relpath(path, ROOT)} ({os.path.getsize(path) // 1024} KB, {t})"


def pick_firmware(args):
    if args.restore:
        return args.restore
    if args.firmware:
        return args.firmware
    if args.bin or not os.path.exists(BUILD_FW):
        return REPO_FW
    return BUILD_FW


def find_port():
    """Puerto serie del ESP32-S3 (solo existe en modo descarga o al principio del arranque)."""
    for p in list_ports.comports():
        if p.vid == ESPRESSIF_VID:
            return p.device
    return None


def keyboard_running():
    """True si el teclado ya arranco con el firmware (Linux: lo busca en /sys)."""
    base = "/sys/bus/usb/devices"
    if not os.path.isdir(base):
        return None
    for dev in os.listdir(base):
        try:
            with open(os.path.join(base, dev, "idVendor")) as f:
                if int(f.read(), 16) != ESPRESSIF_VID:
                    continue
            with open(os.path.join(base, dev, "product")) as f:
                if "ModernWood" in f.read():
                    return True
        except (OSError, ValueError):
            continue
    return False


def flash(port, firmware, restore, baud):
    offset = "0x0" if restore else APP_OFFSET
    cmd = ["--chip", "esp32s3", "--port", port, "--baud", str(baud),
           "--before", "default_reset", "--after", "hard_reset", "--connect-attempts", "3",
           "write_flash", "-z"]
    if not restore:
        cmd += ["--flash_mode", "dio", "--flash_freq", "80m", "--flash_size", "8MB"]
    cmd += [offset, firmware]
    esptool.main(cmd)


def main():
    parser = argparse.ArgumentParser(description="Flashea el firmware de ModernWood por USB.")
    parser.add_argument("firmware", nargs="?", help="ruta a un firmware.bin concreto")
    parser.add_argument("--bin", action="store_true", help="usar ModernWood/bin/firmware.bin")
    parser.add_argument("--restore", metavar="IMAGEN", help="escribir una copia completa de la flash en 0x0")
    parser.add_argument("--port", help="puerto serie (por defecto se detecta solo)")
    parser.add_argument("--timeout", type=int, default=300, help="segundos esperando al teclado (300)")
    parser.add_argument("--baud", type=int, default=460800)
    args = parser.parse_args()

    firmware = pick_firmware(args)
    if not os.path.exists(firmware):
        print(f"No existe {firmware}")
        sys.exit(1)

    if args.restore:
        print(f"RESTAURAR la flash completa con: {describe(firmware)}")
        print("Se sobrescribe todo, incluidas configuracion, teclas y macros.")
        if input("Escribe 'si' para continuar: ").strip().lower() not in ("si", "sí"):
            sys.exit(0)
    else:
        print(f"Firmware: {describe(firmware)}")

    print("\nPon el teclado en 'Update Mode' (Info/Help) o pulsa RESET.")
    print(f"Esperando al teclado (maximo {args.timeout} s, Ctrl+C para cancelar)...")

    deadline = time.time() + args.timeout
    attempt = 0
    try:
        while time.time() < deadline:
            port = args.port if (args.port and os.path.exists(args.port)) else (None if args.port else find_port())
            if port is None:
                time.sleep(0.01)
                continue
            attempt += 1
            print(f"\n=== Intento {attempt} en {port} ===")
            try:
                flash(port, firmware, args.restore, args.baud)
                break
            except SystemExit as e:
                if e.code in (0, None):
                    break
                print(f"Ha fallado (codigo {e.code}), reintentando...")
            except PermissionError:
                print(f"Sin permiso para abrir {port}. Anade tu usuario al grupo dialout:\n"
                      "    sudo usermod -aG dialout $USER   (y cierra sesion)")
                sys.exit(1)
            except Exception as e:  # el puerto desaparece si el teclado se reinicia a mitad
                print(f"Ha fallado ({type(e).__name__}: {e}), reintentando...")
            time.sleep(0.2)
        else:
            print("\nNo ha aparecido el teclado. Comprueba que el cable USB es de datos,")
            print("que esta conectado a este PC y vuelve a entrar en 'Update Mode'.")
            sys.exit(1)
    except KeyboardInterrupt:
        print("\nCancelado.")
        sys.exit(1)

    print("\nFLASH OK. Esperando a que arranque el teclado...")
    for _ in range(50):
        if keyboard_running():
            print("El teclado ha arrancado correctamente.")
            return
        time.sleep(0.2)
    if keyboard_running() is None:
        print("Listo. Comprueba que el teclado responde.")
    else:
        print("No veo el teclado todavia. Si la pantalla sigue apagada, pulsa RESET.")


if __name__ == "__main__":
    main()
