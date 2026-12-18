# Lost Vikings NX

**Port comunitário de The Lost Vikings para Nintendo Switch.**

Lost Vikings NX adapta para o Nintendo Switch o projeto de reconstrução e port de **The Lost Vikings**, jogo originalmente lançado em 1993 pela Silicon & Synapse e publicado pela Interplay. O trabalho parte do projeto de referência [akaWolf/LostVikings](https://github.com/akaWolf/LostVikings), que reconstrói o jogo a partir do executável original de DOS e desenvolve uma implementação moderna do motor.

Este repositório concentra as adaptações específicas do port, a integração com o ambiente do Nintendo Switch e os recursos mantidos por este projeto.

> **Este projeto não inclui o jogo original nem seus arquivos de dados.** É necessário possuir uma cópia legítima do jogo e fornecer os arquivos protegidos separadamente. Nenhum ROM, imagem de jogo, arquivo de dados proprietário ou BIOS é distribuído aqui.

---

## O projeto

O objetivo do Lost Vikings NX é oferecer uma versão nativa do port para Nintendo Switch, preservando a lógica e a apresentação do jogo enquanto adapta entrada, vídeo, áudio, interface e compilação à plataforma.

O código combina o trabalho de reconstrução do projeto de referência com módulos e adaptações mantidos neste repositório. O motor moderno (v2) é a base do build de jogo; os fontes gerados pela tradução m2c são usados nos modos de verificação compatíveis, não no perfil NOGENCODE destinado ao Builder.

### Recursos presentes nesta base

- Execução nativa no Nintendo Switch, gerando um aplicativo homebrew no formato NRO.
- Motor v2 e renderização SDL.
- Interface de opções e overlay acessível durante o jogo.
- Configurações de vídeo, áudio, idioma e acessibilidade disponíveis no port.
- Suporte a cooperativo local.
- Suporte aos recursos de conteúdo de console quando os dados necessários são preparados pelo processo de conteúdo.
- Perfil público de compilação sem os emuladores SameBoy e mGBA e sem o Easter egg privado.

A lista descreve recursos existentes no código desta linha de desenvolvimento; não significa que todas as funcionalidades tenham o mesmo nível de acabamento em todas as situações ou versões.

---

## Requisitos de desenvolvimento

A compilação para Nintendo Switch requer um ambiente devkitPro configurado para Switch, incluindo:

- devkitA64 (compilador AArch64).
- libnx e as ferramentas de build do Switch.
- SDL2 para Switch, instalada nas portlibs.
- GNU Make e ferramentas Unix disponíveis no ambiente MSYS2 do devkitPro.
- `pkg-config`, com os arquivos de configuração do SDL2 para Switch acessíveis.

As ferramentas precisam estar corretamente configuradas no ambiente, especialmente a variável `DEVKITPRO`.

Este repositório não redistribui o SDK, toolchain ou bibliotecas do devkitPro. Consulte a documentação oficial do [devkitPro](https://devkitpro.org/) para instalar e configurar o ambiente.

---

## Compilação para Nintendo Switch

Abra o terminal MSYS2 fornecido pelo devkitPro, entre na raiz do repositório e inicialize o submódulo necessário:

```bash
git submodule update --init src/adlmidi
```

### Build padrão

```bash
make -j4 -f Makefile.switch switch
```

Saída esperada:

```text
vikings.nro
```

### Build NOGENCODE

O perfil NOGENCODE não compila os executores de scripts gerados individualmente e é o perfil utilizado pelo Lost Vikings NX Builder:

```bash
make -j4 -f Makefile.switch NOGENCODE=1 switch-nogen
```

Saída esperada:

```text
vikings_nogen.nro
```

O Makefile define a variante pública por padrão. Ela não inclui SameBoy, mGBA, navegador de ROMs ou o Easter egg privado. Não tente habilitar a variante privada nesta linha pública.

Para evitar a reutilização de objetos de uma compilação anterior ao alternar configurações, execute:

```bash
make -f Makefile.switch clean
```

Depois, execute novamente o comando do perfil desejado.

---

## Dados do jogo e conteúdo adicional

Os arquivos de dados do jogo original são protegidos por direitos autorais e não são armazenados neste repositório. O usuário precisa fornecer sua própria cópia legítima.

O código-fonte, os arquivos de dados originais e os conteúdos convertidos são coisas distintas:

- **Código-fonte:** lógica, motor, interface e integração com o Switch, mantidos neste repositório.
- **Dados originais:** arquivos pertencentes ao jogo comercial, fornecidos pelo próprio usuário.
- **Conteúdo adicional:** dados derivados de imagens de console e outros recursos que exigem os arquivos de origem correspondentes.

Não envie para este repositório `DATA.DAT`, ROMs, BIOS, saves pessoais ou pacotes derivados que contenham material protegido. O processo de build e distribuição deve trabalhar com os arquivos fornecidos localmente pelo usuário.

Os ficheiros derivados `ds_static.bin`, `exe_static.bin` e `assets_raw/lvs/*.lvsf` também não são distribuídos. Devem ser gerados localmente a partir da tua própria cópia do jogo: os dois binários estáticos pelo build de teste (`TEST=1`), que compila o oráculo m2c, e os scripts de nível por `tools/data/lvs_full.py` com os traces de runtime. Sem os binários estáticos o jogo não arranca; sem os `.lvsf` não é possível reconstruir o pacote de conteúdo. Ver `docs/REPOSITORY-CLEANUP.md`.

---

## Relação com o Lost Vikings NX Builder

O [Lost Vikings NX Builder](https://github.com/alguembarbudo/LostVikingsNXBuilder) é um projeto separado, responsável por preparar a origem, verificar sua integridade, aplicar patches opcionais, executar a compilação e validar/empacotar o NRO.

As responsabilidades são separadas:

| Lost Vikings NX (PORT) | Lost Vikings NX Builder |
| --- | --- |
| Código e lógica do jogo | Preparação da origem |
| Motor, renderização e áudio | Manifesto e integridade dos arquivos |
| Interface e controles | Importação e combinação de patches |
| Integração com Nintendo Switch | Execução automatizada do build |
| Makefiles e perfis de compilação | Validação do NRO e empacotamento |

O PORT deve continuar compilável diretamente pelo devkitPro, sem depender da interface do Builder. O Builder consome uma versão identificada do PORT e aplica alterações em uma cópia de trabalho isolada; ele não deve transformar a cópia original do desenvolvedor.

---

## Catálogo de patches opcionais

As extensões opcionais — incluindo o menu Rust, melhorias de multiplayer e outros complementos — são mantidas separadamente no [Lost Vikings NX Patches](https://github.com/alguembarbudo/lost-vikings-nx-patches). Este repositório contém a base do port; não duplica o catálogo nem incorpora automaticamente essas extensões. Use o Builder para consultar, validar e aplicar patches compatíveis à cópia de trabalho.

---

## Organização do repositório

Os principais componentes estão organizados por responsabilidade:

- `src/` — código do jogo e fontes relacionados à reconstrução.
- `src/sdl/` — camada SDL, motor v2, interface, áudio e integração de plataforma.
- `tools/` — ferramentas de extração, conversão e preparação de conteúdo.
- `tests/` — verificações automatizadas e testes de regressão.
- `docs/` — documentação técnica e orientações específicas.
- `Makefile` — compilação geral e alvos de desenvolvimento.
- `Makefile.switch` — configuração e alvos de compilação para Nintendo Switch.

Consulte também [Variantes de compilação](docs/BUILD-VARIANTS.md) e [EDITOR.md](EDITOR.md) para informações específicas sobre os perfis e as ferramentas de conteúdo.

---

## Testes e validação

Uma compilação concluída confirma que o código foi compilado e vinculado; ela não substitui testes de execução no console ou emulador compatível.

Ao validar uma alteração, diferencie:

1. **Compilação:** o comando terminou sem erros e produziu o NRO esperado.
2. **Validação do artefato:** o NRO tem estrutura e metadados válidos.
3. **Teste funcional:** o jogo inicia e o recurso alterado funciona no ambiente de execução.
4. **Regressão:** recursos que não deveriam mudar continuam funcionando.

Alterações no motor, menus, entrada, áudio, salvamento ou carregamento devem incluir verificações adequadas à área afetada. Resultados de compilação não devem ser apresentados como testes funcionais.

---

## Créditos e origem

Este port se apoia no trabalho de reconstrução de [akaWolf/LostVikings](https://github.com/akaWolf/LostVikings) e nas ferramentas e bibliotecas de terceiros utilizadas pelo projeto. Agradecimentos aos autores originais, à comunidade de preservação e aos colaboradores que tornam possível estudar e adaptar este jogo.

**The Lost Vikings** é uma obra de seus respectivos titulares. Lost Vikings NX é um projeto comunitário e não é um produto oficial, nem é afiliado ou endossado pela Blizzard Entertainment ou pela Interplay.

---

## Licença

O código original do port está licenciado sob **GPL-3.0** (ver [LICENSE](LICENSE)). O ficheiro [NOTICE](NOTICE) detalha o âmbito da licença e as licenças de terceiros.

Essa licença **não cobre** o material derivado de The Lost Vikings (1992): o executável descompilado, os assets extraídos e DATA.DAT continuam propriedade da Blizzard Entertainment e não são relicenciados por este projeto.

Componentes de terceiros mantêm as licenças dos seus autores: xBRZ (GPL-3.0), Nuked-SC55 (GPL-2.0), MT32Emu (GPL-2.0/LGPL-2.1), HQX e SNES_SPC (LGPL-2.1), libADLMIDI (LGPL-3.0) e Press Start 2P (OFL-1.1).

---

## Estado do projeto

Lost Vikings NX está em desenvolvimento. Recursos, compatibilidade e instruções podem mudar conforme o motor e a integração com o Nintendo Switch evoluem. Consulte o histórico do repositório e os documentos técnicos para acompanhar mudanças específicas.
