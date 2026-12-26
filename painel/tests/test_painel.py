import sys
from pathlib import Path

import pandas as pd

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from analise import minuto_mais_barulhento, por_minuto, resumo  # noqa: E402
from leitura import interpretar_linha, linhas_simuladas  # noqa: E402


def test_interpreta_linha_valida():
    m = interpretar_linha("DADOS;1500;12.4;15.0;ATENCAO;0;1;2\n")
    assert m.tempo_ms == 1500 and m.nivel_db == 12.4 and m.estado == "ATENCAO"
    assert m.alerta is False and m.alarme_mudo is True and m.total_alertas == 2


def test_ignora_eventos_comentarios_e_linhas_corrompidas():
    assert interpretar_linha("EVENTO;CALIBRACAO;3.21") is None
    assert interpretar_linha("# cabeçalho") is None
    assert interpretar_linha("DADOS;12;abc;1;OK;0;0;0") is None
    assert interpretar_linha("DADOS;12;3.0;1;BARULHO;0;0;0") is None
    assert interpretar_linha("DADOS;12;3.0") is None


def _df(linhas):
    registros = [interpretar_linha(l).como_dict() for l in linhas]
    df = pd.DataFrame(registros)
    df["alerta"] = df["alerta"].astype(int)
    df["segundos"] = (df["tempo_ms"] - df["tempo_ms"].iloc[0]) / 1000
    return df


def test_simulacao_gera_linhas_validas_e_tres_situacoes():
    df = _df(list(linhas_simuladas(600)))
    assert len(df) == 1200
    assert set(df["estado"]) == {"OK", "ATENCAO", "ALTO"}


def test_resumo_calcula_percentuais_e_alertas():
    linhas = (["DADOS;%d;2.0;2.0;OK;0;0;0" % (i * 500) for i in range(1, 7)]
              + ["DADOS;%d;25.0;26.0;ALTO;%d;0;%d" % (i * 500, int(i >= 12), int(i >= 12)) for i in range(7, 15)]
              + ["DADOS;%d;12.0;12.0;ATENCAO;0;0;1" % (i * 500) for i in range(15, 21)])
    r = resumo(_df(linhas))
    assert r["percentual_estado"] == {"OK": 30.0, "ATENCAO": 30.0, "ALTO": 40.0}
    assert r["total_alertas"] == 1
    assert r["nivel_maximo_db"] == 26.0
    assert r["duracao_min"] == round(20 * 0.5 / 60, 1)


def test_resumo_de_coleta_vazia():
    assert resumo(pd.DataFrame())["total_alertas"] == 0


def test_minuto_mais_barulhento():
    df = _df(list(linhas_simuladas(600)))
    tabela = por_minuto(df)
    assert len(tabela) == 10
    pior = minuto_mais_barulhento(df)
    # Na simulação, a saída para o intervalo ocorre entre 70% e 85% da aula (minutos 7 e 8).
    assert pior in (7, 8)
