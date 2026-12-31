# POOLFESSIONAL

**A sinuca do GTA VI como deveria ser: apostas maiores, placar sempre na tela e uma visão clara da tacada.**

[Read it in English](README.md) · [Histórico de versões (em inglês)](CHANGELOG.md)

Por **Hotline**. Um plugin do [VISE](https://github.com/letilav0/VISE). Código aberto, licença MIT.

## O que faz

- **Apostas maiores.** Antes da primeira tacada, um cartão deixa você jogar por 2, 5, 10, 25 ou 100 vezes o valor da mesa. Nada vale até você apertar **A**.
- **Placar.** Durante toda a partida: quanto está valendo, as bolas que faltam para cada um, lisas ou listradas e de quem é a vez. Sem segurar botão.
- **Cartão do resultado.** No fim, quanto você ganhou ou perdeu.
- **Linha da bola alvo.** Mostra para onde vai a bola que você vai acertar e, mais ou menos, para onde ela vai depois da tabela.
- **Duas câmeras extras.** Uma um pouco mais alta e uma bem de cima da mesa.

Tudo pode ser ajustado ou desligado. Nenhum arquivo do jogo é tocado.

## Requisitos

- GTA VI para PC, versão **1.0.2.1**
- **VISE 0.9.8** (versão testada)
- Controle no padrão Xbox, para confirmar a aposta e usar as câmeras
- Só para um jogador, offline

## Instalação

1. Instale o [VISE](https://github.com/letilav0/VISE) e abra o jogo uma vez, para ter certeza de que ele funciona.
2. Copie `Poolfessional.asi` e `Poolfessional.ini` para a pasta `plugins`, ao lado do programa que você usa para rodar o jogo.
3. Abra o jogo e entre em **Start > MODS**.

## Controles

| Quando | Botão | O que faz |
|---|---|---|
| Cartão da aposta na tela | Direcional esquerda / direita | Muda a aposta |
| Cartão da aposta na tela | **A** | Confirma a aposta. Depois disso ela não muda mais |
| Mirando, com o **LT** apertado | **B** | Câmera mais alta. De novo: volta para a do jogo |
| Mirando, com o **LT** apertado | **X** | Câmera de cima da mesa. De novo: volta para a do jogo |

Soltar o LT ou dar a tacada também volta para a câmera do jogo.

## Como funciona a aposta

A mesa cobra e mostra o valor dela, como sempre. O mod só acrescenta a diferença, na sua carteira ou saindo dela, quando a partida acaba.

- **Sem apertar A,** a primeira tacada começa uma partida normal, valendo só o valor da mesa.
- **Se o adversário der a saída,** o cartão aparece na sua primeira vez, e dá para confirmar até a sua primeira tacada.
- Você nunca aposta mais do que tem na carteira.
- O resultado aparece logo depois do fim da partida. Se o prêmio ou o valor da mesa entrar atrasado, depois do aviso de derrota, o que o mod tirou volta.
- Se a partida for abandonada, ou se o jogo devolver o valor, o mod não muda nada.

## Opções

Fica tudo em **Start > MODS**, e as mudanças são salvas na hora.

| Opção | Padrão | O que muda |
|---|---|---|
| **Aposta maior** | Ligada | O cartão da aposta. Desligada: só o valor da mesa |
| **Valor da aposta** | 10x | 2x, 5x, 10x, 25x ou 100x o valor da mesa |
| **Mudar aposta no direcional** | Ligada | Desligada: a aposta só muda no menu |
| **Placar** | Ligado | O placar durante a partida |
| **Cartão do resultado** | Ligado | Quanto você ganhou ou perdeu, no fim da partida. Só aparece com a Aposta maior ligada |
| **Linha da bola alvo** | Ligada | O caminho da bola que você vai acertar |
| **Continuar depois da tabela** | Ligada | Faixa mais fraca, com o caminho aproximado depois da tabela |
| **Comprimento da linha (cm)** | 260 | 20 a 260. Em 260 ela vai até a tabela. Mais curta, ela vai sumindo se não encostar em nada; se encostar, fica firme até ali |
| **Linha depois da tabela (cm)** | 60 | 20 a 200 |
| **Grossura da linha (%)** | 100 | 30 a 200 |
| **Transparência da linha (%)** | 76 | 0 a 94. Menos deixa mais forte |
| **Câmeras extras** | Ligadas | As câmeras do B e do X |
| **Altura a mais (cm)** | 40 | Câmera mais alta: 10 a 150 |
| **Distância a mais (cm)** | 0 | Câmera mais alta: -50 a 100 |
| **Inclinação da câmera (graus)** | 0 | Câmera mais alta: -10 a 10 |
| **Zoom da câmera (%)** | 100 | As duas câmeras: 80 a 200 |

O arquivo `Poolfessional.ini` guarda as mesmas opções e também o nome da página no menu Start. Ele é lido quando o jogo abre.

## Limites conhecidos

- **Só bola 8.** Outros tipos de partida não são atendidos.
- **O caminho depois da tabela é aproximado.** O efeito e a força mudam o caminho real.
- **A aposta precisa do controle.** No teclado dá para jogar, mas não há tecla para confirmar a aposta maior.
- **Se você entrar no meio de uma partida,** o placar pode levar alguns segundos para saber quem está com as lisas e quem está com as listradas. Até lá, mostra só as bolas que faltam.
- **Em telas 16:9 e 16:10** o placar cobre um pedaço pequeno da borda esquerda da mesa.
- **Desenhado em uma tela 3440x1440.** As outras resoluções, de 1280x720 a 7680x4320, foram conferidas só por imagens. Relatos são bem-vindos.

## Compatibilidade

| | |
|---|---|
| **Versão do jogo** | Feito para a 1.0.2.1. Em qualquer outra, o plugin fica desligado |
| **Carregador** | Testado com o VISE 0.9.8. Outros não são atendidos |
| **NO RUBBERBANDING** | Funcionam juntos. A partir da versão 1.0.3 dele, os dois dividem uma só página MODS, com uma aba para cada |
| **Outros mods de sinuca** | Não testados juntos, inclusive o Pool+. Dois mods que mexem na câmera ou na aposta podem atrapalhar um ao outro |

## Idiomas

O mod segue sempre o idioma do jogo: inglês, português (Brasil), espanhol (Espanha e América Latina), francês, italiano, alemão, polonês, russo, japonês, coreano e chinês (simplificado e tradicional). Em qualquer outro idioma, ele aparece em inglês. A origem das palavras de sinuca está em [docs/translations.md](docs/translations.md). Correções de quem fala o idioma são muito bem-vindas.

Russo, japonês, coreano e chinês usam as fontes do Windows, e podem ficar diferentes se elas não estiverem instaladas.

## Desinstalar

Apague `Poolfessional.asi`, `Poolfessional.ini` e `Poolfessional.log` da pasta `plugins`. O dinheiro já ganho ou perdido continua como está.

## Ajuda

Se algo não aparecer, abra `plugins\Poolfessional.log`: ele diz o que aconteceu. Anexe esse arquivo ao relatar um problema.

## Licença e créditos

[MIT](LICENSE): pode editar, traduzir e usar no seu mod, mantendo o aviso de direitos autorais.

- **Hotline**: autor do POOLFESSIONAL.
- **PoolOverhead contributors**: **Pool+**. Vêm dele o mapa dos objetos da sinuca no script do jogo, as regras usadas quando eles não são encontrados e os números da câmera de cima.
- **letilav0** e colaboradores: [VISE](https://github.com/letilav0/VISE).
- **The Barlow Project Authors**: a fonte Barlow Condensed.

Os avisos de terceiros estão em [THIRD_PARTY.md](THIRD_PARTY.md). Informações para programadores estão no [README em inglês](README.md#for-developers).

Mod feito por fã, sem ligação com a Rockstar Games ou a Take-Two Interactive. Nenhum arquivo do jogo é distribuído aqui.
