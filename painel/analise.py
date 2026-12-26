"""Indicadores calculados a partir das medições."""
from __future__ import annotations

import pandas as pd

ORDEM_ESTADOS = ["OK", "ATENCAO", "ALTO"]


def carregar(caminho) -> pd.DataFrame:
    df = pd.read_csv(caminho, sep=";")
    df["segundos"] = (df["tempo_ms"] - df["tempo_ms"].iloc[0]) / 1000 if len(df) else []
    return df


def resumo(df: pd.DataFrame, intervalo_s: float = 0.5) -> dict:
    """Resumo do período: duração, níveis, tempo em cada estado e alertas."""
    if df.empty:
        return {"duracao_min": 0.0, "nivel_medio_db": 0.0, "nivel_maximo_db": 0.0,
                "percentual_estado": {e: 0.0 for e in ORDEM_ESTADOS}, "total_alertas": 0,
                "minutos_ruido_alto": 0.0}
    contagem = df["estado"].value_counts()
    percentual = {e: round(100 * float(contagem.get(e, 0)) / len(df), 1) for e in ORDEM_ESTADOS}
    alertas = int(df["total_alertas"].max() - df["total_alertas"].iloc[0])
    if df["alerta"].iloc[0] == 1:
        alertas += 1
    return {
        "duracao_min": round(len(df) * intervalo_s / 60, 1),
        "nivel_medio_db": round(float(df["nivel_db"].mean()), 1),
        "nivel_maximo_db": round(float(df["pico_db"].max()), 1),
        "percentual_estado": percentual,
        "total_alertas": alertas,
        "minutos_ruido_alto": round(float(contagem.get("ALTO", 0)) * intervalo_s / 60, 1),
    }


def por_minuto(df: pd.DataFrame) -> pd.DataFrame:
    """Nível médio e máximo agrupados por minuto de medição."""
    if df.empty:
        return pd.DataFrame(columns=["minuto", "nivel_medio_db", "nivel_maximo_db"])
    minutos = (df["segundos"] // 60).astype(int)
    agrupado = df.groupby(minutos).agg(nivel_medio_db=("nivel_db", "mean"), nivel_maximo_db=("pico_db", "max"))
    agrupado.index.name = "minuto"
    return agrupado.round(1).reset_index()


def minuto_mais_barulhento(df: pd.DataFrame) -> int | None:
    tabela = por_minuto(df)
    if tabela.empty:
        return None
    return int(tabela.loc[tabela["nivel_medio_db"].idxmax(), "minuto"])
