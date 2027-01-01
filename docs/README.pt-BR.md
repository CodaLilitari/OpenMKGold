# OpenMKGold em português do Brasil · [v1.4.1](https://github.com/CodaLilitari/OpenMKGold/releases/tag/v1.4.1)

**[Jogo online](#como-jogar-online-com-um-amigo)** · [README em inglês](../README.md) · [Versão mais recente](https://github.com/CodaLilitari/OpenMKGold/releases/latest) · [Guia de instalação](play.md)

> [!IMPORTANT]
> **Baixe o OpenMKGold apenas na seção “Assets” das [versões oficiais](https://github.com/CodaLilitari/OpenMKGold/releases).** Nunca desative o antivírus nem execute comandos ou scripts que alguém enviar sem você pedir. Para denunciar um comentário enganoso ao GitHub, abra o menu **…** desse comentário.
>
> [Problemas na instalação?](https://github.com/CodaLilitari/OpenMKGold/issues/new?template=bug-report.yml) Conte o que aconteceu e em qual etapa. Informe seu sistema operacional, a versão do OpenMKGold, o nome do arquivo baixado. Se o antivírus emitir um alerta, inclua o nome da detecção. Copie só a primeira linha do erro e remova os dados pessoais. Nunca envie a imagem do disco, os arquivos do jogo ou o log completo.

Cada download oferece duas versões de **Mortal Kombat Gold**. O **porte nativo em C** executa diretamente o código do OpenMKGold e usa o disco apenas para ler os dados. A outra versão, **Recomp**, é criada no seu computador por recompilação estática do programa do Dreamcast. As duas permitem escolher entre as regras originais e o modo Enhanced.

Use sua própria imagem CHD ou GDI da edição americana **US V1.006** (Rev 1, `T-9701N`). A versão nativa já vem pronta para jogar, sem precisar instalar Python, compilador ou BIOS.

## Baixe o pacote para o seu sistema

Na seção **Assets** da [versão mais recente](https://github.com/CodaLilitari/OpenMKGold/releases/latest), escolha `windows-x64.zip`, `linux-x64.tar.gz` ou `macos-arm64.tar.gz` para Mac com chip Apple. Os quatro pacotes são de 64 bits. O ZIP menor basta para os modos nativos. Escolha **Windows Full** para também compilar os modos Recomp sem instalar outras ferramentas.

## Primeira vez

1. Extraia o arquivo inteiro em uma pasta nova com permissão de gravação. Abra **OpenMKGold.exe** no Windows ou **OpenMKGold** no Linux e no macOS.
2. Na tela **One-Time Disc Setup**, clique em **Browse Disc Image** ou arraste o arquivo `.chd` ou `.gdi` para a janela. Mantenha as faixas do GDI juntas. **Verify Disc** confere o disco sem mudar suas preferências.
3. Ajuste as opções de vídeo e selecione **Play Native Enhanced Port** para salvar e jogar com as melhorias. **Play Native Classic Port** mantém os menus e lutadores originais. Os dois modos funcionam sem compilador.
4. Mantenha a imagem no mesmo lugar. **OpenMKGold** inicia direto no último modo escolhido. Para trocar de modo, abra **OpenMKGold-Setup**. Em caso de erro, clique em **Setup Log**.

**Pacotes HD opcionais.** Selecione o disco e escolha **Build HD Packs → Build Art and Sound**. Reserve 350 MB. O programa verifica o disco e cria 52 folhas de texturas em 4×, 113 em 2× e 812 gravações a 48 kHz. Não precisa de internet nem de compilador. Ajuste **Picture → HD Pack** e **HD Sound → Disc Pack** separadamente. Clique em **Play** para salvar. **Refined** melhora os vídeos durante a reprodução sem criar cópias. [Guia ilustrado](hd-packs.md)

**Vídeos em HD opcionais.** Em **Build HD Packs → HD Cinematics**, escolha **Portable** e **Preview Intro**. Segure a barra de espaço ou o botão inferior do controle para ver o original. Se precisar do FFmpeg, **Get FFmpeg** pede autorização para baixar a ferramenta. Reserve 2 GB para **Build All 46**. Para voltar aos vídeos originais, selecione **Playback → Disc**. Clique em **Play** para salvar. [Guia de vídeos em inglês](cinematics.md)

![Tela HD Cinematics com a opção Portable](screenshots/setup-movies.png)

Em **OpenMKGold-Setup**, **Picture → Refined** suaviza as bordas do texto e dos efeitos. **HD Sound → On (48 kHz)** melhora a reamostragem de vozes e efeitos e reproduz a mixagem estéreo a 48 kHz. As duas opções funcionam nos quatro modos sem downloads. Escolha **Original** e **Off** para voltar aos padrões. Use um dos botões **Play** para salvar. Se tiver um [pacote de áudio local](sound.md#local-sound-packs), escolha **Local Pack** para usá-lo ou **Filter Only** para ouvir apenas o filtro.

**Play Enhanced Recomp** inclui as melhorias. **Play Original Recomp** mantém as regras originais. Cada modo Recomp é compilado no computador a partir do seu disco na primeira vez que você o escolhe. No Windows, use o pacote Full ou o GCC do MinGW-w64 para x64. No Linux e no macOS, você precisa do Python 3.10 ou mais recente e de um compilador C. Os modos compartilham os saves de VMU. Carregue um estado rápido com a mesma versão e o mesmo modo em que foi salvo.

![Configuração inicial do jogo nativo](screenshots/setup-gui.png)

Se aparecer **Check Tools**, você está usando uma [versão anterior](https://github.com/CodaLilitari/OpenMKGold/blob/v1.1.8/docs/README.pt-BR.md) que ainda compila o jogo no computador.

## O que mudou em relação ao jogo de Dreamcast?

[Compare os modos Classic e Enhanced em seis pares de capturas de tela](screenshots/comparison/README.md). O modo Classic aparece à esquerda e o Enhanced à direita. Usamos o mesmo disco e as mesmas configurações de vídeo.

Escolha **Play Native Enhanced Port** ou **Play Enhanced Recomp** para jogar online e ter acesso a mais lutadores. Os 20 retratos originais continuam no mesmo lugar. A quinta fileira reúne **Smoke, Goro, Noob Saibot, Sektor e Cyber Sub-Zero**. Você também pode escolher o [Human Smoke](local-robots.md#human-smoke) e usar o visual do Meat com qualquer lutador. Desative a opção para voltar ao modo clássico, com o menu, a tela de seleção e as animações originais.

## Efeitos do arcade

A versão de arcade do Mortal Kombat 4 tinha efeitos que o Gold perdeu ao chegar ao Dreamcast. Sete deles voltaram: o clarão das explosões, os órgãos, o vencedor arremessado pelo impacto, o sangue na câmera, os raios do Raiden, o vapor da The Prison e o brilho do clone de gelo do Sub-Zero. Quase tudo ainda estava no disco, sem uso.

**Eles vêm ativados** nos dois modos com melhorias. Para desligar, abra **Options → Arcade Effects**. [Mais detalhes, em inglês](arcade-effects.md)

> [!WARNING]
> Este vídeo contém luzes piscantes. O jogo também, enquanto os efeitos estiverem ativados.

https://github.com/user-attachments/assets/9621a128-35a0-4ddc-ba06-ee6400353bcc

De cima para baixo: o arcade, o Gold sem os efeitos e o Gold com eles.

## Quais são as novidades da v1.4.1?

**Em [Drowned Line](arenas.md#from-drowned-line-to-cinder-row), o teto desaba com um estrondo.** A música da estação vai sumindo assim que o gancho acerta o adversário. Dá para ouvir o impacto no teto e os escombros caindo no telhado antes do lutador. A música de Cinder Row começa a tocar e seu personagem salta pelo alçapão. Os efeitos vêm do seu disco de Gold e funcionam nos dois modos Enhanced, com som original ou HD.

**Para jogar online**, os dois jogadores precisam da v1.4.1 e do mesmo modo Enhanced. Cada um pode escolher suas configurações de imagem e som.

### Também nesta versão, as novidades da v1.4.0

- **[Duas arenas interligadas](arenas.md#from-drowned-line-to-cinder-row).** Escolha Drowned Line em Versus ou Practice. Chegue perto do adversário e aperte Baixo + High Punch. Se o gancho acertar sem nocautear o oponente, ele atravessa o teto e a luta continua no telhado de Cinder Row.
- **[30 trajes novos](prototype-costumes.md#flip-counts).** Basta ter o disco de Gold. Segure Start, toque em Low Punch e solte os dois botões. Repita uma vez para escolher Cyrax verde-limão ou Kitana sem máscara. Confirme só com Low Punch.
- **Óleo dos ciborgues.** Com Cyborg Oil, a mancha no chão após a queda também fica preta. O sangue dos humanos continua vermelho.

### Correção da v1.3.1

- **O modo 2 on 2 agora funciona** em **Play Native Enhanced Port** e **Play Native Classic Port**. Desde que esses modos surgiram (v1.2.0), o jogo parava com um erro assim que o primeiro parceiro entrava. Os dois modos Recomp nunca tiveram esse problema.

### Novidades da v1.3.0

- **[HD Cinematics](cinematics.md)** permite ampliar os 46 vídeos do seu disco para 960×720, mantendo a proporção 4:3, os 30 quadros por segundo e o áudio original. Você pode interromper o processo e usar **Resume Build** para continuar.
- **Portable** usa o processador e o FFmpeg. **RTX Hybrid** requer ferramentas da NVIDIA e modelos instalados separadamente. Os dois pacotes para Windows incluem o Python. No Linux e no macOS, use o Python 3.10 ou superior para criar os vídeos.
- **Recipe** define como os vídeos serão criados. Para usá-los no jogo, escolha a mesma opção em **Playback**, volte à tela principal e clique em **Play**. O jogo lê os vídeos que faltam diretamente do disco.
- Os quatro modos compartilham os mesmos vídeos. [Compare o original e as duas versões em HD](screenshots/comparison/README.md#hd-cinematics).
- **Ao atualizar**, faça uma cópia de `game/saves`. Instale a nova versão em outra pasta. O atualizador preserva os saves de VMU. Os estados rápidos precisam da versão e do modo originais.

[![Configuração com os dois pacotes HD ativados](screenshots/setup-ready-v2.png)](hd-packs.md)

### Novidades da v1.1.8

- O inicializador do Linux voltou a funcionar no Ubuntu 22.04 e nas versões mais recentes.

### Novidades da v1.1.7

- **[Efeitos do arcade](#efeitos-do-arcade)** — Sete deles voltaram e já vêm ativados. Para ver uma explosão em uma luta de dois jogadores, os dois apertam **Block** cinco vezes na tela de versus (Kombat Kode `050-050`). Depois, é só vencer um round.
- **Como desligar** — Abra **Options → Arcade Effects** e use as setas para a esquerda ou para a direita. Faça isso se luzes piscantes puderem fazer mal a você ou a quem estiver assistindo.

### Novidades da v1.1.6

- **No modo online**, os 25 retratos já estão disponíveis. Cada jogador pode escolher o traje roxo do Smoke ou a forma humana dele.
- **[Arenas](arenas.md)** — Escolha onde lutar nos duelos locais, nas partidas online e no modo **Practice**. O jogo verifica se os dois jogadores têm **The Skull** antes de liberar a arena online.
- **[Golpes especiais](local-robots.md#special-moves)** — As duas versões do Smoke podem ficar invisíveis. O Cyber Sub-Zero lança uma bomba congelante. Ele e o Smoke ciborgue ganham um gancho com teletransporte. Os quatro ciborgues compartilham o arremesso aéreo do Cyrax. Aperte baixo, depois frente + defesa e use o soco baixo ao alcançar o adversário no ar.
- **[Animações](local-robots.md#chest-launchers)** — A armadura do peito do Smoke se abre para disparar um arpão de três pontas. O Human Smoke lança a arma com a mão. A armadura do Cyber Sub-Zero, do Cyrax e do Sektor também se abre, inclusive nos golpes finais com a chuva de bombas do Cyrax e o compactador do Sektor.

## Como jogar online com um amigo

**Usem a mesma versão e o mesmo modo nos dois computadores**. Recomendamos **Play Native Enhanced Port**. Deixem **Rollback** em `8`. No menu principal, escolham **Online**, logo abaixo de **Tournament**. Usem as setas para cima e para baixo para navegar, as setas laterais para mudar os valores e **Enter** para confirmar. **Delete** limpa o campo selecionado.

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

Nos dois modos com melhorias, você pode escolher o **Meat** em qualquer um dos 25 retratos, online e offline, sem vencer 20 lutas no modo **Group**.

1. Coloque o cursor sobre o retrato do lutador que quiser usar.
2. Segure **Start** e dê um toque em **Low Punch** (`Enter` + `J` no teclado ou **Start/Menu** + o botão inferior do controle). Solte os dois e espere o retrato terminar de girar.
3. Repita até aparecer **Meat** e confirme com **Low Punch**. O Smoke tem quatro cores, cinza-chumbo, roxo escuro, prata e violeta. Se os dois escolherem o mesmo tom, o segundo jogador recebe a variação correspondente.

**Desde a v1.2.0**, os dois jogadores podem girar o mesmo retrato ao mesmo tempo e escolher qualquer um dos [57 trajes originais](costumes.md#retail-fighters). O Smoke passa de cinza-escuro para roxo-escuro, prata e violeta. O Meat aparece no quarto giro. Se os dois escolherem a mesma cor, o jogador 2 recebe o outro tom de cinza ou de roxo. Se escolherem cores diferentes, cada um mantém a sua. Para jogar online, use a mesma versão e o mesmo modo Enhanced nos dois computadores.

Os dois modos com melhorias incluem [30 trajes inspirados nos protótipos](prototype-costumes.md#flip-counts). Basta ter o disco de Gold. Gire o retrato duas vezes para escolher o Cyrax verde-limão ou a Kitana no estilo de MK4 e confirme com **Low Punch**. Nos dois casos, o terceiro giro mostra o Meat.

O retrato de seleção, a torre do modo Arcade e a [tela de confronto](prototype-costumes.md#how-the-portraits-work) mostram o traje escolhido. Se só a cor mudar, o lutador mantém a pose original de Gold. [Veja Quan Chi de vermelho](screenshots/enhanced/retail-quan.png).

Para escolher azul-gelo, gire o retrato do Cyber Sub-Zero uma vez. Para usar as luvas e as perneiras prateadas do Human Smoke, siga o caminho de **Hidden** e gire o retrato do Smoke uma vez antes de apertar **Block + Run**.

Você mantém os golpes do lutador escolhido e o nome dele continua na tela durante a luta. No modo clássico, o desbloqueio continua pelo modo **Group**.

Com o sangue ativado, o do Meat continua vermelho, mesmo com **Cyborg Oil**.

## Controles, progresso e atualizações

Use **WASD** ou as setas para se mover, **J** ou **Espaço** para confirmar, **Q** para defender e **E** para correr. Veja os [controles completos](controls.md).

Os [dados da VMU](saves.md) ficam em `game/saves`. No modo offline, **F5** salva o estado e **F9** o restaura.

Abra **OpenMKGold-Setup** e clique em **Check for Updates** para procurar uma atualização. **Updates** vem desativado. Quando você ativa essa opção, o jogo verifica se há atualizações ao iniciar, no máximo uma vez por dia. **Later** adia a atualização. **Install and play** instala a nova versão em uma pasta separada e copia suas opções, controles e cartões VMU. Passe a abrir o jogo pela nova pasta.

Os dois pacotes do Windows incluem Python para o atualizador. No Linux e no macOS, essa função opcional precisa do Python 3.10 ou mais recente. Faça uma cópia de `game/saves` antes de atualizar. Use os salvamentos rápidos apenas com a versão que os criou. [Guia de atualizações](updates.md).
