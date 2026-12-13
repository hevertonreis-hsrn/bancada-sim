# Desempenho

Este documento registra as medições de desempenho do simulador e do osciloscópio, com as condições de cada uma e a conclusão tirada delas. Cada medição usa a mediana de várias execuções, porque o sistema operacional introduz ruído grande em tempos pequenos.

## Simulação

### Condições

- **Sistema:** Windows 11, notebook (modelo da CPU não registrado; GPU Intel UHD Graphics).
- **Build:** Release, MSVC (Visual Studio 2026).
- **Motor:** ngspice 42, em modo shared library (DLL do KiCad 8.0).
- **Circuito:** RC passa-baixas, com V1 = 5 V, R1 = 1 kΩ e C1 = 1 µF.
- **Medição:** `simcli.exe` com `std::chrono::steady_clock`, separando carga da DLL, simulação e leitura dos dados.

### Resultados

#### Cenário de 5 ms (passo de 1 µs, 5 011 pontos)

| Build | Simulação (mediana) | Faixa observada | Execuções |
|---|---|---|---|
| Debug | 14,7 ms | 10,8 a 31,6 ms | 10 |
| Release | 13,6 ms | 11,0 a 15,6 ms | 10 |

#### Cenário de 1 s (passo de 1 µs, 1 000 011 pontos)

| Build | Simulação (mediana) | Leitura (mediana) | Execuções |
|---|---|---|---|
| Debug | 1 923 ms | 4,7 ms | 10 |
| Release | 1 896 ms | 2,3 ms | 20 |

#### Cenário de 1 s com `tmax` = 10 µs (100 015 pontos)

| Build | Simulação (mediana) | Leitura (mediana) | Execuções |
|---|---|---|---|
| Release | 227 ms | 0,40 ms | 10 |

A carga da DLL ficou entre 11 e 17 ms em todos os cenários, sem diferença relevante entre eles.

### Conclusões

1. **O build Release quase não muda a simulação.** A diferença fica em torno de 1%, dentro do ruído. O trabalho pesado está dentro da DLL do ngspice, que já vem otimizada. O ganho do Release aparece só no código do projeto, na leitura dos dados.

2. **O gargalo é o número de passos internos do solver.** Com passo interno máximo de 1 µs, a simulação de 1 s gera 1 milhão de passos. Com `tmax` = 10 µs, o solver dá cerca de 100 mil passos.

3. **Com `tmax` = 10 µs, a simulação ficou cerca de 8,4 vezes mais rápida** (1 896 ms para 227 ms). Como o número de pontos caiu 10 vezes, o ganho ficou um pouco abaixo disso, por causa do custo fixo de cada execução.

4. **A precisão se manteve no teste do RC.** O teste `tmax de 10 us mantém a precisão do RC` compara todos os pontos com a fórmula analítica, `v(t) = 5 · (1 − e^(−t/RC))`, e passa com tolerância de 0,05 V.

5. **A leitura dos dados também ficou mais rápida**, porque há menos pontos para copiar: de 2,3 ms para 0,40 ms.

### Limitações da simulação

- A precisão foi verificada só para um circuito suave, com constante de tempo de 1 ms. Um circuito com transientes rápidos pode exigir passos menores. Por isso o `tmax` é um parâmetro explícito, e não um valor padrão.
- O teste de 1 kHz (senoide) ainda não foi repetido com `tmax`. Precisa ser verificado antes de usar o parâmetro com o osciloscópio.
- O custo fixo por execução (carga e configuração do solver) não foi otimizado.

## Renderização do osciloscópio

### Condições

- **Sistema:** Windows 11, notebook, GPU Intel UHD Graphics, vsync ligado (intervalo alvo de 16,7 ms).
- **Build:** Debug e Release, MSVC (Visual Studio 2026).
- **Janela:** 1600 × 900 pixels, 1600 colunas de decimação, MSAA 4×.
- **Cena:** senoide de 2 Vp a 1 kHz, em 10 ms, com 1 V/div.
- **Fósforo:** meia-vida de 200 ms, acumulador RGBA16F.
- **Animação:** 4 subquadros por quadro, fase avançando 2 voltas por segundo.
- **Medição:** `steady_clock` por etapa, com a mediana de cada 120 quadros. Uma execução por build (12 relatórios com animação em Debug, 8 em Release).

### Resultados

Faixas observadas por relatório, com a animação ligada:

| Build | Intervalo entre quadros | Gerar senoide (por subquadro) | Montar vértices (por subquadro) | Enviar e desenhar (por subquadro) |
|---|---|---|---|---|
| Debug | 16,66 a 20,43 ms | 0,91 a 1,16 ms | 2,60 a 3,38 ms | 0,099 a 0,125 ms |
| Release | 16,63 a 16,71 ms | 0,138 a 0,159 ms | 0,120 a 0,164 ms | 0,074 a 0,109 ms |

