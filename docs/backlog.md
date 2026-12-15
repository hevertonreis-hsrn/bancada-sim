# Backlog do Bancada

## Decisões tomadas

- **Interface:** Dear ImGui, sobre OpenGL 3.3 core. Motivo: já usamos OpenGL para o traço, e o ImGui compartilha a mesma janela e o mesmo contexto.
- **Temas:** claro e escuro desde o início. A tela do osciloscópio fica escura nos dois temas, como um instrumento real.
- **Esquema ortogonal:** fios sempre em ângulo reto. Símbolos giram em 90° e podem ser espelhados. Sem diagonais.
- **Símbolos:** convenção IEC com contorno e preenchimento nos polígonos fechados, como na biblioteca do Proteus. Resistor em retângulo, fonte em círculo.
- **Animação da corrente:** opcional, ligável e desligável. Sentido convencional, do positivo para o negativo.
- **Exportação:** SVG e PDF, a partir das primitivas vetoriais dos símbolos.

## Interface

Concluído:
- [x] Layout com barra, biblioteca, canvas, inspetor e painel do osciloscópio (etapa 1)

Em andamento:
- [ ] **3.0 Tema claro e escuro.** Paleta centralizada em uma estrutura `Theme`. Nenhuma cor escrita direto no código de desenho. A tela do osciloscópio não muda de cor.
- [ ] **3.1 Símbolos no `core/`.** Primitivas (polilinha, polígono fechado com preenchimento, círculo), pinos, rotação de 90° e espelhamento. Testes de rotação e de posição dos pinos.
- [ ] **3.2 Canvas editável.** Colocar peças da biblioteca, selecionar, mover, apagar e fios ortogonais entre pinos.
- [ ] **3.3 Inspetor.** Editar nome e valor da peça selecionada.

Próximas:
- [ ] **4. Esquema vira circuito.** Gerar o `Circuit` a partir do modelo de esquema e rodar o ngspice. O teste do RC já serve de referência.
- [ ] **5. Painel do osciloscópio completo.** Canal ligado a um nó escolhido, escala e deslocamento por canal, base de tempo, gatilho, cursores A e B e leituras (Vpp, Vmáx, Vmín, Vrms, frequência, período).
- [ ] **6. Animação da corrente (opcional).** Pontos que se movem no sentido convencional, com velocidade proporcional à corrente. Liga e desliga por um botão. Depende da etapa 4.
- [ ] **7. Arquivo do esquema.** Salvar e abrir (`.ckt`), com formato versionado.
- [ ] **8. Exportação SVG e PDF.** A partir das primitivas dos símbolos.

Ideias para depois:
- [ ] Mais de um osciloscópio ou canal no painel, modo X-Y e persistência por botões.
- [ ] Docking no ImGui, para o usuário redimensionar as áreas. Exige a versão "docking" da biblioteca.
- [ ] Fonte TTF com tipografia próxima da imagem de referência.
- [ ] Escala de HiDPI. Hoje o viewport assume 100% de escala.

## Simulação

- [ ] **Fonte de pulso.** Como segunda fonte, com período, largura, amplitude e tempo de subida. Depois da etapa 4.
- [ ] **Amp op ideal.** Modelado como fonte controlada de tensão com ganho alto, sem depender de biblioteca externa.
- [ ] **Diodo.** Modelo do ngspice, para a ponte retificadora.
- [ ] **Netlist da fase 6** (Tennis for Two), quando o esquema estiver pronto.

## Gatilho e medição

- [x] Gatilho de subida com histerese (core, testado)
- [x] Gatilho integrado ao simulador da fonte senoidal
- [ ] Gatilho de descida e modo de disparo automático ou normal
- [ ] Cursores A e B com leituras de Δt, ΔV e 1/Δt

## Performance

- [ ] Decimação só quando o sinal ou a escala mudam, não a cada quadro.
- [ ] Colunas de decimação iguais à largura do gráfico (hoje é fixo em 624).
- [ ] Renderização sob demanda, com `glfwWaitEvents`, para reduzir o uso da GPU quando nada muda.
- [ ] Cronometragem por quadro, separando simulação, decimação e desenho.
- [ ] Simulação em thread separada, com buffer circular, para não travar a interface.
- [ ] Tamanho fixo do FBO de fósforo, sem recriar a cada redimensionamento.
- [ ] Revisar a cópia do `vector` em `NgSpiceEngine::vector`.
- [ ] Halo: formato RGBA8, leitura com interpolação linear (17 → 9 amostras), resolução de um quarto.
- [ ] Ganho do halo, meia-vida do fósforo e brilho como controles na interface.

## Qualidade e CI

- [ ] Avisos como erro: `-Wall -Wextra -Werror` no GCC e no Clang, `/W4 /WX` no MSVC.
- [ ] Sanitizers ASan e UBSan no CI do Linux.
- [ ] `.clang-format` e `.editorconfig` na raiz do repositório.
- [ ] Unificar o runtime do MSVC (`/MD` ou `/MT`) e eliminar o aviso LNK4098.
- [ ] README com a versão mínima do OpenGL (3.3 core) e os passos de build.

## Documentação

- [ ] `docs/performance.md`: manter as medições por etapa.
- [ ] Documento de símbolos: pinos, orientações e convenções adotadas.