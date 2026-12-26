@echo off
REM Inicia o coletor da placa (janela separada) e o painel web.
start "Coletor - Monitor de Ruido" cmd /k python painel\coletar.py
timeout /t 3 /nobreak >nul
python -m streamlit run painel\app.py
