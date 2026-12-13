## Visual (adiado)
- [ ] Controle de brilho do feixe na interface
- [ ] Controle de ganho do halo na interface
- [ ] Controle de meia-vida do fósforo na interface
- [ ] Halo mais barato: textura RGBA8 e interpolação linear (de 17 para 9 leituras por passada)
- [ ] Halo em quarto de resolução, se a medição indicar necessidade
- [ ] Cronometrar trechos do quadro em sequência para separar composição, grade e interface
- **Separar halfWidth em x e y** (`trace_geometry`). Hoje a mesma meia-largura define a espessura horizontal e a altura de cada coluna. Com 2 px, cada pixel fica coberto por cerca de quatro colunas, e a soma aditiva do fósforo cria manchas mais brilhantes nos trechos planos. Proposta: meia-largura em x de ~0,5 px e meia-altura em y de ~2 px. Fazer com TDD em `trace_geometry`.
- Controles de brilho, ganho do halo e meia-vida do fósforo (sliders).
- Halo: RGBA8, leitura com interpolação linear (17 → 9 amostras), resolução de um quarto.
- Cronometrar trechos da renderização em sequência.

## Funcionalidades principais (próximas)
- [ ] Ligar o simulador ao osciloscópio: exibir a tensão de um nó simulado, e não só a senoide sintética
- [ ] Escala vertical (V/div) e posição vertical por canal, ligadas ao traço
- [ ] Base de tempo (s/div), com decimação compatível com a janela visível
- [ ] Gatilho com nível e borda, para estabilizar sinais periódicos
- [ ] Canal 2 e modo dual
- [ ] Cursores A e B com leituras de Δt e ΔV
- [ ] Modo X-Y
- [ ] Fonte de pulso e fonte senoidal configuráveis na interface
- [ ] Circuito Tennis for Two como netlist de referência (Fase 6)
