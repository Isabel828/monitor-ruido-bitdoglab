"""Coleta as medições da BitDogLab pela USB e salva em CSV.

Uso:
    python coletar.py                 # detecta a placa automaticamente
    python coletar.py --porta COM3    # informa a porta (Windows)
    python coletar.py --simular 600   # gera 10 minutos de dados simulados, sem placa
"""
from __future__ import annotations

import argparse
import csv
import sys
from datetime import datetime
from pathlib import Path

from leitura import CAMPOS, encontrar_porta, interpretar_linha, linhas_da_serial, linhas_simuladas

PASTA_DADOS = Path(__file__).resolve().parent.parent / "dados"


def main() -> int:
    parser = argparse.ArgumentParser(description="Coleta dados do Monitor de Ruído")
    parser.add_argument("--porta", help="Porta serial da placa (ex.: COM3 ou /dev/ttyACM0)")
    parser.add_argument("--saida", help="Arquivo CSV de saída")
    parser.add_argument("--simular", type=int, metavar="SEGUNDOS", help="Gera dados simulados, sem a placa")
    args = parser.parse_args()

    PASTA_DADOS.mkdir(exist_ok=True)
    saida = Path(args.saida) if args.saida else PASTA_DADOS / f"medicoes_{datetime.now():%Y%m%d_%H%M}.csv"

    if args.simular:
        linhas = linhas_simuladas(args.simular)
        print(f"Modo simulação: {args.simular} s de dados")
    else:
        porta = args.porta or encontrar_porta()
        if not porta:
            print("Placa não encontrada. Conecte a BitDogLab pela USB ou informe --porta.")
            return 1
        print(f"Lendo a placa em {porta}. Pressione Ctrl+C para encerrar.")
        linhas = linhas_da_serial(porta)

    total = 0
    with open(saida, "w", newline="", encoding="utf-8") as arquivo:
        escritor = csv.DictWriter(arquivo, fieldnames=CAMPOS, delimiter=";")
        escritor.writeheader()
        try:
            for linha in linhas:
                if linha.startswith("EVENTO"):
                    print(linha.strip())
                medicao = interpretar_linha(linha)
                if medicao is None:
                    continue
                dados = medicao.como_dict()
                dados["alerta"] = int(dados["alerta"])
                dados["alarme_mudo"] = int(dados["alarme_mudo"])
                escritor.writerow(dados)
                arquivo.flush()
                total += 1
                if not args.simular:
                    print(f"{medicao.nivel_db:5.1f} dB  {medicao.estado:8s} alertas: {medicao.total_alertas}")
        except KeyboardInterrupt:
            pass
    print(f"{total} medições salvas em {saida}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