Em Release, o custo total de CPU por quadro fica em torno de 1,5 ms, que é cerca de 9% do orçamento de 16,7 ms.

### Conclusões

1. **Release mantém o intervalo travado no vsync com a animação ligada.** O custo de CPU por quadro é de cerca de 1,5 ms, com folga de mais de 90% do orçamento.

2. **Debug não consegue manter 60 FPS com a animação.** O custo de CPU sobe para cerca de 16 ms por quadro, quase todo o orçamento. Qualquer pico vira atraso visível, e o intervalo fica entre 17 e 20 ms (cerca de 54 FPS). Como o build de usuário é o Release, a Debug não é referência para decisões de desempenho.

3. **Em Debug, montar os vértices é o maior custo** (cerca de 70% do tempo por subquadro). Em Release, geração da senoide e montagem dos vértices pesam quase igual, e o desenho é pequeno. O build Debug do MSVC desativa otimizações e ativa verificações de depuração da biblioteca padrão, o que pesa mais em laços com `push_back` e alocações.

4. **O número de subquadros é o principal multiplicador de custo.** Cada subquadro repete geração da senoide e montagem dos vértices. Diminuí-lo reduz o custo, mas aumenta a falha entre os passos do rastro.

### Limitações da renderização

- Cada build foi medido em uma execução. Repetir em outras sessões antes de comparar valores finos.
- O custo de GPU do brilho em volta do traço ainda não foi medido. Esse efeito precisa de uma nova medição antes de ser incorporado.
- A medição vale para a janela de 1600 × 900 e para uma GPU integrada. Em outra resolução, o número de colunas e o custo mudam.
- O intervalo entre quadros inclui a espera do vsync, então ele mostra se o quadro cabe no orçamento, e não o custo exato do desenho.

## Conclusões gerais

- A simulação fica dentro da DLL do ngspice, e o caminho de ganho é reduzir passos do solver com `tmax`, não trocar o build.
- A renderização está dentro do orçamento de 60 FPS no build Release, com folga, e o gargalo em Debug é a geração de vértices.
- As próximas otimizações devem ser decididas com medição em Release, incluindo o custo de GPU do brilho.

## Como reproduzir

### Simulação

```powershell
cmake --build build --config Release
.\build\Release\simcli.exe 1            # 1 s, passo automático
.\build\Release\simcli.exe 1 0.00001    # 1 s, tmax de 10 µs
```

Execute cada comando pelo menos dez vezes e use a mediana. Descarte a primeira execução, que costuma ser mais lenta por causa do cache do sistema.

### Renderização

```powershell
cmake --build build --config Release
.\build\app\Release\bancada_app.exe
```

Ligue o checkbox **Animar fase** e espere ao menos 120 quadros para cada relatório. O console imprime as medianas no formato `[perf] quadro ... | senoide ... | vertices ... | envio+desenho ...`. Compare sempre o build Release com o Release.

### Renderização: custo do halo na GPU (Release, Intel UHD Graphics, 1600 × 900)

| Estado | Mediana do `present` | Faixa observada | Amostras |
|---|---|---|---|
| Halo ligado | 4,76 ms | 4,08 a 5,68 ms | 21 relatórios de 120 quadros |
| Halo desligado | 1,76 ms | 1,25 a 2,12 ms | 17 relatórios de 120 quadros |

O halo custa cerca de 3 ms por quadro na GPU. O custo não muda com a animação, porque depende do tamanho da tela. Sem o halo, a composição base já custa 1,76 ms (MSAA 4× em 1600 × 900). Não foi medido o quadro inteiro na GPU: o total ainda precisa de um cronômetro do início do quadro até o swap.

### Renderização: quadro inteiro na GPU (Release, Intel UHD Graphics, 1600 × 900)

| Animação | Halo | Mediana | Faixa observada | Relatórios |
|---|---|---|---|---|
| Ligada | Ligado | 7,04 ms | 6,28 a 7,87 ms | 15 |
| Ligada | Desligado | 5,19 ms | 3,46 a 6,26 ms | 15 |
| Desligada | Ligado | 7,23 ms | 5,89 a 8,29 ms | 12 |
| Desligada | Desligado | 4,29 ms | 3,72 a 5,41 ms | 19 |

O pior caso (animação e halo ligados) ocupa cerca de 42% do orçamento de 16,7 ms. O halo custa de 1,9 a 2,9 ms por quadro. A animação custa cerca de 0,9 ms com o halo desligado. Rodadas independentes deram resultados com diferença de até 0,2 ms nas medianas. O quadro sem halo e sem animação custa 4,3 ms, que inclui composição, grade, feixe e interface, e não foi separado.