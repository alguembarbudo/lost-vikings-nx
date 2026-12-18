# Higiene e distribuição do repositório

**Snapshot:** `cleanup/port-repository-20261218`  
**Base da PR:** `release/public-no-emulators-20261216`

## Removido da árvore atual

Esta branch remove do snapshot de trabalho:

- `DATA.DAT`: dados comerciais do jogo; fornecidos localmente pelo usuário.
- `assets_raw_validation/`: chunks binários extraídos para validação, redundantes com os arquivos de origem e inadequados para distribuição.
- `backups/` e `backup_boot_trace_*/`: cópias históricas e rastros de diagnóstico.
- `source-files-current-*/`: snapshot duplicado de fontes antigas.
- `lost-vikings-ui-source.zip`: pacote ZIP redundante com arquivos que já têm histórico no Git.
- `vikings.nacp`: metadado gerado pelo Makefile e recriado durante a compilação.
- `ds_static.bin`, `exe_static.bin` e `assets_raw/lvs/*.lvsf`: conteúdo derivado de material comercial, removido da distribuição pública e gerado localmente pelo utilizador.
- `imgs/` e `docs2/img/`: capturas visuais do jogo, sem referências no código ou na documentação restante.

Os arquivos locais do usuário não são apagados por esta alteração remota. Antes de atualizar um checkout que dependa de `DATA.DAT`, preserve o arquivo fora da raiz Git; o Build e os testes de gameplay continuam dependendo dos dados fornecidos pelo próprio usuário.

## Mantido intencionalmente

- `assets_raw/chunk_map.json`: mapa de papéis dos chunks, metadata de engenharia sem conteúdo do jogo, usada pelas ferramentas de conteúdo.
- `docs2/`: documentação técnica e evidências de engenharia. Ela foi mantida nesta etapa para evitar quebrar referências relativas e perder material de investigação.
- `fonts/PressStart2P-Regular.ttf` e a licença OFL correspondente.

O submódulo SameBoy foi removido de `.gitmodules`: a linha pública não contém o gitlink nem compila esse emulador. O submódulo necessário `src/adlmidi` permanece.

### Conteúdo derivado: gerar localmente, não distribuir

`ds_static.bin`, `exe_static.bin`, `assets_raw/lvs/*.lvsf`, `imgs/` e `docs2/img/` foram retirados da árvore pública. São derivados de material comercial e devem ser gerados ou fornecidos localmente pelo utilizador a partir da própria cópia do jogo.

- `ds_static.bin` / `exe_static.bin`: o build de teste (`TEST=1`), que compila o oráculo m2c, despeja `seg004` e `m2c::m[0..0x29F00]` no diretório de trabalho quando os ficheiros estão ausentes ou com tamanho errado (`src/vikings.exe_seg000.cpp`). O build público `V2_ONLY` não compila esse caminho; ele apenas carrega os ficheiros em runtime.
- `assets_raw/lvs/*.lvsf`: texto DSL dos seis scripts de mundo, gerado por `tools/data/lvs_full.py` a partir do `DATA.DAT` do utilizador e dos traces de runtime do canon. O `.gitignore` já registra que não é regenerável de um byte dump.
- `imgs/` e `docs2/img/`: capturas do jogo sem referências no código; não têm função de build.

Nenhum desses ficheiros deve entrar em releases públicas. O Builder ou o utilizador deve fornecê-los localmente.

## Patches e variantes

O catálogo de patches permanece no repositório externo [lost-vikings-nx-patches](https://github.com/alguembarbudo/lost-vikings-nx-patches). O port não replica esse catálogo. A variante pública sem emuladores e a variante privada com Easter egg continuam em branches distintas.

## Limite importante: histórico Git

Esta limpeza remove arquivos da árvore atual, **não do histórico**. Commits antigos ainda podem conter `DATA.DAT`, chunks, backups e outros blobs removidos. O repositório deve permanecer privado até uma revisão dedicada de histórico com ferramenta como `git filter-repo`, revisão dos demais arquivos derivados e coordenação com todos os clones. Nenhuma reescrita de histórico ou force-push foi feita nesta branch.

## CI e validação

O workflow herdado ainda contém jobs desktop Linux/Windows e não demonstra, por si só, uma compilação para Nintendo Switch. Os runs #500–#502 da PR não falharam por código: os jobs nem chegaram a iniciar no runner. A anotação do check-run informa que pagamentos recentes da conta falharam ou que o limite de gastos do GitHub Actions precisa ser aumentado.

Validação local realizada em 18/12/2026:

- Build NOGENCODE para Switch com devkitPro concluído, gerando `vikings_nogen.nro`.
- Os cinco testes unitários executados pelo workflow passaram.
- `tools/data/gen_vm_decls.py --check` passou.

Não validado nesta etapa: build Switch padrão (não-NOGENCODE), jobs desktop do workflow e runtime no console.
