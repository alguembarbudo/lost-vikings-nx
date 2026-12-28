> Nota: nesta versão pública, as referências ao ambiente de execução foram generalizadas para "emulador".

## 2026-12-16 — Branch pública travada no perfil sem emuladores

- A branch release/public-no-emulators-20261216 agora define PUBLIC_BUILD ?= 1 por padrão e aborta com erro se PUBLIC_BUILD for definido como 0.
- A variante pública continua mantendo o overlay normal, OPTIONS, inventário, PASSWORD e co-op local; os cores SameBoy/mGBA e o caminho de Easter egg permanecem excluídos pelo pré-processador.
- A branch release/friend-easter-egg-20261216 continua com emuladores e Easter egg para compartilhamento privado.
- Revisão estática confirma a macro pública aplicada pelo Makefile; build devkitPro e teste no emulador da variante pública permanecem pendentes.

## 2026-12-16 — Variante pública sem emuladores, mantendo overlay

- Criada a branch release/public-no-emulators-20261216 separada da edição privada com Easter egg.
- Makefile.switch aceita PUBLIC_BUILD=1; define LOST_VIKINGS_PUBLIC_BUILD, não ativa SAMEBOY_SWITCH_ENABLED/MGBA_SWITCH_ENABLED, não compila os módulos SameBoy/mGBA e não liga o core mGBA.
- O diretório de objetos público recebe o sufixo -public para evitar reutilização de objetos da variante privada.
- src/sdl/v2_ui.cpp exclui somente a integração dos emuladores, atalhos L3/R3, navegador de ROMs, renderização dos emuladores e Easter egg Mario GB na variante pública.
- Menu overlay normal, OPTIONS, inventário, controles e cooperativo permanecem no código comum.
- Comando público NOGENCODE: make -j4 -f Makefile.switch PUBLIC_BUILD=1 NOGENCODE=1 switch-nogen.
- Validação realizada nesta etapa: revisão estática das alterações remotas. Build devkitPro/NRO e teste no emulador ainda pendentes.

## 2026-12-10 — Integração mGBA para GBA (implementada no código; build pendente)

- Fonte fixada no mGBA oficial 0.10.5 (tag de release), licença Mozilla Public License 2.0; SHA-256 do arquivo-fonte: 91D6FBD32ABCBDF030D58D3F562DE25EBBC9D56040D513FF8E5C19BEE9DACF14.
- Core GBA estático integrado ao build Switch via CMake/devkitA64; frontend independente não é incluído. SameBoy permanece separado e inalterado.
- R3 abre o seletor de ROMs GBA em `sdmc:/switch/lost-vikings-nx/roms`; suporta `.gba` e `.agb`, navegação D-pad/stick, A para iniciar e B/R3 para voltar.
- Durante o jogo GBA, R3 retorna ao Lost Vikings; controles A/B, X/Y, L/R, Start/Select, direcional e analógico são encaminhados ao core.
- Áudio SDL2 com conversão de taxa via SDL_AudioStream; saves `.sav` ao lado da ROM, mantidos pelo VFile gravável do mGBA e sincronizados no unload/fechamento.
- Nenhuma compilação ou instalação executada nesta etapa. Build, validação do NRO e teste em emulador/Switch permanecem pendentes.
- Backups dos arquivos preexistentes criados em `backups/mgba-switch-integration-<timestamp>`. Sem commit, push ou staging.
## 2026-12-07 — Controles Switch: inventário, Joy-Con e overlay

- Inventário: A seleciona, B desmarca, X abre/fecha, Y mantém a ação de item/consumo.
- L/R do controle completo e SL/SR dos Joy-Con separados alternam o viking no gameplay.
- Joy-Con esquerdo e direito identificados separadamente; SL/SR usam os botões PADDLE mapeados pelo SDL.
- Controle completo: ambos os analógicos movimentam no gameplay e navegam no overlay.
- Overlay do controle completo: L2 volta, R2 confirma, + e - alternam; A/B/X/Y e L/R permanecem no gameplay.
- Joy-Con separado: stick e direcional navegam; SL volta, SR confirma; + e - alternam; abrir pausa e fechar retoma.
- R3/L3 sem função. L/R e L2/R2 físicos do Joy-Con separado sem função.
- Fluxo nativo de OPTIONS preservado separadamente pelo back_page()/PRESENTER_RETURN_SIGNALLED.
- Áudio e Makefile não alterados. Sem commit ou push.
- Backups criados antes da gravação. Build e validação em hardware pendentes.

# Lost Vikings — Nintendo Switch Homebrew

## 1. Objetivo

Portar e executar Lost Vikings no Nintendo Switch, usando o emulador como ambiente de teste.

Projeto do usuário:
`C:\Users\dias\lost-vikings-nx`

O projeto `lost-vikings-nx` é independente e não é um fork de `akaWolf/LostVikings`.
O repositório `https://github.com/akaWolf/LostVikings` é apenas uma referência externa para comparação técnica.
## 2. Regras obrigatórias de continuidade

Este arquivo é a fonte de verdade do projeto.

1. Ler este documento antes de iniciar qualquer trabalho.
2. Atualizar o documento após cada etapa relevante.
3. Registrar decisões, alterações, diagnósticos e resultados.
4. Não tratar hipóteses como fatos confirmados.
5. Não repetir investigações já descartadas.
6. Fazer backup antes de alterar arquivos existentes.
7. Preferir scripts PowerShell completos e automatizados.
8. Scripts de diagnóstico devem exibir e copiar os resultados usando `Set-Clipboard`.
9. Não compilar ou instalar versões sem identificar a origem do código.
10. Após compilar, copiar automaticamente o NRO para o SD do emulador.
11. Antes de substituir o NRO instalado, criar backup.
12. Comparar SHA-256 do NRO compilado com o NRO instalado.
13. Não declarar que o jogo funciona sem teste confirmado.
14. Registrar o último ponto alcançado no boot e o próximo ponto de investigação.
15. Não investigar outros emuladores: o ambiente de teste escolhido é o indicado neste registo.
16. Não executar `build_content.py` para o boot vanilla; ele é destinado a conteúdo adicional e depende de arquivos externos.
17. Não remover nem modificar correções já confirmadas sem necessidade e diagnóstico.

## 3. Ambiente

### Projeto
`C:\Users\dias\Downloads\LostVikings-Switch`

### Executável do emulador
`<emulador>`

### Pasta SD emulada
`<SD do emulador>`

### Arquivos de conteúdo
- `DATA.DAT`
- `ds_static.bin`
- `exe_static.bin`
- `vikings.nro`
- `boot_trace.txt`

### Toolchain
- Bash: `C:\devkitPro\msys2\usr\bin\bash.exe`
- `DEVKITPRO=/opt/devkitpro`
- `DEVKITARM=/opt/devkitpro/devkitARM`
- `PKG_CONFIG_PATH=/opt/devkitpro/portlibs/switch/lib/pkgconfig`

### Compilação
```bash
make -f Makefile.switch clean
make -j4 -f Makefile.switch
```

## 4. Instalação do NRO

Origem:
`C:\Users\dias\Downloads\LostVikings-Switch\vikings.nro`

Destino:
`<SD do emulador>\vikings.nro`

Procedimento obrigatório:
1. Confirmar que o emulador está fechado.
2. Fazer backup do NRO anterior.
3. Compilar.
4. Copiar o NRO novo.
5. Comparar SHA-256 de origem e destino.
6. Registrar o resultado.

## 5. Dados dos arquivos validados

### DATA.DAT
- Tamanho: 1.570.444 bytes
- MD5: `6246864aa30778daf5552021ce0dd654`
- SHA-256: `D1E99E1084B7A2092926780CCAA65DA9C7A5CC2985213960D019CAAD65FA7749`
- 535 chunks.
- `roundtrip_identical=True`.
- 527 probes LZSS completos.
- 0 incompletos.
- 8 não testados.
- Diferença de referência apenas nos campos de áudio SETUP do record 0.

### exe_static.bin
SHA-256:
`739C1AD66C031EE3DBB350E60FF6FB935BA272069E78499D65C806509F48E74`

### ds_static.bin
SHA-256:
`93F718670966F02671A7CA1446542C652D3B4380CD58A26EB3F5780B674E5005`

## 6. Diagnóstico de inicialização

### Problema inicial
O jogo iniciava no emulador, mas ficava em loading infinito, sem crash confirmado.

O log confirmava:
- Inicialização de GPU, áudio e controladores.
- `SDL_GetBasePath()` retornava NULL.
- Diretório de trabalho no Switch era `/`.
- `fopen("ds_static.bin", "rb")` falhava com errno 2.

### Correção confirmada: ds_static.bin

Foi acrescentado fallback explícito:

`sdmc:/switch/lost-vikings-nx/<filename>`

O marcador `PATH_DIAG_SDMCPATH_20261130` apareceu no boot_trace, confirmando que o NRO atualizado estava sendo executado.

Trecho confirmado:
```text
PATH: relativo=ds_static.bin resultado=FALHOU errno=2
PATH: sdmc=sdmc:/switch/lost-vikings-nx/ds_static.bin resultado=OK errno=0
VM: ds_static.bin carregado completamente
VM: depois de v2_dos_init_12948
```

Resultado: abertura e leitura completa de `ds_static.bin` confirmadas.

**Regra:** preservar essa correção.

## 7. Correção atual: DATA.DAT

Função:
`v2_open_data_dat()` em `src/sdl/v2_vm.cpp`.

A função é chamada por:
`v2_open_data_dat_12989()`.

Foi acrescentado o caminho:

`sdmc:/switch/lost-vikings-nx/`

A função agora tenta:
1. Diretório atual.
2. Diretório SD do emulador.
3. Diretório retornado por `SDL_GetBasePath()`.

O usuário conferiu o código nas linhas 2375–2421.

