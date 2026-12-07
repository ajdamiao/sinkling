#!/bin/bash
# Atualiza as listas de bloqueio do Sinkling (M5 precisa estar no USB).
# Baixa todas as listas, monta no Mac e grava direto no flash do M5 (~1 min).
# Obs.: grava a lista de liberados (data/allow.txt) por cima da que estiver no M5.
set -e
cd "$(dirname "$0")"
PORT="${1:-$(ls /dev/cu.usbserial-* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null | head -1)}"
[ -z "$PORT" ] && { echo "M5 nao encontrado no USB. Passe a porta: ./atualizar_listas.sh /dev/ttyUSB0"; exit 1; }
echo "Usando a porta $PORT"
.venv/bin/python -I tools/build_lists.py
.venv/bin/python -I tools/make_fs_image.py .pio/littlefs.bin
.venv/bin/esptool.py --chip esp32 --port "$PORT" --baud 1500000 write_flash 0x180000 .pio/littlefs.bin
echo "Pronto! O M5 reinicia com as listas novas."
