"""Painel do Monitor de Ruído: acompanha as medições ao vivo ou analisa coletas anteriores.

Execute:  streamlit run painel/app.py
"""
from __future__ import annotations

import time
from pathlib import Path

import altair as alt
import pandas as pd
import streamlit as st

from analise import ORDEM_ESTADOS, carregar, minuto_mais_barulhento, por_minuto, resumo

PASTA_DADOS = Path(__file__).resolve().parent.parent / "dados"
LIMITE_ATENCAO, LIMITE_ALTO = 4, 10
CORES = {"OK": "#2e7d32", "ATENCAO": "#f9a825", "ALTO": "#c62828"}
NOMES = {"OK": "Adequado", "ATENCAO": "Atenção", "ALTO": "Ruído alto"}

st.set_page_config(page_title="Monitor de Ruído", layout="wide")
st.title("Monitor de Ruído")
st.caption("Nível sonoro medido pela BitDogLab, em dB acima do silêncio de referência calibrado na placa.")

arquivos = sorted(PASTA_DADOS.glob("*.csv"), key=lambda p: p.stat().st_mtime, reverse=True)
if not arquivos:
    st.info("Nenhuma coleta encontrada. Rode `python painel/coletar.py` com a placa conectada "
            "ou `python painel/coletar.py --simular 600` para gerar dados de demonstração.")
    st.stop()

with st.sidebar:
    escolhido = st.selectbox("Coleta", arquivos, format_func=lambda p: p.name)
    gravando_agora = time.time() - escolhido.stat().st_mtime < 10
    ao_vivo = st.toggle("Atualizar automaticamente", value=gravando_agora,
                        help="Use enquanto o coletor estiver gravando a coleta selecionada.")
    st.markdown(f"**Limites**  \nAtenção: {LIMITE_ATENCAO} dB  \nRuído alto: {LIMITE_ALTO} dB")

df = carregar(escolhido)
if df.empty:
    st.warning("A coleta ainda não tem medições.")
    st.stop()

r = resumo(df)
c1, c2, c3, c4, c5 = st.columns(5)
c1.metric(f"Nível atual · {NOMES[df['estado'].iloc[-1]]}", f"{df['nivel_db'].iloc[-1]:.1f} dB")
c2.metric("Nível médio", f"{r['nivel_medio_db']} dB")
c3.metric("Nível máximo", f"{r['nivel_maximo_db']} dB")
c4.metric("Tempo com ruído alto", f"{r['minutos_ruido_alto']} min")
c5.metric("Alertas", r["total_alertas"])

st.subheader("Nível sonoro ao longo do tempo")
df["minutos"] = df["segundos"] / 60
df["situacao"] = df["estado"].map(NOMES)
linha = alt.Chart(df).mark_line(color="#1f4e79", strokeWidth=1.5).encode(
    x=alt.X("minutos:Q", title="Tempo (min)"),
    y=alt.Y("nivel_db:Q", title="Nível (dB acima da referência)"),
    tooltip=[alt.Tooltip("minutos:Q", format=".1f"), "nivel_db:Q", "situacao:N"],
)
limites = pd.DataFrame({"y": [LIMITE_ATENCAO, LIMITE_ALTO], "limite": ["Atenção", "Ruído alto"]})
regras = alt.Chart(limites).mark_rule(strokeDash=[6, 4]).encode(
    y="y:Q", color=alt.Color("limite:N", scale=alt.Scale(range=[CORES["ATENCAO"], CORES["ALTO"]]), title="Limite"))
st.altair_chart((linha + regras).properties(height=320), width="stretch")

esquerda, direita = st.columns(2)
with esquerda:
    st.subheader("Tempo em cada situação")
    tabela = pd.DataFrame({"situacao": [NOMES[e] for e in ORDEM_ESTADOS],
                           "percentual": [r["percentual_estado"][e] for e in ORDEM_ESTADOS]})
    barras = alt.Chart(tabela).mark_bar().encode(
        x=alt.X("percentual:Q", title="% do tempo", scale=alt.Scale(domain=[0, 100])),
        y=alt.Y("situacao:N", sort=[NOMES[e] for e in ORDEM_ESTADOS], title=None),
        color=alt.Color("situacao:N", scale=alt.Scale(domain=list(NOMES.values()), range=list(CORES.values())), legend=None),
        tooltip=["situacao:N", "percentual:Q"],
    )
    st.altair_chart(barras.properties(height=180), width="stretch")
with direita:
    st.subheader("Nível médio por minuto")
    minuto = por_minuto(df)
    st.altair_chart(alt.Chart(minuto).mark_bar(color="#1f4e79").encode(
        x=alt.X("minuto:O", title="Minuto"), y=alt.Y("nivel_medio_db:Q", title="dB"),
        tooltip=["minuto:O", "nivel_medio_db:Q", "nivel_maximo_db:Q"]).properties(height=180),
        width="stretch")

st.subheader("Diagnóstico do período")
acima = r["percentual_estado"]["ATENCAO"] + r["percentual_estado"]["ALTO"]
pior = minuto_mais_barulhento(df)
st.markdown(
    f"- Duração analisada: **{r['duracao_min']} min**.\n"
    f"- O ambiente ficou **acima do limite de atenção em {acima:.1f}%** do tempo "
    f"e com **ruído alto em {r['percentual_estado']['ALTO']:.1f}%**.\n"
    f"- O minuto mais barulhento foi o **{pior}**.\n"
    f"- Alertas de ruído alto contínuo (3 s ou mais): **{r['total_alertas']}**."
)

st.download_button("Baixar medições (CSV)", df.drop(columns=["minutos", "situacao"]).to_csv(sep=";", index=False).encode("utf-8-sig"),
                   file_name=escolhido.name, mime="text/csv")

if ao_vivo:
    time.sleep(2)
    st.rerun()