Backup anterior criado:
`src/sdl/v2_vm.cpp.backup_DATA_DAT_SDMCPATH_20261130_120100`

Outro backup foi criado antes da substituição da função; consultar os arquivos `.backup_DATA_DAT_FIX_*` no projeto para identificar o nome exato.

## 8. Estado atual — 30/11/2026

### Confirmado
- O emulador é o ambiente de teste escolhido.
- O NRO atualizado já conseguiu abrir e ler `ds_static.bin`.
- A inicialização passou por `v2_dos_init_12948`.
- A função `v2_open_data_dat()` recebeu fallback para o SD.
- O código foi conferido pelo usuário.

### Aguardando confirmação
- Resultado da compilação atual.
- Cópia do NRO atualizado para a pasta SD.
- Teste da abertura de `DATA.DAT`.
- Continuação da inicialização após `v2_open_data_dat_12989()`.

### Próximo passo
Após a compilação:
1. Confirmar que o NRO foi instalado e que os hashes coincidem.
2. Executar o jogo no emulador.
3. Obter o final atualizado de `boot_trace.txt`.
4. Verificar abertura de `DATA.DAT`, leitura do cabeçalho e magic `0x6969`.
5. Identificar a próxima função em que a execução para.
6. Atualizar este documento antes de iniciar outra alteração.

## 9. Histórico de sessões

### 30/11/2026
- Diagnóstico do caminho de `ds_static.bin`.
- Correção com fallback SD.
- Confirmação de leitura completa de `ds_static.bin`.
- Identificação do próximo bloqueio após `v2_dos_init_12948`.
- Preparação da correção de caminho de `DATA.DAT`.
- Compilação da correção em andamento; resultado ainda não confirmado.

### Atualização — 30/11/2026 — Primeiro teste após correção de DATA.DAT

- Compilação: confirmada pelo usuário.
- Execução no emulador: confirmada pelo usuário.
- Comportamento observado: aparentemente passou da primeira splash screen e ficou em tela preta.
- Causa da tela preta: ainda não identificada.
- Não presumir que DATA.DAT foi carregado corretamente até conferir o boot_trace.
- Próxima ação: analisar as últimas linhas do boot_trace.txt antes de modificar o código.


### Teste de tela preta — 30/11/2026
- Trace anterior preservado em backup.
- Captura limpa preparada para uma execução isolada.
- Objetivo: identificar o ponto alcançado após iniciar a thread do jogo.
- Resultado: aguardando nova execução no emulador.


### Captura isolada — 2026-11-30 12:09:42
- Resultado da execução registrado pelo usuário será analisado a partir do trace limpo.
- Próximo passo: localizar a última etapa efetivamente executada.


### Diagnóstico da tela preta — 30/11/2026

- Captura limpa realizada no emulador.
- Processo emulador permaneceu ativo durante a captura.
- Trace chegou a MAIN: depois de v2_game_thread_start.
- Nenhum registro posterior da thread apareceu.
- A abertura de DATA.DAT ainda não foi confirmada pelo trace.
- Próxima etapa: examinar a criação da thread, sua função de entrada e a chamada de v2_open_data_dat_12989().
- Nenhuma alteração de código realizada nesta etapa.



### Atualização — 30/11/2026 — DATA.DAT confirmado; investigação da tela preta

#### Resultados confirmados nesta sessão
- O trace do emulador confirmou a abertura de `DATA.DAT`:
  - `DATA.DAT OPEN=OK`
  - `HEADER=DATA.DAT`
  - `HEADER_READ=8`
  - `MAGIC=6969` (0x6969).
- Portanto, a abertura e leitura inicial do cabeçalho de `DATA.DAT` estão confirmadas. Não voltar a tratar esse ponto como pendente sem nova evidência.
- A thread do jogo iniciou e completou as 12 fases do primeiro frame.
- A música toca; o emulador permanece ativo, sem crash confirmado.
- O sintoma atual continua sendo tela preta.
- O caminho de `ds_static.bin` permanece validado e deve ser preservado.

#### Hipótese atual — ainda não confirmada
A investigação passa para o caminho de apresentação SDL, em especial `v2_present_layers()` e o uso de texturas/render targets. É possível que uma chamada SDL esteja falhando sem que o retorno seja verificado. Isso ainda é hipótese, não diagnóstico.

#### Próxima etapa
Fazer uma instrumentação de diagnóstico, sem alterar a lógica de renderização:
1. Registrar nome, flags e formatos do renderer SDL.
2. Registrar `SDL_RenderTargetSupported()`.
3. Registrar sucesso/erro na criação das texturas KX (atlas, overlay e target).
4. Registrar retorno de `SDL_SetRenderTarget()`, `SDL_UpdateTexture()` e `SDL_RenderCopy()` no primeiro frame, sem inundar o trace.
5. Compilar, instalar no SD emulado do emulador com backup e comparação SHA-256, executar e recolher o trace.

Antes do patch, fazer backup de `src/sdl/render_v2.cpp` e confirmar os trechos/âncoras atuais. Não alterar DATA.DAT, assets, fallback de caminho ou `build_content.py` nesta investigação.

### Atualização — 2026-12-01 — Identidade do projeto e diagnóstico de chunks

- Caminho local canônico confirmado: `C:\Users\dias\lost-vikings-nx`.
- O projeto do usuário é independente; não é fork de `akaWolf/LostVikings`.
- `akaWolf/LostVikings` é somente referência externa para comparação técnica.
- Corrigido o cabeçalho deste log sem remover o histórico anterior.
- Instrumentação temporária adicionada à carga de recursos em `src\sdl\v2_vm.cpp`.
- A instrumentação registra IDs dos chunks, segmentos DS, tamanhos retornados por `v2_read_chunk` e contagem de bytes não nulos nos buffers TGFX, GS, TILEMAP e BG.
- Limite de oito registros para evitar inundar o trace.
- Backups datados criados antes das alterações.
- Nenhuma alteração no áudio, no renderizador ou no projeto Windows original.
- Compilação e teste no emulador ainda pendentes.
- Próximo passo: compilar pelo MSYS2 do devkitPro, executar no emulador e recolher as linhas `[V2-CHUNK-DIAG]` do `boot_trace.txt`.
## 2026-12-02 — Correção da atualização de m2c base
- Backup: .\src\sdl\v2_render_funcs.cpp.backup_m2c_base_switch_20261202-155433
- v2_set_m2c_base agora aceita atualizar a base quando recebe um ponteiro válido.
- Objetivo: permitir a transição de v2_m2c_buf para raddr(0,0) após o startup original.
- Teste de execução no Switch: pendente.

## 2026-12-02 — Diagnóstico de execução do chunk 01C6
- Objetivo: identificar o último endereço executado pelo executor gerado.
- Arquivo alterado: `src/sdl/gen/exec_01c6.cpp`.
- Backup: `src\sdl\gen\exec_01c6.cpp.backup_20261202-173810`.
- Log de execução: `GEN-EXEC-END` registra last_pc, vm_pc, retorno e max_ops nas primeiras 32 chamadas.
- Áudio e demais sistemas: não alterados.
- Teste de compilação: iniciado após esta alteração.
- Próximo passo: analisar `GEN-EXEC-END` e verificar se a execução alcança 0x7779.

## 2026-12-03 — Build acompanhado do patch VSYNC
- BUILD=SUCESSO; NRO=INSTALADO; TESTE NO SWITCH=PENDENTE
- Log: C:\Users\dias\lost-vikings-nx\backup-vsync-safety-20261203-091718\build-em-tempo-real.log
- Backup: C:\Users\dias\lost-vikings-nx\backup-vsync-safety-20261203-091718

## 2026-12-03 — Build e instalacao da protecao da VM de animacao
- A protecao da janela de sub-sprites ja estava aplicada em v2_vm_run_anim_frame; este procedimento nao reaplicou nem alterou a correcao.
- A instrumentacao temporaria diag_mark A-H foi verificada como ausente antes da compilacao.
- O aviso SDL_MAIN_HANDLED redefined e uma advertencia de macro duplicada entre Makefile.switch e v2_main.cpp; nao e, por si so, erro de compilacao.
- Build limpo, instalacao e igualdade SHA-256 confirmados pelo script de recuperacao.
- Audio e implementacao de som nao foram modificados.
- Validacao visual no emulador permanece pendente; nao declarar a tela preta resolvida sem execucao.
## 2026-12-03 — Saída nativa Switch e investigação do split-screen
- Backup prévio: `backup-switch-display-split-20261203-141240`.
- No build Switch, a janela inicia em tela cheia seguindo a saída ativa: 1280×720 no portátil e até 1920×1080 na TV; o apresentador existente preserva a proporção 4:3.
- As câmeras por jogador já são registradas nos snapshots, mas a composição atual ainda gera uma visão por quadro. A tela dividida e a junção automática continuam pendentes; a proposta é juntar quando as câmeras estiverem próximas e separar com um limite maior para evitar alternância rápida.
- `NOGENCODE=1` e áudio não foram alterados. Compilação pendente.
## 2026-12-03 - Seletor de layout para split-screen
- Backup previo: `backup-split-screen-20261203-continue`.
- O menu de opcoes agora oferece `SHARED`, `AUTO`, `VERTICAL` e `HORIZONTAL`; a escolha e persistida em `v2_options.cfg` como `split_screen`.
- Nesta etapa o seletor ainda nao altera a imagem. A integracao visual depende de compor e apresentar duas visoes de camera no mesmo quadro.
- Investigacao: `V2PresentLayers` representa uma unica vista; `Snap` ja contem as cameras de co-op e os comandos de sprites guardam coordenadas de mundo. O compositor de camadas usa buffers compartilhados e o estado de interpolacao de camera tambem e unico, entao ambos precisam ser separados por vista antes de desenhar simultaneamente.
- Proxima etapa: implementar dois conjuntos de camadas/estado de camera, composicao lado a lado ou empilhada e a juncao automatica com histerese. Manter `NOGENCODE=1` e o caminho sem split intactos.
- Sem compilacao nesta etapa; audio, commit e push nao foram tocados.

