# OpenMKGold em português do Brasil

**[Jogo online](#como-jogar-online-com-um-amigo)** · [README em inglês](../README.md) · [Versão mais recente](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Guia de instalação](play.md)

> [!IMPORTANT]
> **Baixe o OpenMKGold apenas na seção “Assets” das [versões oficiais](https://github.com/CodaLilitari/OpenMKGold/releases).** Nunca desative o antivírus nem execute comandos ou scripts que alguém enviar sem você pedir. Para denunciar um comentário enganoso ao GitHub, abra o menu **…** desse comentário.
>
> [Problemas na instalação?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Conte o que aconteceu e em qual etapa. Informe seu sistema operacional, a versão do OpenMKGold, o nome do arquivo baixado e, se souber, as versões do Python e do compilador. Se o antivírus emitir um alerta, inclua o nome da detecção. Copie só a primeira linha do erro e remova os dados pessoais. Nunca envie a imagem do disco, os arquivos do jogo ou o log completo.

Use uma imagem CHD ou GDI do seu próprio disco de **Mortal Kombat Gold** para Dreamcast, edição americana **US V1.006** (Redump Rev 1, `T-9701N`). Não precisa de BIOS.

## Baixe o pacote para o seu sistema

**Primeira instalação no Windows? Escolha o ZIP completo.** Ele já traz o Python e o compilador Clang do LLVM-MinGW. Você não precisa instalar nenhum dos dois à parte. O ZIP menor também inclui o Python e é indicado para quem já tem o GCC do MinGW-w64 de 64 bits.

Todos os pacotes da v1.1.8 incluem o inicializador gráfico, a SDL3 e o Katana e exigem suporte a **OpenGL 3.3**. No Linux e no macOS, instale o **Python 3.10 ou mais recente**. Os arquivos **Source code** do GitHub vêm sem o inicializador.

| Download | O que instalar |
| --- | --- |
| **[Windows x64 · ZIP completo (recomendado)](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64-full.zip)** | Python e Clang incluídos |
| [Windows x64 · ZIP menor](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-windows-x64.zip) | GCC do MinGW-w64 de 64 bits, com `gcc` no `PATH` |
| [Linux x64](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-linux-x64.tar.gz) | glibc 2.35 ou mais recente (Ubuntu 22.04, por exemplo), `python3` e GCC ou Clang disponível como `cc` |
| [Mac com Apple silicon](https://github.com/CodaLilitari/OpenMKGold/releases/download/v1.1.8/openmkgold-v1.1.8-macos-arm64.tar.gz) | `python3` e Clang das Xcode Command Line Tools |

## Primeira vez

1. Extraia o pacote inteiro em uma pasta nova com permissão de escrita, fora de repositórios Git. Mantenha as pastas do pacote junto do inicializador, inclusive `sdl3`, `python` no Windows e `toolchain` no ZIP completo.
2. Abra `OpenMKGold.exe` no Windows ou execute `./OpenMKGold` no Linux ou macOS. O inicializador procura o Python automaticamente. No Windows, ele usa primeiro a versão incluída. Se ela não estiver disponível, testa `py -3` e as instalações cadastradas no Registro. Se precisar, use **Browse for Python** para escolher o arquivo `python.exe`. Atalhos `.lnk` não funcionam.
3. **Check Tools** verifica o Python e o compilador sem precisar do disco. Depois, clique em **Browse Disc Image** e selecione o arquivo `.chd` ou `.gdi`. Se usar GDI, mantenha as faixas junto do `.gdi`.
4. Ajuste a imagem e deixe **Online & Extra Fighters** ativado para acessar o menu online e os lutadores extras.
5. Clique em **Extract Assets & Complete One-Time Setup**. O programa verifica o disco, compila o jogo localmente e o abre em alguns minutos.

Se algo der errado, **Open Setup Log** abre o log local `game/setup.log`. Compartilhe só a primeira linha do erro após remover os dados pessoais.

[![Tela de configuração inicial do OpenMKGold](screenshots/setup-gui.png)](screenshots/setup-gui.png)

Depois, use o mesmo inicializador e mantenha a imagem no lugar.

## O que mudou em relação ao jogo de Dreamcast?

Ative **Online & Extra Fighters** para jogar online e ter acesso a mais lutadores. Os 20 retratos originais continuam no mesmo lugar. A quinta fileira reúne **Smoke, Goro, Noob Saibot, Sektor e Cyber Sub-Zero**. Você também pode escolher o [Human Smoke](local-robots.md#human-smoke) e usar o visual do Meat com qualquer lutador. Desative a opção para voltar ao modo clássico, com o menu, a tela de seleção e as animações originais.

## Efeitos do arcade

A versão de arcade do Mortal Kombat 4 tinha efeitos que o Gold perdeu ao chegar ao Dreamcast. Sete deles voltaram: o clarão das explosões, os órgãos, o vencedor arremessado pelo impacto, o sangue na câmera, os raios do Raiden, o vapor da The Prison e o brilho do clone de gelo do Sub-Zero. Quase tudo ainda estava no disco, sem uso.

**Eles vêm ativados** com **Online & Extra Fighters**. Para desligar, abra **Options → Arcade Effects**. [Mais detalhes, em inglês](arcade-effects.md)

> [!WARNING]
> Este vídeo contém luzes piscantes. O jogo também, enquanto os efeitos estiverem ativados.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

De cima para baixo: o arcade, o Gold sem os efeitos e o Gold com eles.

## Quais são as novidades da v1.1.8?

- **Linux** — O inicializador agora abre no Ubuntu 22.04 ou mais recente e em outros sistemas com glibc 2.35 ou mais recente. Até a v1.1.7, só abria em sistemas muito novos.
- **O jogo não muda.** Quem usa Windows ou Mac e já tem a v1.1.7 pode continuar com ela. As duas versões jogam juntas online.

### Novidades da v1.1.7

- **[Efeitos do arcade](#efeitos-do-arcade)** — Sete deles voltaram e já vêm ativados. Para ver uma explosão em uma luta de dois jogadores, os dois apertam **Block** cinco vezes na tela de versus (Kombat Kode `050-050`). Depois, é só vencer um round.
- **Como desligar** — Abra **Options → Arcade Effects** e use as setas para a esquerda ou para a direita. Faça isso se luzes piscantes puderem fazer mal a você ou a quem estiver assistindo.
- **Online** — P1 liga ou desliga os efeitos para os dois depois da conexão. Se um de vocês ainda estiver na v1.1.6, dá para jogar do mesmo jeito, mas sem os efeitos.

### Novidades da v1.1.6

- **No modo online**, os 25 retratos já estão disponíveis. Cada jogador pode escolher o traje roxo do Smoke ou a forma humana dele.
- **[Arenas](arenas.md)** — Escolha onde lutar nos duelos locais, nas partidas online e no modo **Practice**. O jogo verifica se os dois jogadores têm **The Skull** antes de liberar a arena online.
- **[Golpes especiais](local-robots.md#special-moves)** — As duas versões do Smoke podem ficar invisíveis. O Cyber Sub-Zero lança uma bomba congelante. Ele e o Smoke ciborgue ganham um gancho com teletransporte. Os quatro ciborgues compartilham o arremesso aéreo do Cyrax. Aperte baixo, depois frente + defesa e use o soco baixo ao alcançar o adversário no ar.
- **[Animações](local-robots.md#chest-launchers)** — A armadura do peito do Smoke se abre para disparar um arpão de três pontas. O Human Smoke lança a arma com a mão. A armadura do Cyber Sub-Zero, do Cyrax e do Sektor também se abre, inclusive nos golpes finais com a chuva de bombas do Cyrax e o compactador do Sektor.

## Como jogar online com um amigo

**Usem a v1.1.8 ou a v1.1.7 nos dois computadores** e deixem **Rollback** em `8`. No menu principal, escolham **Online**, logo abaixo de **Tournament**. Usem as setas para cima e para baixo para navegar, as setas laterais para mudar os valores e **Enter** para confirmar. **Delete** limpa o campo selecionado.

### Conexão direta

1. **Quem cria a partida (P1)** compartilha o endereço em particular. Na mesma rede, usem o IPv4 local de P1. No Windows, o comando `ipconfig` mostra esse endereço no adaptador ativo. Pela internet, usem o IPv4 público de P1. Se não for possível acessar a porta UDP `7845` de P1, tentem um servidor compartilhado.
2. **P1** abre **Create Lobby**, escolhe **Direct** em **Connection** e define **Port** como `7845`, **Input Delay** como `2` e **Rollback** como `8`. Depois, seleciona **Host Match** e aguarda.
3. **P2** abre **Direct Join** e escolhe **Direct** em **Connection**. Em **Host**, apaga o texto e digita o IPv4 de P1 seguido de `:7845`, por exemplo `192.168.1.23:7845`. Define **Rollback** como `8` e escolhe **Join Match**.

| P1 cria a partida | P2 entra |
| --- | --- |
| ![Partida na porta 7845](screenshots/enhanced/host.png) | ![Exemplo de endereço local](screenshots/enhanced/join.png) |

**O jogo reinicia quando vocês se conectam.** Se quiserem mudar a exibição de sangue, façam isso depois da conexão e antes de entrar em **Arcade**. Com os dois no menu principal, P1 abre **Options → Blood** e usa as setas para a esquerda ou para a direita para escolher **Cyborg Oil** (óleo, padrão), **Cyborg Red** (sangue vermelho) ou **Blood Disabled** (sem sangue). A escolha vale para os dois durante essa sessão.

P1 volta ao menu principal e escolhe **Arcade → 1 on 1 Kombat** com `J` ou o botão inferior do controle. Na [seleção de personagens](screenshots/enhanced/zones-select.png), **P2 aperta Start** no controle ou **Enter** no teclado. Quando os dois cursores aparecerem, cada um escolhe seu personagem.

### Buscar salas ou usar um servidor

- **Find Lobby** — Na mesma rede, P2 abre a lista antes de P1 selecionar **Host Match**. Selecione a sala e confirme com **Enter**. Se a lista ficar vazia, use **Direct Join**.
- **Relay** — Em **Server**, os dois informam o IPv4 do [servidor compartilhado](online.md#run-a-lobby-server) seguido de `:7847`. O endereço inicial `127.0.0.1` aponta para a própria máquina. P1 abre **Create Lobby** e P2 abre **Direct Join**. Ambos escolhem **Relay** em **Connection**, o mesmo **Room Code** de quatro dígitos (por exemplo `5632`) e **Rollback** em `8`. P1 seleciona **Host Match** e depois P2 escolhe **Join Match**.
- **Lobby Chat** — Todos no servidor podem ler as mensagens. Evite enviar dados pessoais.

**Para oferecer um servidor**, abra um terminal na pasta do pacote que contém `tools`. Execute `python -B tools/lobby_server.py --bind 0.0.0.0 --port 7847` (use `python3` no Linux ou macOS). Se o Windows não reconhecer `python`, substitua essa palavra pelo caminho do `python.exe` incluído no pacote. Deixe o servidor em execução. Os dois jogadores precisam ter acesso à porta UDP `7847` e informar em **Server** o IPv4 real do servidor seguido de `:7847`.

## Escolha de cenário

Em **Arcade → 1 on 1 Kombat**, quando os dois cursores aparecerem, qualquer um dos jogadores pode segurar **Start** e tocar em **Esquerda** ou **Direita**. A partir de **Auto**, toque uma vez para a esquerda para escolher **The Ladder**. Para a direita, um toque seleciona **Wind World**, dois ativam a chuva vermelha e três tiram a chuva. Solte **Start** antes de confirmar o lutador. Em **Practice**, use as setas em **Kombat Zone** sem segurar **Start**.

Para jogar online em [The Skull](arenas.md#import-the-skull-from-mk4-pc), cada jogador precisa importar a arena da sua própria cópia de MK4 para PC e reiniciar o jogo. Se aparecer **Skull Ready**, segure **Start** e toque duas vezes para a esquerda a partir de **Auto**. Com **Skull Off**, as demais arenas continuam disponíveis.

## Como escolher o Human Smoke e o Meat

Para jogar com o **Human Smoke**, selecione **Hidden**, solte o botão e toque em Cima, Direita, Direita. No retrato do Smoke, pressione **Block + Run** ao mesmo tempo (`Q + E`).

Com **Online & Extra Fighters** ativado, você pode escolher o **Meat** em qualquer um dos 25 retratos, online e offline, sem vencer 20 lutas no modo **Group**.

1. Coloque o cursor sobre o retrato do lutador que quiser usar.
2. Segure **Start** e dê um toque em **Low Punch** (`Enter` + `J` no teclado ou **Start/Menu** + o botão inferior do controle). Solte os dois e espere o retrato terminar de girar.
3. Repita até aparecer o **Meat**, depois dos trajes normais. Na versão **v1.1.8**, o primeiro giro no retrato do Smoke mostra o traje roxo e o segundo mostra o Meat. Confirme com **Low Punch**. Se girar o retrato mais uma vez, você volta ao traje padrão.

**Na versão em desenvolvimento**, os dois jogadores podem girar o mesmo retrato ao mesmo tempo e escolher qualquer um dos [57 trajes originais](costumes.md#retail-fighters). O Smoke passa de cinza-escuro para roxo-escuro, prata e violeta. O Meat aparece no quarto giro. Se os dois escolherem a mesma cor, o jogador 2 recebe o outro tom de cinza ou de roxo. Se escolherem cores diferentes, cada um mantém a sua. Para jogar online, use a mesma versão de desenvolvimento nos dois computadores.

Para escolher azul-gelo, gire o retrato do Cyber Sub-Zero uma vez. Para usar as luvas e as perneiras prateadas do Human Smoke, siga o caminho de **Hidden** e gire o retrato do Smoke uma vez antes de apertar **Block + Run**.

Você mantém os golpes do lutador escolhido e o nome dele continua na tela durante a luta. No modo clássico, o desbloqueio continua pelo modo **Group**.

Com o sangue ativado, o do Meat continua vermelho, mesmo com **Cyborg Oil**.

## Controles, progresso e atualizações

Use **WASD** ou as setas para se mover, **J** ou **Espaço** para confirmar, **Q** para defender e **E** para correr. Veja os [controles completos](controls.md).

Os [dados da VMU](saves.md) ficam em `game/saves`. No modo offline, **F5** salva o estado e **F9** o restaura.

**Quer passar da v1.1.3 para o ZIP completo no Windows?** O atualizador da v1.1.3 baixa o ZIP menor. Salve a partida pelo jogo e feche-o. Baixe o ZIP completo, extraia tudo em uma pasta nova e conclua a instalação. Com o jogo fechado, copie os dados da VMU de `game/saves/` para a pasta correspondente na nova instalação. Guarde a instalação antiga com os salvamentos rápidos.

A partir da v1.1.4, o atualizador mantém a variante instalada. As verificações automáticas vêm desativadas. Para [verificar atualizações](updates.md), execute `.\OpenMKGold.exe --check-updates` no PowerShell ou `./OpenMKGold --check-updates` no Linux ou macOS. Escolha **Install and play**.
