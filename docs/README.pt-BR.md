# OpenMKGold em português do Brasil

**[Jogo online](#como-jogar-online-com-um-amigo)** · [README em inglês](../README.md) · [Versão mais recente](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Guia de instalação](play.md)

> [!IMPORTANT]
> **Baixe o OpenMKGold apenas na seção “Assets” das [versões oficiais](https://github.com/CodaLilitari/OpenMKGold/releases).** Nunca desative o antivírus nem execute comandos ou scripts que alguém enviar sem você pedir. Para denunciar um comentário enganoso ao GitHub, abra o menu **…** desse comentário.
>
> [Problemas na instalação?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Conte o que aconteceu e em qual etapa. Informe seu sistema operacional, a versão do OpenMKGold, o nome do arquivo baixado e, se souber, as versões do Python e do compilador. Se o antivírus emitir um alerta, inclua o nome da detecção. Copie só a primeira linha do erro e remova os dados pessoais. Nunca envie a imagem do disco, os arquivos do jogo ou o log completo.

Use uma imagem CHD ou GDI do seu próprio disco de **Mortal Kombat Gold** para Dreamcast, edição americana **US V1.006** (Redump Rev 1, `T-9701N`). Não precisa de BIOS.

## Baixe o pacote para o seu sistema

**Primeira instalação no Windows? Escolha o ZIP completo.** Ele já traz o Python e o compilador Clang do LLVM-MinGW. Você não precisa instalar nenhum dos dois à parte. O ZIP menor também inclui o Python e é indicado para quem já tem o GCC do MinGW-w64 de 64 bits.

Todos os pacotes da v1.1.5 incluem o inicializador gráfico, a SDL3 e o Katana e exigem suporte a **OpenGL 3.3**. No Linux e no macOS, instale o **Python 3.10 ou mais recente**. Os arquivos **Source code** do GitHub vêm sem o inicializador.

| Download | O que instalar |
| --- | --- |
| **[Windows x64 · ZIP completo (recomendado)](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-windows-x64-full.zip)** | Python e Clang incluídos |
| [Windows x64 · ZIP menor](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-windows-x64.zip) | GCC do MinGW-w64 de 64 bits, com `gcc` no `PATH` |
| [Linux x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-linux-x64.tar.gz) | `python3` e GCC ou Clang disponível como `cc` |
| [Mac com Apple silicon](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.5/openmkgold-v1.1.5-macos-arm64.tar.gz) | `python3` e Clang das Xcode Command Line Tools |

## Primeira vez

1. Extraia o pacote inteiro em uma pasta nova com permissão de escrita, fora de repositórios Git. Mantenha as pastas do pacote junto do inicializador, inclusive `sdl3` e, no Windows, `python`.
2. Abra `OpenMKGold.exe` no Windows ou execute `./OpenMKGold` no Linux ou macOS. O inicializador procura o Python automaticamente. No Windows, ele usa primeiro a versão incluída. Se ela não estiver disponível, testa `py -3` e as instalações cadastradas no Registro. Se precisar, use **Browse for Python** para escolher o arquivo `python.exe`. Atalhos `.lnk` não funcionam.
3. **Check Tools** verifica o Python e o compilador sem precisar do disco. Depois, clique em **Browse Disc Image** e selecione o arquivo `.chd` ou `.gdi`. Se usar GDI, mantenha as faixas junto do `.gdi`.
4. Ajuste a imagem e deixe **Online & Extra Fighters** ativado para acessar o menu online e os lutadores extras do modo offline.
5. Clique em **Extract Assets & Complete One-Time Setup**. O programa verifica o disco, compila o jogo localmente e o abre em alguns minutos.

Se algo der errado, **Open Setup Log** abre o log local `game/setup.log`. Compartilhe só a primeira linha do erro após remover os dados pessoais.

[![Tela de configuração inicial do OpenMKGold](screenshots/setup-gui.png)](screenshots/setup-gui.png)

Depois, use o mesmo inicializador e mantenha a imagem no lugar.

## Como jogar online com um amigo

**Usem a v1.1.5 nos dois computadores** e deixem **Rollback** em `8`. No menu principal, escolham **Online**, logo abaixo de **Tournament**. Usem as setas para cima e para baixo para navegar, as setas laterais para mudar os valores e **Enter** para confirmar. **Delete** limpa o campo selecionado.

### Conexão direta

1. **Quem cria a partida (P1)** compartilha o endereço em particular. Na mesma rede, usem o IPv4 local de P1. No Windows, o comando `ipconfig` mostra esse endereço no adaptador ativo. Pela internet, usem o IPv4 público de P1. Se não for possível acessar a porta UDP `7845` de P1, tentem um servidor compartilhado.
2. **P1** abre **Create Lobby**, escolhe **Direct** em **Connection** e define **Port** como `7845`, **Input Delay** como `2` e **Rollback** como `8`. Depois, seleciona **Host Match** e aguarda.
3. **P2** abre **Direct Join** e escolhe **Direct** em **Connection**. Em **Host**, apaga o texto e digita o IPv4 de P1 seguido de `:7845`, por exemplo `192.168.1.23:7845`. Define **Rollback** como `8` e escolhe **Join Match**.

| P1 cria a partida | P2 entra |
| --- | --- |
| ![Partida na porta 7845](screenshots/enhanced/host.png) | ![Exemplo de endereço local](screenshots/enhanced/join.png) |

**O jogo reinicia quando vocês se conectam.** Se quiserem mudar a exibição de sangue, façam isso depois da conexão e antes de entrar em **Arcade**. Com os dois no menu principal, P1 abre **Options → Blood** e usa as setas para a esquerda ou para a direita para escolher **Cyborg Oil** (óleo, padrão), **Cyborg Red** (sangue vermelho) ou **Blood Disabled** (sem sangue). A escolha vale para os dois durante essa sessão.

P1 volta ao menu principal e escolhe **Arcade → 1 on 1 Kombat** com `J` ou o botão inferior do controle. Na [seleção de personagens](screenshots/enhanced/online-select.png), **P2 aperta Start** no controle ou **Enter** no teclado. Quando os dois cursores aparecerem, cada um escolhe seu personagem.

### Buscar salas ou usar um servidor

- **Find Lobby** — Na mesma rede, P2 abre a lista antes de P1 selecionar **Host Match**. Selecione a sala e confirme com **Enter**. Se a lista ficar vazia, use **Direct Join**.
- **Relay** — Em **Server**, os dois informam o IPv4 do [servidor compartilhado](online.md#run-a-lobby-server) seguido de `:7847`. O endereço inicial `127.0.0.1` aponta para a própria máquina. P1 abre **Create Lobby** e P2 abre **Direct Join**. Ambos escolhem **Relay** em **Connection**, o mesmo **Room Code** de quatro dígitos (por exemplo `5632`) e **Rollback** em `8`. P1 seleciona **Host Match** e depois P2 escolhe **Join Match**.
- **Lobby Chat** — Todos no servidor podem ler as mensagens. Evite enviar dados pessoais.

**Para oferecer um servidor**, abra um terminal na pasta do pacote que contém `tools`. Execute `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (use `python3` no Linux ou macOS). Se o Windows não reconhecer `python`, substitua essa palavra pelo caminho do `python.exe` incluído no pacote. Deixe o servidor em execução. Os dois jogadores precisam ter acesso à porta UDP `7847` e informar em **Server** o IPv4 real do servidor seguido de `:7847`.

## Como escolher o Meat online e offline

Com **Online & Extra Fighters** ativado, você pode usar o visual do **Meat** com qualquer lutador disponível sem vencer 20 lutas no modo **Group**. Online, o atalho funciona com os 23 lutadores. Os robôs extras continuam exclusivos do modo offline.

1. Coloque o cursor sobre o retrato do lutador que quiser usar.
2. Segure **Start** e dê um toque em **Low Punch** (`Enter` + `J` no teclado ou **Start/Menu** + o botão inferior do controle). Solte os dois e espere o retrato terminar de girar.
3. Repita até aparecer o **Meat**, depois dos trajes normais. Confirme com **Low Punch**. Se girar o retrato mais uma vez, você volta ao traje padrão.

Você mantém os golpes do lutador escolhido e o nome dele continua na tela durante a luta. No modo clássico, o desbloqueio continua pelo modo **Group**.

Com o sangue ativado, o do Meat continua vermelho, mesmo com **Cyborg Oil**.

## Controles, progresso e atualizações

Use **WASD** ou as setas para se mover, **J** ou **Espaço** para confirmar, **Q** para defender e **E** para correr. Veja os [controles completos](controls.md).

Os [dados da VMU](saves.md) ficam em `game/saves`. No modo offline, **F5** salva o estado e **F9** o restaura.

**Quer passar da v1.1.3 para o ZIP completo no Windows?** O atualizador da v1.1.3 baixa o ZIP menor. Salve a partida pelo jogo e feche-o. Baixe o ZIP completo, extraia tudo em uma pasta nova e conclua a instalação. Com o jogo fechado, copie os dados da VMU de `game/saves/` para a pasta correspondente na nova instalação. Guarde a instalação antiga com os salvamentos rápidos.

A partir da v1.1.4, o atualizador mantém a variante instalada. As verificações automáticas vêm desativadas. Para [verificar atualizações](updates.md), execute `.\OpenMKGold.exe --check-updates` no PowerShell ou `./OpenMKGold --check-updates` no Linux ou macOS. Escolha **Install and play**.