## 2026-12-03 - Split-screen funcional e build sem codigo gerado
- split_screen agora controla SHARED, AUTO, VERTICAL e HORIZONTAL no menu e salva a escolha em v2_options.cfg.
- VERTICAL apresenta as duas cameras lado a lado; HORIZONTAL empilha as vistas. AUTO separa acima de 224 px de diferenca e junta abaixo de 176 px para evitar troca repetida. A camera de cada jogador e composta separadamente.
- O caminho split usa o compositor plano por vista; SUBPIXEL continua no caminho compartilhado. Cada vista conserva a proporcao do jogo, com letterbox conforme o formato total do layout.
- Build completo Switch NOGENCODE=1: sucesso, ELF vikings.elf_nogen; objetos isolados em .obj-switch-nogen. O Makefile Switch agora seleciona esse diretorio/nome, sem misturar objetos do build normal.
- Os quatro objetos alterados tambem compilaram. NRO nao foi reconstruido nem instalado; teste visual no emulador pendente.
- Audio, commit e push nao foram tocados.

## 2026-12-03 - Tela de selecao de personagens
- O menu abre uma tela para escolher Erik, Baleog ou Olaf; a troca e validada e aplicada pela thread do jogo.
- Fang e Scorch foram solicitados para a proxima etapa; o usuario confirmou que tem materiais e vai indicar o caminho. O workspace atual ainda nao contem esses recursos.
- Build Switch NOGENCODE=1 recompilado e linkado com sucesso apos as alteracoes. Sem rebuild/instalacao de NRO; teste visual no emulador pendente.
- Audio, commit e push nao foram tocados.

## 2026-12-03 - Materiais de Lost Vikings 2 localizados
- Pasta indicada: C:\\Lost_Vikings_2_PC. A instalacao contem LOSTV.EXE DOS/4GW, arquivos por fase DOS\\*.LVL e uma imagem ISO; nao ha sprites soltos.
- Os recursos de personagem precisam ser localizados/extraidos dos dados do jogo antes de integrar arte e animacoes. Fang e Scorch ainda nao estao no seletor nem na jogabilidade.
- O proximo passo e identificar as tabelas/quadros dos personagens nos arquivos LVL e mapear as acoes que precisam de suporte no motor NX.

## 2026-12-03 - Referencias de sprites de Fang e Scorch
- Catalogo indicado pelo usuario: https://www.spriters-resource.com/snes/lostvikings2/; as paginas de Fang e Scorch foram localizadas na categoria Playable Characters.
- Folhas SNES guardadas como referencias locais em `assets_raw/lv2/`; previews com fundo magenta transparente tambem estao nessa pasta. Os originais foram preservados.
- `assets_raw/lv2/README.md` registra URLs, dimensoes e procedencia. O catalogo consultado nao mostrou uma licenca de reutilizacao; as imagens permanecem fora do Git, conforme o ignore existente.
- O seletor atual aplica um dos tres Vikings do motor DOS. Fang e Scorch exigem suporte a novos dados de sprite/animacao e regras proprias; nao foram marcados como jogaveis apenas por haver folhas de sprites.
## 2026-12-03 - Analise do pacote DOS de Lost Vikings 2
- Instalacao confirmada em `C:\Lost_Vikings_2_PC\C\INTRPLAY\LV2`; os niveis ficam em `DOS\*.LVL` e comecam com o magic `DATA`.
- No fim de `D1.LVL` ha um diretorio tipado com entradas `MAPD`, `MOBD`, `CPLC`, `BOXD` e `RECD`; nao encontrei tags explicitas `SPRT` ou `ANIM` nessa tabela.
- O renderizador NX consome sprites em planos Mode X com mascara por faixa (`v2_render_funcs.cpp`), enquanto as referencias entregues sao folhas PNG do SNES. Ainda falta mapear celulas/animacoes e converter/ligar um formato ao renderer.
- A troca de Vikings atual e baseada em tres slots de objeto DOS e nos scripts originais; adicionar Fang/Scorch com poderes requer novos comportamentos de jogo, alem da arte. Nenhuma mudanca de gameplay foi feita nesta etapa de investigacao.
## 2026-12-03 - Inspecao da ISO LV2 e grade de sprites SNES
- `C:\Users\dias\Downloads\lv2iso` ja e a imagem ISO extraida (estrutura de diretorios). A edicao DOS traz `.LVL` por fase; `WIN95` tem uma variante dos mesmos niveis. Nao ha arquivos soltos de personagem; musica, falas e FMV estao em pastas separadas.
- Os `.LVL` comecam por `DATA` e terminam com diretorio de secoes `MAPD`, `MOBD`, `CPLC`, `BOXD` e `RECD`; os dados estao empacotados dentro dos niveis. A versao WIN95 difere da DOS em muitos bytes, entao nao e seguro tratar uma como copia direta da outra.
- Confirmado o melhor caminho visual: os sheets SNES encaixam no raster 2D atual. Fang e Scorch tem quadros 32x32 numa grade regular: origem (8,8), passo de 40 pixels, ate 10 colunas por 9 linhas de animacao.
- Exportadas 90 celulas transparentes por personagem para `assets_raw/lv2/fang_frames` e `assets_raw/lv2/scorch_frames`, com manifestos CSV; pranchas de contato locais em `assets_raw/lv2/*_frame_atlas.png`. Tudo permanece em pasta ignorada pelo Git.
- Proximo trabalho: mapear linhas de animacao para estados do ator e substituir apenas os comandos de desenho do Viking controlado. Fisica, colisao, scripts e slots originais devem continuar intocados.
## 2026-12-03 - Remocao do retangulo de diagnostico no startup
- Removido de `render_v2.cpp` o teste que preenchia um quadrado vermelho 120x120 nos tres primeiros presents.
- Tambem removidos desse bloco os SDL_RenderReadPixels/Backend diagnostics intrusivos; os traces regulares do boot foram mantidos.
- Confirmacao estatica: sem referencias restantes a `SWDIAG_REDTEST` ou ao teste `rt_dbg` nesse arquivo. Sem build nesta etapa.
## Overlay menu input/pause refactor (20261204-183358)
- Backup: C:\Users\dias\lost-vikings-nx\backup-overlay-menu-20261204-183358
- Overlay visibility is independent from simulation pause; '+' (SDL START) toggles overlay, L3 confirms.
- A/B/X/Y, L/R and BACK retain original gameplay mappings. No L+R chord.
- Pro Controller: left stick navigates overlay; d-pad remains gameplay. Left Joy-Con: d-pad navigates overlay; right Joy-Con and Pro: left stick navigates overlay.
- Restart request reloads the current level through DS_LEVEL_LOAD/frame_flags on the game thread.
- Password/quit option hands off to the game's native ESC password/quit prompt.
- Network UI is hidden in all overlay modes; network implementation remains in source.
- Build/runtime status: pending NOGENCODE build and emulador validation. Known-good installed NRO was not replaced.
- Build result (20261204-183358): NOGENCODE SUCCESS; candidate: C:\Users\dias\lost-vikings-nx\vikings_overlay_candidate-20261204-183358.nro; no installation performed.

## Overlay phone visual pass (20261204-190240)
- Backup: C:\Users\dias\lost-vikings-nx\backup-phone-visual-20261204-190240
- Replaced the plain centered menu panel with a pixel-art phone chassis (bezel, earpiece, camera, side keys and home mark).
- Kept existing menu rows, cursor, scrolling, options, and input behavior unchanged.
- No NRO installed or copied to emulador by this script.
- Build status: pending compact NOGENCODE build and runtime validation.
- Build result (20261204-190240): NOGENCODE SUCCESS; candidate: C:\Users\dias\lost-vikings-nx\vikings_phone_candidate-20261204-190240.nro; no installation performed.

