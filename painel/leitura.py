"""Leitura e interpretação das linhas enviadas pela BitDogLab pela USB."""
from __future__ import annotations

import math
import random
from dataclasses import dataclass, asdict
from typing import Iterator, Optional

CAMPOS = ["tempo_ms", "nivel_db", "pico_db", "estado", "alerta", "alarme_mudo", "total_alertas"]
ESTADOS = {"OK", "ATENCAO", "ALTO"}
VID_RASPBERRY_PI = 0x2E8A


@dataclass
class Medicao:
    tempo_ms: int
    nivel_db: float
    pico_db: float
    estado: str
    alerta: bool
    alarme_mudo: bool
    total_alertas: int

    def como_dict(self) -> dict:
        return asdict(self)


def interpretar_linha(linha: str) -> Optional[Medicao]:
    """Converte uma linha 'DADOS;...' em Medicao. Retorna None para outras linhas ou linhas inválidas."""
    partes = linha.strip().split(";")
    if len(partes) != 8 or partes[0] != "DADOS":
        return None
    try:
        medicao = Medicao(
            tempo_ms=int(partes[1]),
            nivel_db=float(partes[2]),
            pico_db=float(partes[3]),
            estado=partes[4],
            alerta=partes[5] == "1",
            alarme_mudo=partes[6] == "1",
            total_alertas=int(partes[7]),
        )
    except ValueError:
        return None
    if medicao.estado not in ESTADOS or medicao.nivel_db < 0:
        return None
    return medicao


def encontrar_porta() -> Optional[str]:
    """Procura a placa pela identificação USB da Raspberry Pi."""
    from serial.tools import list_ports

    for porta in list_ports.comports():
        if porta.vid == VID_RASPBERRY_PI:
            return porta.device
    return None


def linhas_da_serial(porta: str, velocidade: int = 115200) -> Iterator[str]:
    import serial

    with serial.Serial(porta, velocidade, timeout=2) as conexao:
        while True:
            bruto = conexao.readline()
            if bruto:
                yield bruto.decode("utf-8", errors="ignore")


def linhas_simuladas(segundos: int, semente: int = 7, intervalo_ms: int = 500) -> Iterator[str]:
    """Gera linhas no mesmo formato da placa, imitando uma aula:
    explicação (silêncio), atividade em grupo (conversa) e saída para o intervalo (ruído alto)."""
    rng = random.Random(semente)
    limite_atencao, limite_alto, alerta_ms = 4.0, 10.0, 3000
    nivel = 0.0
    tempo_alto = 0
    total_alertas = 0
    alerta = False
    pico = 0.0
    passos = segundos * 1000 // intervalo_ms
    for i in range(passos):
        fracao = i / passos
        if fracao < 0.35:
            base = 1.5 + 1 * math.sin(i / 9)            # explicação do professor
        elif fracao < 0.70:
            base = 6.5 + 1.5 * math.sin(i / 5)           # atividade em grupo
        elif fracao < 0.85:
            base = 12 + 1.5 * math.sin(i / 4)           # saída para o intervalo
        else:
            base = 3 + 1 * math.sin(i / 7)            # retorno
        if rng.random() < 0.03:
            base += rng.uniform(4, 8)                # porta batendo, cadeira arrastando
        medido = max(0.0, base + rng.gauss(0, 0.8))
        nivel = 0.4 * medido + 0.6 * nivel
        pico = max(pico, nivel)
        estado = "ALTO" if nivel >= limite_alto else "ATENCAO" if nivel >= limite_atencao else "OK"
        if estado == "ALTO":
            tempo_alto += intervalo_ms
            if not alerta and tempo_alto >= alerta_ms:
                alerta = True
                total_alertas += 1
        else:
            tempo_alto = 0
            alerta = False
        yield (f"DADOS;{(i + 1) * intervalo_ms};{nivel:.1f};{pico:.1f};{estado};"
               f"{int(alerta)};0;{total_alertas}\n")
        pico = nivel
