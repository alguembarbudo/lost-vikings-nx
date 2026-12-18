# Variantes de compilação — Lost Vikings NX

As duas variantes partem da mesma base de gameplay e mantêm o menu overlay normal, OPTIONS, inventário e cooperativo local. O build público apenas exclui os emuladores e o caminho de acesso ao Easter egg.

## Variante pública

Build sem SameBoy, sem mGBA, sem navegador de ROMs e sem o Easter egg de Mario GB. O overlay normal continua disponível. Esta branch define `PUBLIC_BUILD ?= 1` por padrão e recusa `PUBLIC_BUILD=0`; para a edição privada, use a branch separada do amigo.

Build normal:

    make -j4 -f Makefile.switch PUBLIC_BUILD=1 switch

Perfil NOGENCODE usado pelo Builder:

    make -j4 -f Makefile.switch PUBLIC_BUILD=1 NOGENCODE=1 switch-nogen

A flag PUBLIC_BUILD=1 define LOST_VIKINGS_PUBLIC_BUILD, não habilita SAMEBOY_SWITCH_ENABLED nem MGBA_SWITCH_ENABLED, não compila os fontes dos emuladores e não adiciona o core mGBA ao link. Também usa um diretório de objetos com sufixo -public para impedir reutilização de objetos da variante privada.

## Variante privada — amigo

Build padrão, sem PUBLIC_BUILD=1. Mantém SameBoy, mGBA, hotkeys L3/R3 e o Easter egg de Mario GB:

    make -j4 -f Makefile.switch switch

Perfil NOGENCODE:

    make -j4 -f Makefile.switch NOGENCODE=1 switch-nogen

Esta variante permanece apenas para compartilhamento privado autorizado. Não publicar o snapshot do port, ROMs, saves ou outros dados do jogo no repositório público do Builder.

## Separação e validação

- O diretório de objetos da variante pública é diferente do privado.
- A versão pública continua compilando os módulos normais de UI; somente o código específico dos emuladores é excluído pelo pré-processador.
- A variante privada é mantida exclusivamente na branch `release/friend-easter-egg-20261216`; ela não deve ser mesclada à linha pública.
- O resultado de cada variante precisa ser validado separadamente no Nintendo Switch. O teste funcional no console ou no emulador deve ser registrado à parte da compilação do NRO.
- A branch pública documentada aqui recusa explicitamente `PUBLIC_BUILD=0`; para compilar a variante privada, primeiro use a branch privada indicada acima.