## 2026-12-04 — Diagnóstico dos botões Pro Controller enviados pelo emulador
- Objetivo: identificar se os botões além de A/B chegam como eventos SDL GameController, SDL Joystick ou se são descartados antes de virar bits de jogo.
- Alteração: somente src/sdl/render_v2.cpp; adicionados logs V2-JOY-RAW, V2-PAD-EV e V2-PAD-MAP. Eventos SDL_JOY são apenas observados, nunca convertidos em input, evitando duplicar comandos.
- Mapeamentos existentes em src/sdl/v2_coop.cpp foram validados e preservados: A=0x8000, B=0x4000, X=0x0080, Y=0x0040, L=0x0020, R=0x0010.
- vikings_keymap.cfg, configurações do emulador, lógica de áudio e NRO funcional não foram alterados.
- Backup: $backup.
- Build: NOGENCODE diagnóstico solicitado; resultado registrado abaixo.
- Teste emulador/hardware: pendente; compilação não equivale a validação em execução.
## 2026-12-04 — Mini phone overlay pass (20261204-201257)
- Backup: C:\Users\dias\lost-vikings-nx\backup-phone-compact-20261204-201257
- Main menu moved to the lower-right corner and constrained to a narrow portrait phone panel.
- Existing pixel font downsampled 2:1 to 3x4 pixels; option labels shortened while preserving their ending/value.
- 18 visible rows with compact scrolling; stats and character-selection overlays unchanged.
- Controls, gameplay, audio, emulador mapping and installed vikings.nro untouched.
- Build: NOGENCODE candidate requested; no installation performed.- Build mini phone (20261204-201257): BUILD NOGENCODE: FAILED (exit 2).
- Candidato: nao gerado.
- SHA256: n/a.
- Build log: C:\Users\dias\lost-vikings-nx\build-phone-compact-20261204-201257.log.
- v2_ui.cpp restaurado automaticamente; nenhum candidato foi gerado.
- vikings.nro funcional nao foi substituido; vikings_nogen.nro anterior restaurado quando existia.
## 2026-12-04 — Mini phone overlay pass (20261204-201417)
- Backup: C:\Users\dias\lost-vikings-nx\backup-phone-compact-20261204-201417
- Main menu moved to the lower-right corner and constrained to a narrow portrait phone panel.
- Existing pixel font downsampled 2:1 to 3x4 pixels; option labels shortened while preserving their ending/value.
- 18 visible rows with compact scrolling; stats and character-selection overlays unchanged.
- Controls, gameplay, audio, emulador mapping and installed vikings.nro untouched.
- Build: NOGENCODE candidate requested; no installation performed.- Build mini phone (20261204-201417): BUILD NOGENCODE: SUCCESS.
- Candidato: C:\Users\dias\lost-vikings-nx\vikings_phone_compact_candidate-20261204-201417.nro.
- SHA256: 9F209F787F35B52A429407CE6222D89063EE3FED7203FD8C3B5B476095DF754C.
- Build log: C:\Users\dias\lost-vikings-nx\build-phone-compact-20261204-201417.log.
- v2_ui.cpp mantido com o mini overlay que corresponde ao candidato.
- vikings.nro funcional nao foi substituido; vikings_nogen.nro anterior restaurado quando existia.
## emulador controller diagnostic candidate build (20261204-204127)
- Diagnostic markers already existed in src/sdl/render_v2.cpp; no duplicate instrumentation was inserted.
- Markers: V2-JOY-RAW=2; V2-PAD-EV=2; V2-PAD-MAP=1.
- Existing controller mappings A/B/X/Y/L/R were validated and preserved.
- Build result: BUILD NOGENCODE: SUCCESS.
- Candidate: C:\Users\dias\lost-vikings-nx\vikings_emulador_controller_diag_existing-20261204-204127.nro.
- SHA256: 9F209F787F35B52A429407CE6222D89063EE3FED7203FD8C3B5B476095DF754C.
- Build log: C:\Users\dias\lost-vikings-nx\build-emulador-diag-existing-20261204-204127.log.
- Backup: C:\Users\dias\lost-vikings-nx\backup-emulador-diag-existing-20261204-204127.
- vikings.nro was not replaced or installed; previous vikings_nogen.nro restored when present.
- emulador runtime validation remains pending.
## 2026-12-04 — Switch release default, event diagnostics and performance candidate (20261204-213019)
- Objective: build the Switch runtime with RELEASE=1 (-O2 for SDL/presenter/runtime) while preserving the original m2c translation units at -O0, as required by the Makefile's documented miscompile guard.
- Makefile.switch: Switch defaults to RELEASE=1; release and debug object caches are isolated (.obj-switch[-nogen]-release vs .obj-switch[-nogen]). Explicit RELEASE=0 remains available for debugging.
- render_v2.cpp: added capped V2-KEY-RAW observation at the SDL event queue boundary; existing V2-JOY-RAW, V2-PAD-EV and V2-PAD-MAP traces retained.
- Build: BUILD RELEASE NOGENCODE: SUCCESS. Candidate: C:\Users\dias\lost-vikings-nx\vikings_release_input_diag-20261204-213019.nro. SHA256: 046A759502B7FF09F895B537C3F764C4BB04833B00436ABC1C959776C56BA6E1. Previous NOGENCODE SHA256: F621CB411CDC1EF719EFCCD12D3EB10374B9459D767C8C0C28F9CB0FD6B547D1.
- Build log: C:\Users\dias\lost-vikings-nx\build-release-input-diag-20261204-213019.log. Backup: C:\Users\dias\lost-vikings-nx\backup-release-input-diag-20261204-213019.
- Previous vikings_nogen.nro and vikings.elf_nogen restored after candidate copy. vikings.nro SHA256 before/after: 1CAF8B186967EB426A836A45CA8E473020E038E6EE2F66C75948E0B20B16EF61 / 1CAF8B186967EB426A836A45CA8E473020E038E6EE2F66C75948E0B20B16EF61.
- No installation, audio changes, commits or pushes. Runtime emulador and Switch performance validation remain pending.

## 2026-12-05 - Switch release rebuild and v2_vm recovery
- Rebuilt src/sdl/v2_vm.cpp from the exact HEAD blob, preserving original content and applying the verified multiplayer input, pause, character selection and restart changes.
- Preserved v2_input_recorder_net(0, 1) for network synchronization.
- Whitespace validation passed with core.whitespace=cr-at-eol.
- Switch build: SUCCESS. SDL2 2.28.5; output: vikings.nro.
- SHA256: 9E260AAC95D8ABC33767A6D49031B86E4C0D0FF8A63F343303767F8758BA3B40.
- No installation, audio changes, commit or push. Hardware runtime validation remains pending.
## 2026-12-06 — Switch Save States (primeira etapa)
- SAVE SLOT e LOAD SLOT visiveis tambem no menu normal.
- LEVEL e REWIND continuam restritos ao modo debug.
- Slots 1–9 usam sdmc:/switch/lost-vikings-nx/v2_save_N.state no Switch.
- Escrita verifica fwrite, fflush e fclose.
- Mantido o formato V2S1 e o serializador existente, incluindo DS, VGA, paginas, som e COOP.
- Build e validacao em hardware registrados separadamente.

## 2026-12-06 — Build Save States
- Build Makefile.switch switch: exit code 0.
- Candidato: vikings_savestates_candidate-20261206-123303.nro.
- SHA256: 617DBC32C9B359DC0E1049692A2A089AC3C67AD89E3F4F8A03B73F40820A6B99.
- Comparacao com NRO anterior: DIFERENTE DO ORIGINAL.
- Binarios originais restaurados; validacao em emulador/Switch pendente.

## 2026-12-06 — Interface hierárquica e localização inicial pt-BR
- Reorganizado `src/sdl/v2_ui.cpp` em páginas: menu principal, menu durante a partida, opções por categoria, multiplayer, seleção de slots e acessibilidade.
- A interface própria inicia em português brasileiro; inglês permanece selecionável e a escolha fica persistida em `v2_options.cfg`.
- Fonte pixelada interpreta UTF-8 e desenha acentos portugueses; contraste elevado é uma opção persistente.
- SAVE/LOAD continuam usando `v2_ui_req_save/load` e o serializador V2S1 existente; o formato dos estados não foi alterado.
- O botão QUIT solicita o HOME Menu com `libappletRequestHomeMenu` quando executado como LibraryApplet; outros tipos de applet usam encerramento controlado.
- Sincronizado `src/sdl/v2_vm.cpp` com o snapshot local publicado, que contém o serviço Save State validado.
- Corrigido include ausente de `v2_boot_trace.h` em `src/runtime/asm.cpp`, identificado pelas falhas dos alvos TEST no CI.
- A tradução desta etapa cobre a interface nova e mensagens de sistema mapeadas. Diálogos/narrativa do jogo original ainda não possuem banco pt-BR neste branch.
- Build Switch e teste em emulador/hardware: pendentes; esta etapa ainda não foi compilada pelo usuário.
- Acabamento da interface: página SOBRE com identificação do port, indicação de DATA.DAT original; contador de multiplayer identificado explicitamente como jogadores em rede; glifos `+` e `%` e dimensionamento do rodapé corrigidos.

### AtualizaÃ§Ã£o â€” 2026-12-06 â€” primeira base do Builder
- Adicionado uilder/core/lv_builder.py: valida DATA.DAT com o extrator oficial, compila em cÃ³pia temporÃ¡ria e gera pacote ZIP para o SD.
- Adicionada interface Windows WinForms em uilder/windows/, com publicaÃ§Ã£o self-contained para .NET 8.
- Testes automatizados do nÃºcleo no pacote de desenvolvimento: 7 aprovados.
- O Builder nÃ£o instala arquivos no SD nem altera o NRO da pasta original.
- Build real do NRO e publicaÃ§Ã£o da interface ainda pendentes de validaÃ§Ã£o nesta mÃ¡quina.
- Backup desta instalaÃ§Ã£o: C:\Users\dias\AppData\Local\LostVikingsBuilder\backups\20261206-145002.

## 2026-12-06 â€” Correcao da captura de warnings no build Switch
- Diagnostico: Makefile.switch ja passa -DSDL_MAIN_HANDLED e v2_main.cpp tambem o definia sem guarda, produzindo warning de redefinicao.
- Correcao: definicao local protegida por #ifndef SDL_MAIN_HANDLED; permanece ativa em builds sem a macro externa.
- Runner: stdout/stderr do make redirecionados dentro do Bash para o log; PowerShell nao interpreta warnings do compilador como excecoes.
- Resultado: BUILD FALHOU â€” binarios anteriores restaurados.
- Branch: temp/ui-source-20261206-124552
- Log: C:\Users\dias\lost-vikings-nx\build-menu-ptbr-fixed-20261206-143739.log
- Backup: C:\Users\dias\lost-vikings-nx\backup-build-warning-20261206-143739
- NRO candidato: nao gerado
- Teste no emulador: pendente; nenhuma instalacao no SD foi feita.
## 2026-12-06 â€” Builder 0.2.0-alpha: nÃºcleo C# e fonte incorporado
- Backup: C:\Users\dias\AppData\Local\LostVikingsBuilder\backups\refactor-20261206-200807
- Removido o campo de seleÃ§Ã£o da pasta do repositÃ³rio; o projeto Ã© localizado automaticamente em project-source incluÃ­do na distribuiÃ§Ã£o.
- ValidaÃ§Ã£o de DATA.DAT portada para C#: tabela de offsets, magic 0x6969, hashes e reconstruÃ§Ã£o byte a byte; o original Ã© somente leitura.
- Removido o Python do fluxo de validaÃ§Ã£o e orquestraÃ§Ã£o do Builder.
- publish.ps1 passa a incluir uma cÃ³pia limpa do cÃ³digo-fonte em publish/project-source, excluindo DATA.DAT, .git, binÃ¡rios de build e a pasta Builder.
- O engine C# executa Make na cÃ³pia temporÃ¡ria, grava log e gera ZIP com manifesto SHA-256; nÃ£o instala no SD.
- PublicaÃ§Ã£o .NET self-contained; o usuÃ¡rio final nÃ£o precisa instalar .NET para executar o EXE.
- LimitaÃ§Ã£o pendente: o toolchain Switch devkitPro/MSYS2 e as bibliotecas continuam sendo requisito externo; provisionamento automÃ¡tico serÃ¡ uma etapa separada.
- Testes locais: pendentes nesta mÃ¡quina; a publicaÃ§Ã£o abaixo deve confirmar compilaÃ§Ã£o WinForms e staging do source payload.

## 2026-12-06 - Switch build: correÃ§Ã£o de linkage libnx (applet) 20261206-195345
- Branch: temp/ui-source-20261206-124552
- Backup: C:\Users\dias\lost-vikings-nx\backup-applet-linkage-20261206-195345
- Causa: os headers C do libnx foram incluÃ­dos diretamente em uma unidade C++; os protÃ³tipos ficaram com linkage C++ e nÃ£o resolveram os sÃ­mbolos C da libnx.
- CorreÃ§Ã£o: include switch/applets/libapplet.h envolvido em extern "C", cobrindo tambÃ©m appletGetAppletType declarado por services/applet.h.
- Build exit: 0
System.Object[]
- Log: C:\Users\dias\lost-vikings-nx\build-applet-linkage-20261206-195345.log
- vikings.nro/elf/nacp anteriores restaurados; sem instalaÃ§Ã£o, commit ou push.
- Teste em emulador/Switch: pendente.

### 2026-12-06 — Barra pública de progresso

- Adicionada seção de progresso ao README principal.
- Escopo: integração do port Nintendo Switch e Builder.
- Indicador inicial: 3 de 7 marcos concluídos (43%).
- Concluídos: compilação, execução do NRO no emulador e compilação pelo Builder.
- Em andamento: correção da abertura automática do overlay.
- Pendentes: MainMenu original, teste SR/SL no Switch real e toolchain privada.
- O percentual não representa o progresso total de engenharia do projeto.
- Arquivos alterados: README.md e DEVELOPMENT_LOG.md.
- Nenhum código-fonte do jogo ou Builder foi modificado.

### 2026-12-06 — Correção da abertura automática do overlay

- Causa identificada: v2_ui_draw() abria PAGE_HOME automaticamente no primeiro frame do Switch.
- Correção: preservado o carregamento único de v2_options_ensure_loaded().
- Removida a atribuição automática de v2_ui_menu_open=true e a inicialização forçada da página HOME.
- Estado inicial permanece fechado, conforme std::atomic<bool> v2_ui_menu_open{false}.
- START continua usando menu_toggle() para abrir e fechar o overlay.
- MainMenu nativo não foi modificado.
- Compilação e teste no Switch ainda pendentes.

## 2026-12-07 - MainMenu nativo: entrada OPTIONS
- O menu nativo do script 1C6 ganhou a quarta opcao OPTIONS (texto EXE existente, ID 0x103), cursor e retorno ao menu original.
- A arvore de configuracoes existente abre como submenu a partir dessa opcao; START/M nao fecha essa sessao. B/ESC/voltar no nivel raiz retorna ao MainMenu nativo.
- L3/R3 deixaram de confirmar/alternar a UI; L2/R2 ajustam a opcao destacada.
- Recompilacao original 1C6 byte-identica validada antes da alteracao; novo chunk passou nos limites bruto/comprimido e no round-trip LZSS.
- DATA_OPTIONS.DAT recomposto alterando somente o chunk 0x1C6; os outros 534 chunks comprimidos permaneceram byte-identicos.
- Build Switch: sucesso; candidato vikings_native_menu_20261207-121224.nro, SHA256 9657a04ca4e65d4cbed3ed068fae482326a1f45d7275ec342c042cf26f435f7a.
- DATA.DAT modificado instalado para teste: SHA256 2d450297f4866b7f1dfa98f5920a5610bc03aa964eb8b11a3841964bd336c17e.
- Instalacao: <SD do emulador>/vikings.nro e <SD do emulador>/DATA.DAT. Teste funcional no emulador/Switch: pendente.
- Backups e log: /home/dias/lost-vikings-nx/backups/native-mainmenu-20261207-121224.

## 2026-12-07 - OPTIONS nativo: handoff e traducao pt-BR
- Corrigido o handoff: a VM envia pedido atomico e o presenter configura a pagina OPTIONS; a VM nao escreve mais ui_page/ui_depth/cursor nem pausa a thread enquanto a interface ainda precisa abrir.
- A rotina options_wait continua tickando; fechar no nivel raiz sinaliza retorno e limpa last_char. Timeout de 5 s cancela pedido nao atendido.
- Banco de idioma pt-BR minimo no chunk 0x300 traduz somente o ID 259 para OPÇÕES; os glifos U+00C7/U+00D5 usam WGLY e os demais textos continuam usando a fonte original.
- DATA_OPTIONS_PTBR.DAT preserva os 535 chunks-base byte a byte e acrescenta os chunks 0x300 (pt-BR) e 0x301 (terminador de scan).
- NRO: vikings_native_options_ptbr_20261207-133946.nro; SHA256 80216da3712bfa753a6b189f573c6a4c952457d62810f5398211f7318a42307c.
- DATA.DAT instalado: SHA256 f704ff2d9c785df2f6d8639dc07caf06edca564920b9dbab4b4506654fdc4f15. Idioma padrao do jogo: pt-BR.
- Build Switch: sucesso. Validacao funcional no emulador/Switch: pendente.
- Backups: /home/dias/lost-vikings-nx/backups/native-options-ptbr-20261207-133946.


## 2026-12-07 - Diagnostico persistente do handoff OPTIONS
- Backup: C:\Users\dias\lost-vikings-nx\backups\title-options-handoff-trace-20261207-154941
- Instrumentacao somente diagnostica em v2_ui.cpp e v2_vm.cpp.
- Eventos: VM_DETECTED, REQUEST_PUBLISHED, PRESENTER_OPENED, PRESENTER_RETURN_SIGNALLED, VM_RETURN_ACK e VM_TIMEOUT.
- Heartbeat de 2 segundos na VM e no presenter enquanto a sessao OPTIONS estiver ativa.
- Destino: boot_trace.txt no caminho SD padrao do port; sem dependencia de emulador.
- Audio, renderizador, gameplay e logica de navegacao nao foram alterados.
- Build Switch: em andamento.- 2026-12-08 16:20:19 - Instalado NRO local validado em <SD do emulador>\vikings.nro; SHA256 ED11C1B71B70308B16F4386CE0DC19B9128EFD7294876E187B0FE33025F30061; backup anterior: C:\Users\dias\lost-vikings-nx\backups\install-current-options-nro-20261208-162019-325; teste funcional emulador pendente.

## 2026-12-08 - Build/instalacao OPTIONS nativo
- Build forcado Switch a partir da branch temp/ui-source-20261206-124552; handoff atomico validado nas fontes.
- 1C6.lvsf compilado e conferido byte a byte com chunk 0x1C6; DATA_OPTIONS_PTBR.DAT validado com ID 259 = OPCOES.
- Instalados em conjunto vikings.nro (SHA256 ed11c1b71b70308b16f4386ce0dc19b9128efd7294876e187b0fe33025f30061) e DATA.DAT (SHA256 f704ff2d9c785df2f6d8639dc07caf06edca564920b9dbab4b4506654fdc4f15); v2_options.cfg ajustado para language=pt-BR preservando demais opcoes.
- Backup completo: /home/dias/lost-vikings-nx/backups/options-release-20261208-164203. Build validado; teste funcional no emulador pendente.

## 2026-12-09 20:53:29 â€” Build OPTIONS/PASSWORD NOGENCODE

- O build GENCODE falhou porque chunk_01c6.gen.inc chama 2_vm_op_8A, nÃ£o declarado no executor gerado.
- Para validar o fluxo de interface, compilado com a configuraÃ§Ã£o NOGENCODE igual Ã  do Builder: make -j4 -f Makefile.switch NOGENCODE=1 switch-nogen.
- NRO instalado: <SD do emulador>\vikings.nro (SHA-256 D457729E68A5FE10B8DFE4C0CF05617F7C2FB268F95947B0C245F700B8830F31).
- Pacote pt-BR instalado como DATA.DAT: C:\Users\dias\lost-vikings-nx\DATA_OPTIONS_PTBR_OPTIONS_20261209-203133.DAT (SHA-256 6cfa6608a611bd0ef87c368f005350db9314fdb918653dc29001b429226485a1); original DATA_OPTIONS_PTBR.DAT preservado.
- Backup de instalaÃ§Ã£o: C:\Users\dias\lost-vikings-nx\backup-title-options-nogen-install-20261209-205254
- Teste funcional no emulador: pendente.

## 2026-12-09 21:19:25 - DiagnÃ³stico da transiÃ§Ã£o OPTIONS â†’ PASSWORD

- Confirmado na implementaÃ§Ã£o do VM: opcode  x74 lÃª um endereÃ§o indireto e salta somente quando o valor lido Ã© igual ao acumulador.
- InstrumentaÃ§Ã£o somente diagnÃ³stica: registra quando a ponte escreve  x7FFE (V2-PASSWORD-BRIDGE) e, com V2_TITLE_PASSWORD_TRACE=1, quando o opcode  x74 compara DS_LAST_CHAR, incluindo PC, valor, acumulador, resultado e destino do salto.
- Nenhuma alteraÃ§Ã£o de lÃ³gica de jogo, entrada, Ã¡udio, +/âˆ’, SameBoy ou IT_PASSWORD_EXIT.
- Backup: $backup.
- CompilaÃ§Ã£o e teste emulador: pendentes.
## 2026-12-09 â€” DiagnÃ³stico da transiÃ§Ã£o OPTIONS â†’ PASSWORD (trace em arquivo)

- O trace anterior dependia de V2_TITLE_PASSWORD_TRACE via getenv, que nÃ£o Ã© configurado pelo PowerShell do Windows no processo executado no Switch.
- O registro em stderr tambÃ©m nÃ£o tinha destino de coleta confirmado no emulador.
- A instrumentaÃ§Ã£o foi ajustada para usar 2_boot_trace, que grava e faz flush em sdmc:/switch/lost-vikings-nx/boot_trace.txt.
- Registra a escrita de  x7FFE na ponte e atÃ© 32 comparaÃ§Ãµes relevantes do opcode  x74 no nÃ­vel  x27, incluindo PC, endereÃ§o, valor lido, acumulador, igualdade e destino do salto.
- PrÃ³ximo teste: compilar NOGENCODE, instalar o NRO, reproduzir uma Ãºnica vez OPTIONS â†’ PASSWORD, encerrar o emulador e coletar oot_trace.txt em <SD do emulador>\boot_trace.txt.
- Esta alteraÃ§Ã£o Ã© somente diagnÃ³stica; nÃ£o muda mapeamentos de controle, scripts de menu, entrada da senha ou lÃ³gica de navegaÃ§Ã£o.

## PASSWORD_FILETRACE_DIAG_20261209
- Added file-based password transition diagnostics through v2_boot_trace.
- Bridge records the 0x7FFE write.
- VM opcode 0x74 records up to 32 relevant DS_LAST_CHAR comparisons.
- Trace destination: sdmc:/switch/lost-vikings-nx/boot_trace.txt.
- No controller mappings or password navigation logic changed.

## TITLE_OPTIONS_SERVICE_PROBE_20261209
- Added a 2-second VM-side probe of native level and DS_LAST_CHAR in v2_ui_service.
- Added an explicit trace when IT_NATIVE_PASSWORD is selected in the title OPTIONS presenter.
- Diagnostic-only change; no input mapping, menu navigation, or password VM behavior changed.

## TITLE_OPTIONS_LEVEL_FIX_20261209
- Runtime trace confirmed native OPTIONS wait at level 0x26 with last_char=0x7FFF.
- Updated the title-options session detector from level 0x27 to 0x26.
- Updated the opcode 0x74 password diagnostic gate from level 0x27 to 0x26.
- No 1C6 script, controller mapping, menu navigation, or native password routine changed.
## 2026-12-10 - Native PASSWORD handoff correction
- IT_NATIVE_PASSWORD now resets ui_depth to zero before calling back_page(), forcing the existing title-options exit path instead of merely popping a nested page; the existing VM bridge writes 0x7FFE to DS_LAST_CHAR.
- L3 is intercepted as confirm only inside title_options_mode; outside that presenter its existing mapping is unchanged.
- The opcode 0x74 trace filters for the explicit 0x7FFE comparison and records when the native password branch is actually taken.
- IT_PASSWORD_EXIT was checked unchanged. NOGENCODE build and Switch runtime validation remain pending.
## 2026-12-10 - Native PASSWORD input-path diagnostic
- Added boot_trace diagnostics for controller button events while TITLE OPTIONS is active, including current page, depth, cursor, item enum, and whether the focused item is IT_NATIVE_PASSWORD.
- Added an activation diagnostic before the existing activate() switch. No menu navigation, action, overlay, VM bridge, or gameplay mapping behavior was changed.
- Purpose: determine whether the PASSWORD row is focused and whether its action is actually activated before making further handoff changes.

## 2026-12-10 - OPTIONS nativo direto para PASSWORD; overlay restrito ao gameplay

- assets_raw/lvs/1C6.lvsf: S_options_open preserves native cursor preparation (0xDC00 / 0x1C) and jumps directly to S_password_open. The S_options_wait loop and 0x7FFF presenter sentinel were removed from this path.
- src/sdl/v2_vm.cpp: gameplay state is published using the existing v2_coop_playing(s) predicate.
- src/sdl/v2_ui.cpp: menu_toggle cannot open outside gameplay. When opened, the overlay uses PAGE_GAME without depending on ui_started. Leaving gameplay closes the overlay and clears the pause state.
- The legacy presenter request and V2_UI_TEST visual trigger are also restricted to gameplay.
- IT_PASSWORD_EXIT, SameBoy, audio, and controller mappings were not changed.
- Static patch validation completed. devkitPro build, emulador execution, and Switch testing remain pending.

## SameBoy restaurado (20261210-124938)
- Backup: C:\Users\dias\lost-vikings-nx\backups\sameboy-restore-20261210-124938
- Fonte: origin/debug/sameboy-mario-rom-20261209; SameBoy submodule commit registrado em C:\Users\dias\lost-vikings-nx\backups\sameboy-restore-20261210-124938\restore-sameboy-sources.log.
- Carregador: Mario.gb automatico em sdmc:/switch/lost-vikings-nx/roms; L3 abre/fecha; ROM/saves usam o wrapper SameBoy.
- Integracao do core e build aplicada; build NOGENCODE falhou ou nao passou todos os validadores (exit=2). Ver C:\Users\dias\lost-vikings-nx\backups\sameboy-restore-20261210-124938\build.log.
- NRO nao instalado. Teste de runtime no Switch pendente.
### 2026-12-10 - mGBA fcntl include

- Adicionado <fcntl.h> em src/sdl/mgba_emulator.cpp para declarar O_RDWR e O_CREAT.
- Revisão estática do ciclo de vida do core, save e áudio mGBA 0.10.5.
- Backup: $backup.
- Build, clean, instalação, staging, commit e push: não executados.

### 2026-12-10 - CMake policy compatibility for mGBA

- Adicionado $flag à configuração do core mGBA.
- Compatibilidade com CMake 4.0 ou superior.
- Código-fonte original do mGBA preservado.
- Backup: $backup.
- Build/clean: não executados nesta correção.
- Git staging/commit/push: não executados.

### 2026-12-10 - mGBA MINIMAL_CORE video logger

- Excluído somente src/feature/video-logger.c do target estático mGBA.
- Motivo: incompatibilidade desse recurso opcional com a API MINIMAL_CORE.
- Core GBA e demais fontes preservados.
- Código original do mGBA preservado.
- Backup: $backup.
- Build/clean: não executados nesta correção.
- Git staging/commit/push: não executados.

## 2026-12-10 — mGBA: dependências geradas pelo CMake

- **Objetivo:** evitar caminhos Windows inválidos em compiler_depend.make.
- **Alteração:** Makefile.switch passa -DCMAKE_DEPENDS_USE_COMPILER=OFF.
- **Backup:** .\backups\mgba-deps-off-20261210-161028
- **Validação:** reconfiguração CMake concluída; cache confirmou OFF e build.make deixou de referenciar compiler_depend.make.
- **Build:** ainda não executado após a correção permanente.
- **Próximo passo:** compilar o alvo mGBA e verificar a geração de libmgba.a.
## 2026-12-10 — mGBA: ROM padrão iniciada pelo R3

- **Objetivo:** iniciar a ROM GBA padrão diretamente pelo R3.
- **ROM padrão:** `sdmc:/switch/lost-vikings-nx/roms/default.gba`.
- **Implementação:** novo método `MGBAGameBoyAdvance::load_default()`, com comparação do nome sem distinção entre maiúsculas e minúsculas.
- **Fallback:** navegador GBA existente permanece disponível se a ROM padrão estiver ausente ou falhar ao carregar.
- **Controles preservados:** R3 fecha o emulador quando ativo; L3/SameBoy e controles existentes não foram alterados.
- **Backup:** C:\Users\dias\lost-vikings-nx\backups\mgba-default-rom-20261210-163042
- **Build:** validado em 2026-12-10, exit code 0; vikings_nogen.nro atualizado, assinatura NRO0 confirmada.

## 2026-12-10 — mGBA: instalação da ROM padrão por R3

- **Instalado:** <SD do emulador>\vikings.nro
- **Build:** build-default-rom-20261210-163806.log; exit code 0.
- **Verificação:** SHA256 da origem e destino idênticos.
- **Backup:** C:\Users\dias\lost-vikings-nx\backups\mgba-default-rom-install-20261210-164202
- **Teste no Switch:** pendente.
[2026-12-10 17:07:41] Diagnóstico de framebuffer mGBA
- Objetivo: identificar se o primeiro runFrame termina e se o core escreve pixels.
- Instrumentação: dimensões do vídeo, tamanho de color_t e do elemento do buffer; primeiro runFrame; quantidade de pixels não nulos e amostras do framebuffer.
- Arquivo alterado: src/sdl/mgba_emulator.cpp.
- Backup: C:\Users\dias\lost-vikings-nx\backups\mgba-framebuffer-trace-20261210-170741.
- Build e teste em emulador: pendentes.

## 2026-12-10 18:05:54 - mGBA: explicit core reset

- Diagnóstico: load_rom() carregava a ROM e configurava vídeo/áudio sem chamar core_->reset().
- Correção: executar core_->reset(core_) depois de configurar o buffer de vídeo e o AVStream.
- Trace adicionado: MGBA DIAG: core reset complete.
- Build e teste no emulador: pendentes.
## 2026-12-10 18:16:31 - mGBA audio diagnostics

- Instrumentacao temporaria: abertura do dispositivo SDL, taxa de amostragem, callback de audio, acumulacao, conversao e enfileiramento.
- Objetivo: identificar em qual etapa o audio GBA deixa de chegar ao dispositivo.
- Nenhuma alteracao funcional no caminho de audio.
- Build e teste emulador: pendentes.
## 2026-12-10 — pausa de emuladores e áudio SDL compartilhado

- mGBA e SameBoy deixam de abrir dispositivos SDL de áudio independentes.
- Os dois convertem suas amostras para a taxa do mixer SDL existente e enviam PCM estéreo S16 para um ring buffer SPSC consumido pelo callback principal.
- Durante uma sessão de emulador, o callback não avança OPL/AIL, SNES, SC-55 ou MT-32; apenas mistura o áudio do emulador. O relógio musical do port fica congelado sem pausar o dispositivo SDL.
- A VM aguarda enquanto `v2_ui_emulator_active` estiver ativo, inclusive na tela de título; a renderização e os frames do emulador continuam.
- R3 (mGBA) e L3 (SameBoy) só iniciam sessões quando a VM identifica a espera nativa do título (`level == 0x26` e `last_char == 0x7FFF`). Fora desse estado, os botões são consumidos sem iniciar emuladores.
- Mantidos os caminhos de encerramento existentes dos emuladores e os controles `+ / START` e `− / BACK`.
- Backup criado antes da edição. Build e teste no emulador ainda pendentes.

## 2026-12-10 - Taxa real do dispositivo no mixer compartilhado
- v2_audio_output_rate agora retorna a taxa efetivamente negociada pelo SDL em sound_init().
- mGBA e SameBoy passam a converter o audio para a taxa real do dispositivo, nao para a constante nominal de 44100 Hz.
- Backup criado antes da alteracao.
- Build e teste emulador pendentes.
## 2026-12-10 - Build audio compartilhado e instalacao
- Build Switch NOGENCODE: sucesso, exit 0.
- NRO: vikings_nogen.nro; SHA-256: 696D7BCE8B7B4EF2ADB73F0EA55AAE8B6793BB7E9C5A2453A9E265860ED0D68A.
- Instalado em: <SD do emulador>\vikings.nro.
- SHA-256 origem/destino: identicos.
- Backup: C:\Users\dias\lost-vikings-nx\backups\install-shared-audio-20261210-191641.
- Teste funcional no emulador: pendente.

## 2026-12-10 - Title trigger gate correction
- Updated native title detection to use level 0x26 throughout the title screen.
- Preserved the stricter last_char == 0x7FFF condition for the OPTIONS handshake.
- R3/L3 gameplay exclusion remains in place through the existing gameplay gate.
- Backup: C:\Users\dias\lost-vikings-nx\backups\title-trigger-gate-20261210-192337
- Build and emulador runtime validation: pending.


## 2026-12-10 - Native title trigger gate correction
- Build NOGENCODE: success (exit 0).
- NRO SHA256: 0C743088EF3D43A1A02C1ACE34CBF086F895A2C3D2166E5B4A0A0EAD0B6DE595
- Installed to: <SD do emulador>\vikings.nro
- Installed hash verified against build artifact.
- Backup: C:\Users\dias\lost-vikings-nx\backups\install-title-trigger-20261210-192631
- DATA.DAT: not modified.
- emulador runtime validation: pending.


## 2026-12-10 - PASSWORD presenter and mGBA audio correction
- Presenter OPTIONS gate now checks native title state instead of gameplay state.
- Gameplay menu cleanup now occurs only on a true gameplay-to-nongameplay transition.
- mGBA AV stream is attached after core reset.
- Zero sample-rate callbacks no longer destroy the configured shared audio stream.
- Added a five-frame PCM probe to boot_trace.txt.
- SameBoy color path intentionally unchanged pending comparison with its reference encoder.
- Backup: C:\Users\dias\lost-vikings-nx\backups\password-mgba-audio-20261210-195137
- Build and emulador runtime validation: pending.


## 2026-12-10 - SameBoy XRGB framebuffer diagnostic
- Confirmed mario.gb header CGB flag 0xC0 (CGB-only).
- Retained GB_MODEL_CGB_E, matching SameBoy frontend auto_model default.
- RGB encoder now emits the official XRGB8888 value 0x00RRGGBB.
- Added one-time first-frame framebuffer probe to boot_trace.txt.
- No change to ROM selection, emulation model, scaling or input mapping.
- Backup: C:\Users\dias\lost-vikings-nx\backups\sameboy-xrgb-diagnostic-20261210-195334
- Build and emulador validation: pending.

## 2026-12-10 - SameBoy boot trace include fix
- Included v2_boot_trace.h in sameboy_emulator.cpp to resolve the undeclared v2_boot_trace compile error.
- Preserved the XRGB8888 framebuffer diagnostic and GB_MODEL_CGB_E selection.
- No changes to ROM selection, scaling, input mapping or audio.
- Backup: C:\Users\dias\lost-vikings-nx\backups\sameboy-trace-include-20261210-195630
- Incremental build: running.

## 2026-12-10 - emulador NRO installation
- Installed vikings_nogen.nro as vikings.nro.
- Installed NRO SHA256: 6DE0594AACFE91D1487D87D0EE107698ACE87D3584FD7D26E006C27779366A25
- Previous installed NRO existed: True
- Backup directory: C:\Users\dias\lost-vikings-nx\backups\emulador-install-20261210-195733
- DATA.DAT SHA256 before: 6CFA6608A611BD0EF87C368F005350DB9314FDB918653DC29001B429226485A1
- DATA.DAT SHA256 after: 6CFA6608A611BD0EF87C368F005350DB9314FDB918653DC29001B429226485A1
- DATA.DAT unchanged: True
- Build: successful (NOGENCODE=1 switch-nogen).
- emulador runtime validation: pending.
## 2026-12-11 18:58:57 - Install current NOGENCODE candidate
- Source: vikings_nogen.nro
- Source SHA256: D412A4C5FFFA0EDB2925B9016EAD6BE64F438B86E391072D2969EA111B81936E
- Installed as: <SD do emulador>\vikings.nro
- Installed SHA256: D412A4C5FFFA0EDB2925B9016EAD6BE64F438B86E391072D2969EA111B81936E
- Previous NRO and boot_trace preserved in: C:\Users\dias\lost-vikings-nx\backups\install-current-nogen-20261211-185857
- Runtime validation: pending in emulador.

## 20261211-201716 - Native PASSWORD page draw probe
- Added temporary trace restricted to the four S_password_draw opcode addresses (0x87A4, 0x87AD, 0x87B6, 0x87BF).
- Records VM PC, object and slot; maximum 16 records.
- No password data, native script behavior, controller mappings or rendering behavior changed.
- Backup: C:\Users\dias\lost-vikings-nx\backups\password-page-draw-probe-20261211-201716
- Build and emulador validation: pending.
## 2026-12-11 20:36:43 — Install PASSWORD page draw probe
- Origem: `C:\Users\dias\lost-vikings-nx\vikings_nogen.nro`
- Destino emulador: `<SD do emulador>\vikings.nro`
- Backup anterior: `C:\Users\dias\lost-vikings-nx\backups\emulador-before-password-probe-20261211-203643\vikings.nro`
- SHA256 instalado: `85F526FA829443F051880BC07B1F522E47BF249F01D8244DEC99CC6C1C68117D`
- Resultado: cópia e validação SHA256 concluídas; teste em emulador pendente.

## 2026-12-11 20:46:58 - OPTIONS native PASSWORD handoff
- Corrected IT_NATIVE_PASSWORD activation: OPTIONS now always requests the original native PASSWORD page.
- Removed the title-mode branch that incorrectly opened the custom fullscreen OPTIONS page.
- Preserved the 0x7FFE VM bridge, native menu return path, and existing PASSWORD draw probe.
- Backup: `C:\Users\dias\lost-vikings-nx\backups\password-native-handoff-20261211-204658`
- Build and emulador validation: pending.
## 2026-12-11 — Menu nativo do título
- Objetivo: impedir que o estado ocioso do título abra automaticamente o apresentador C++ em tela cheia.
- Arquivo: src/sdl/v2_vm.cpp.
- Alteração: desativado apenas o disparo automático baseado em level 0x26 / last_char 0x7FFF.
- Preservado: handshake de retorno e ponte nativa 0x7FFE.
- Backup: C:\Users\dias\lost-vikings-nx\backups\disable-title-presenter-20261211-210230.
- Teste: patch aplicado com correspondência única; compilação e teste no emulador ainda pendentes.
- Próximo passo: integrar as opções na página PASSWORD nativa, preservando sua moldura e seu fluxo de retorno.
## 2026-12-12 - Corrige handoff de PASSWORD sem presenter automático

- Objetivo: permitir o processamento do sinal de retorno nativo mesmo sem sessão automática do presenter.
- Arquivo: src/sdl/v2_vm.cpp.
- Alteração: processar v2_ui_title_options_done mesmo quando title_options_session está desativada.
- Preservado: kNativeTitlePresenterAutoOpen=false e ponte last_char=0x7FFE.
- Backup: backups/password-handoff-gate-20261212-084647.
- Build: registrado no log desta operação.
- Teste no emulador: pendente.
## 2026-12-12 - Diagnóstico SL/SR e seleção de Vikings

- Objetivo: fazer SL/SR navegar entre os Vikings na tela de seleção e identificar eventos SDL dos Joy-Cons.
- Arquivos: src/sdl/v2_ui.cpp e src/sdl/render_v2.cpp.
- v2_ui.cpp: SL seleciona o Viking anterior; SR seleciona o próximo, somente durante character_screen.
- render_v2.cpp: registra dispositivos SDL, reconhecimento GameController e eventos PADDLE.
- Preservado: fluxo nativo PASSWORD, ponte 0x7FFE e mapeamento de gameplay existente.
- Backup: backups/joycon-viking-selection-20261212-091338.
- Build: NOGENCODE registrado no log abaixo.
- Teste no emulador: pendente.
## 2026-12-12 - Diagnóstico completo dos botões SDL

- Objetivo: identificar os códigos reais de SL/SR enviados pelo emulador.
- Arquivo: src/sdl/render_v2.cpp.
- Alteração: registrar todos os SDL_CONTROLLERBUTTONDOWN/UP com tipo SDL e nome do controle.
- Alteração adicional: registrar SDL_JOYBUTTONDOWN/UP.
- Mapeamento e gameplay: inalterados.
- Backup: backups/pad-event-full-trace-20261212-100452.
- Build: NOGENCODE registrado em C:\Users\dias\lost-vikings-nx\build-pad-event-full-trace-20261212-100452.log.
- Instalação e teste no emulador: pendentes.
## 2026-12-12 - Fallback de SL/SR para controles SDL sem tipo

- Objetivo: reconhecer SL/SR quando SDL_GAMECONTROLLER_TYPE_UNKNOWN impede identificar o lado do Joy-Con.
- Arquivos: src/sdl/v2_ui.cpp e src/sdl/v2_coop.cpp.
- Interface: PADDLE2/PADDLE3 tratados como SL; PADDLE4/PADDLE1 como SR quando side=0.
- Gameplay: os quatro PADDLE continuam gerando os bits de acao correspondentes quando o tipo nao e identificado.
- Diagnostico: adicionado VIKING_PAD_DIAG e mantido VIKING_SELECT.
- Backup: backups/joycon-unknown-type-fix-20261212-101128.
- Build NOGENCODE: C:\Users\dias\lost-vikings-nx\build-joycon-unknown-type-fix-20261212-101128.log.
- Instalacao e teste no emulador: pendentes.
## 2026-12-12 - Instalação do fallback de SL/SR

- NRO: vikings_nogen.nro.
- SHA256: 8EF4A61D3485D5D43B1B3AD3EBE16F636F609A073F20A084234B5185DB55111B.
- Destino: <SD do emulador>\vikings.nro.
- Backup do NRO anterior e do DEVELOPMENT_LOG.md: backups/emulador-joycon-unknown-fix-20261212-101237.
- Build: sucesso.
- Teste SL/SR no emulador: pendente.


## 2026-12-13 — mGBA / SameBoy title-screen hotkey cleanup

- Reserved L3 exclusively for the SameBoy toggle and R3 exclusively for the mGBA toggle. Both inputs are consumed on both press/release edges in every context; they only change emulator state while the native title screen is active and the overlay/title-options page is closed.
- Switching between emulators closes the currently active emulator first. L3/R3 are no longer forwarded as Game Boy/Game Boy Advance buttons or as title-options/menu actions.
- Removed the hidden HOME menu SameBoy easter-egg entry so it cannot provide a second launch path.
- Aligned detached Joy-Con SL/SR mapping in SameBoy with mGBA (SL=SELECT, SR=START), using the existing left/right Joy-Con paddle mappings.
- Fixed the mGBA core wrapper lifetime: GBACoreCreate() allocates the wrapper, and MGBAGameBoyAdvance::close() now frees it after core deinitialization.
- Raised CMAKE_POLICY_VERSION_MINIMUM to 3.10 for the mGBA CMake configure step to avoid the deprecated pre-3.10 policy compatibility warning on newer CMake releases.
- Validation: source-level review only. No devkitPro build or emulator run has been performed for this change yet.


## 2026-12-14 — Exclusive emulators, dual-stick inventory and native PASSWORD presentation

- Working branch: `feat/inventory-dual-stick-password-20261214`, based on the previously validated mGBA/SameBoy recovery state.
- SameBoy now searches `/roms/default.gb` case-insensitively before using the existing `mario.gb` fallback. The mGBA launch paths close SameBoy first; the SameBoy launch path closes any mGBA browser/session first, including direct ROM selection paths.
- Pro Controller overlay input is split: D-pad navigates the overlay, left stick remains gameplay movement, right stick is ignored by the overlay and by gameplay.
- Native inventory opens using the existing pause-entry initialization, but no longer spins a blocking pause loop. Its item/cursor/blink state is updated once per normal gameplay frame. Right stick generates dedicated inventory navigation edges; D-pad navigation is also routed to the inventory without feeding gameplay movement while inventory is open.
- Native PASSWORD visual chrome is enabled from the explicit title PASSWORD handoff and the VM's D2/D3 password flow. The original four-character DS input fields, password table lookup, LVX password handling and level-load writes remain unchanged. The presenter adds a compact title, format hint and invalid-code feedback; it does not replace the native input form.
- Build/runtime validation: pending. This branch has not yet been compiled or tested in emulador/Switch. Do not treat source edits as verified behavior.

- Inventory input refinement: the 0x0F00 left-stick movement directions are masked only from the inventory cursor handler; they remain active in the regular gameplay VM. Pro Controller right-stick, D-pad and keyboard arrows are forwarded as dedicated inventory navigation edges. The non-blocking inventory step no longer repeats audio or transition/replay ticks already owned by the normal frame.


## 2026-12-15 — Restauração de estado do overlay, emuladores e cursor único

- Branch de trabalho: `fix/restore-overlay-emulators-inventory-content-20261215`.
- Base/backup remoto antes das alterações: `feat/inventory-dual-stick-password-20261214`; nenhuma alteração foi feita na branch base.
- `src/sdl/v2_vm.cpp`: o serviço da UI agora atualiza os estados de tela de título e gameplay a partir do nível ativo e de `level_flags_b`; os gates de overlay e de hotkeys L3/R3 deixam de permanecer falsamente desativados.
- `src/sdl/v2_ui.cpp`: os setters de estado limpam a UI apenas em transições de estado, e não em cada frame; preservados L3=SameBoy e R3=mGBA, separados e exclusivos; START/+ e BACK/− continuam sendo os gatilhos do overlay.
- Inventário: removida a segunda atualização do HUD dentro do passo não bloqueante, que redesenhava o HUD/selector duas vezes no mesmo frame; eventos D-pad e analógico direito que alteram o cursor compartilhado são aceitos somente do controle P1.
- L2/R2: agora são consumidos como BACK/OK somente no overlay e no inventário; fora desses dois contextos não geram outra ação. No inventário, L2 é traduzido ao código de saída adequado para cada modo; R2 encaminha a ação de confirmação.
- `src/sdl/v2_coop.h/.cpp`: exposta a identificação do jogador proprietário de cada controle para filtrar o cursor compartilhado.
- Configurações: leitura e gravação de `v2_options.cfg` no Switch priorizam `sdmc:/switch/lost-vikings-nx/v2_options.cfg`, com fallback para o diretório atual; erros de gravação agora são registrados em vez de ignorados silenciosamente.
- Recursos adicionais: a ausência de `content/.compiled` continua sendo tratada na branch do Builder; a preparação automática foi implementada separadamente em `alguembarbudo/LostVikingsNXBuilder`.
- Backup local: não disponível neste ambiente remoto; branch base preservada integralmente e branch de trabalho criada antes das alterações.
- Validação: revisão estática das chamadas e dos caminhos; build devkitPro, teste de Plus/Minus, L3/R3, L2/R2, controle P2 e execução no emulador ainda pendentes. Nenhum sucesso de build ou teste de hardware foi declarado.
- Git push: não realizado.


## 2026-12-28 — CI dos dois perfis de compilação Switch

- Branch de trabalho: `ci/validate-both-switch-profiles`, criada a partir de `main` em `103ec2a`.
- O workflow anterior compilava somente `NOGENCODE=1 switch-nogen`, perfil consumido pelo Builder. O build padrão com executores gerados, documentado como comando normal do port, não tinha uma verificação equivalente no CI.
- Separados os dois builds em jobs independentes no container devkitPro: `make -f Makefile.switch switch` e `make -f Makefile.switch NOGENCODE=1 switch-nogen`.
- Cada job publica seu próprio NRO como artifact com nome distinto; isso evita confundir o binário padrão com o perfil NOGENCODE.
- Os testes HEADLESS e replays continuam fora do CI porque dependem de `DATA.DAT` e imagens estáticas geradas pelo proprietário do jogo; não foram habilitados artificialmente.
- Validação nesta etapa: revisão estática do workflow e dos alvos Makefile. Os jobs ainda precisam executar no GitHub Actions; nenhum build Switch ou teste funcional foi declarado como concluído.


## 2026-12-28 — Switch input routing source-contract regression checks

- Branch: `test/switch-input-routing-contract-20261228`, criada a partir do `main` atualizado; alterações isoladas em branch.
- Adicionado `tests/test_switch_input_contract.py`, sem SDL/devkitPro ou game data, cobrindo atribuições A/B/X/Y/BACK, SL/SR de Joy-Con por lado, START como pausa/ação no attract, navegação do overlay e identidade do jogador por instância SDL.
- O teste é explicitamente estrutural/source-contract: protege os mapeamentos documentados contra drift, mas não substitui teste funcional com controles reais ou emulador.
- Workflow unit-tests atualizado para executar o teste novo antes dos builds Switch.
- Build e runtime não executados nesta etapa; aguardar CI da PR.


## 2026-12-28 — UI mode-transition contract regression tests

- Added `tests/test_ui_state_transition_contract.py` to guard title/gameplay transition cleanup in `v2_ui.cpp`: title entry/exit resets password and inventory transient state; entering gameplay clears title/password/inventory state; leaving gameplay closes overlay, pause and inventory.
- Checks assert the transition is edge-triggered (`was_active != active`) so per-frame gameplay ticks do not repeatedly wipe open UI state.
- Added the test to the no-game-data unit-test CI job alongside Switch input routing contract checks.
- Validation scope: structural source assertions only; no SDL runtime, game-data headless replay, Switch build, or Eden test performed in this change. CI is pending.
