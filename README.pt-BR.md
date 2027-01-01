# POOLFESSIONAL

**A sinuca do GTA VI como deveria ser: você escolhe o valor da mesa, placar sempre na tela e uma visão clara da tacada.**

[Read it in English](README.md) · [Histórico de versões (em inglês)](CHANGELOG.md)

Por **Hotline**. Um plugin do [VISE](https://github.com/letilav0/VISE). Código aberto, licença MIT.

## O que faz

- **Valor da mesa.** Escolha quanto vale cada partida: $50, $100, $250, $500 ou $1000. Vale desde o início, não importa quem começa. Vem desligado.
- **Placar.** Durante toda a partida: quanto está valendo, as bolas que faltam para cada um, lisas ou listradas e de quem é a vez. Sem segurar botão.
- **Cartão do resultado.** No fim, quanto você ganhou ou perdeu.
- **Linha da bola alvo.** Fica deitada no pano e mostra para onde vai a bola que você vai acertar e, mais ou menos, para onde ela vai depois da tabela.
- **Duas câmeras extras.** Uma um pouco mais alta e uma bem de cima da mesa.

Tudo pode ser ajustado ou desligado. Nenhum arquivo do jogo é tocado.

## Requisitos

- GTA VI para PC, versão **1.0.2.1**
- **VISE 0.9.8** (versão testada)
- Controle no padrão Xbox, para usar as câmeras extras
- Só para um jogador, offline

## Instalação

1. Instale o [VISE](https://github.com/letilav0/VISE) e abra o jogo uma vez, para ter certeza de que ele funciona.
2. Copie `Poolfessional.asi` e `Poolfessional.ini` para a pasta `plugins`, ao lado do programa que você usa para rodar o jogo.
3. Abra o jogo e entre em **Start > MODS**.

## Controles

| Quando | Botão | O que faz |
|---|---|---|
| Mirando, com o **LT** apertado | **B** | Câmera mais alta. De novo: volta para a do jogo |
| Mirando, com o **LT** apertado | **X** | Câmera de cima da mesa. De novo: volta para a do jogo |
| Mirando | **,** (vírgula) | Câmera mais alta, pelo teclado. De novo: volta para a do jogo |
| Mirando | **.** (ponto) | Câmera de cima da mesa, pelo teclado. De novo: volta para a do jogo |

**Botões das câmeras**, nos ajustes, troca o X pelo **LB** e o B pelo **RB**. As duas teclas podem ser trocadas no `Poolfessional.ini` (`high_key` e `top_key`).

Soltar o LT ou dar a tacada também volta para a câmera do jogo.

## Como funciona o valor da mesa

A mesa cobra e mostra o valor dela, como sempre. O valor que você escolhe é o **total**: com $500, você ganha $500 ou perde $500, já contando o que a mesa cobra. O mod só acerta a diferença, uma vez, quando a partida acaba.

- **Vale desde o início.** Não precisa confirmar nada e não importa quem começa. Se o adversário derrubar a bola 8 na saída, também vale.
- **Fica bloqueado durante a partida.** O que você mudar no menu vale para a próxima.
- **Pouco dinheiro?** A partida vale a maior opção que a sua carteira cobre. Se não cobrir nenhuma, vale o valor original da mesa. A carteira nunca fica negativa.
- **Partida de graça continua de graça,** e a mesa que já custa o valor escolhido, ou mais, fica com o valor dela.
- O resultado aparece logo depois do fim da partida. Se o prêmio ou o valor da mesa entrar atrasado, depois do aviso de derrota, o que o mod tirou volta.
- Se você abandonar a partida ou fechar o jogo, o mod não muda nada: você perde só o que a mesa já tinha cobrado. O menu é liberado uns três minutos depois de a partida ser abandonada.

## Opções

Fica tudo em **Start > MODS**, e as mudanças são salvas na hora. **Page Down** abre a mesma página a qualquer momento, mesmo que MODS não apareça no menu Start. Se você abrir jogando, o jogo continua rodando atrás da página.

| Opção | Padrão | O que muda |
|---|---|---|
| **Valor da mesa** | Desligado | $50, $100, $250, $500 ou $1000 em cada partida. Desligado: o valor original do jogo. Fica bloqueado durante a partida |
| **Placar** | Ligado | O placar durante a partida |
| **Cartão do resultado** | Ligado | Quanto você ganhou ou perdeu, no fim da partida |
| **Linha da bola alvo** | Ligada | O caminho da bola que você vai acertar |
| **Continuar depois da tabela** | Ligada | Faixa mais fraca, com o caminho aproximado depois da tabela |
| **Comprimento da linha (cm)** | 260 | 20 a 260. Em 260 ela vai até a tabela. Mais curta, ela vai sumindo se não encostar em nada; se encostar, fica firme até ali |
| **Linha depois da tabela (cm)** | 60 | 20 a 200 |
| **Grossura da linha (%)** | 100 | 30 a 200 |
| **Transparência da linha (%)** | 76 | 0 a 94. Menos deixa mais forte |
| **Câmeras extras** | Ligadas | As câmeras do B e do X |
| **Botões das câmeras** | X / B | LB / RB se o B ou o X fizer outra coisa no seu jogo |
| **Altura a mais (cm)** | 40 | Câmera mais alta: 10 a 150 |
| **Distância a mais (cm)** | 0 | Câmera mais alta: -50 a 100 |
| **Inclinação da câmera (graus)** | 0 | Câmera mais alta: -10 a 10 |
| **Zoom da câmera (%)** | 100 | As duas câmeras: 80 a 200 |

O arquivo `Poolfessional.ini` guarda as mesmas opções e também o nome da página no menu Start. Ele é lido quando o jogo abre.

## Limites conhecidos

- **Só bola 8.** Outros tipos de partida não são atendidos.
- **O caminho depois da tabela é aproximado.** O efeito e a força mudam o caminho real.
- **Outras compras perto da mesa.** O jogo não diz para que foi um pagamento. Se você comprar algo de $5 a $1000 bem ao lado de uma mesa e começar ali uma partida de graça em até dois minutos, o mod pode achar que ela é paga.
- **Linha muito curta, reta para a frente, na câmera do jogo:** ela pode ficar escondida atrás da própria bola, porque essa câmera fica quase na altura da mesa.
- **Se você entrar no meio de uma partida,** o placar pode levar alguns segundos para saber quem está com as lisas e quem está com as listradas. Até lá, mostra só as bolas que faltam.
- **Em telas 16:9 e 16:10** o placar cobre um pedaço pequeno da borda esquerda da mesa.
- **Desenhado em uma tela 3440x1440.** As outras resoluções, de 1280x720 a 7680x4320, foram conferidas só por imagens. Relatos são bem-vindos.

## Compatibilidade

| | |
|---|---|
| **Versão do jogo** | Feito para a 1.0.2.1. Em qualquer outra, o plugin fica desligado |
| **Carregador** | Testado com o VISE 0.9.8 no Larp More Better e com o VISE 1.2.2 no Vodka Continued 1.1.5 (renderizador Legacy). O renderizador Nativo não foi testado: o mod pode não funcionar nele, e não há previsão de suporte. Outros não são atendidos |
| **Outros mods de sinuca** | Não testados juntos, inclusive o Pool+. Dois mods que mexem na câmera ou na aposta podem atrapalhar um ao outro |

## Idiomas

O mod segue sempre o idioma do jogo: inglês, português (Brasil), espanhol (Espanha e América Latina), francês, italiano, alemão, polonês, russo, japonês, coreano e chinês (simplificado e tradicional). Em qualquer outro idioma, ele aparece em inglês. A origem das palavras de sinuca está em [docs/translations.md](docs/translations.md). O mod foi feito em português e traduzido para os outros idiomas com IA, então pode haver erros. Correções de quem fala o idioma são muito bem-vindas.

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
- **The Barlow Project Authors** e **The Figtree Project Authors**: as fontes.

Os avisos de terceiros estão em [THIRD_PARTY.md](THIRD_PARTY.md). Informações para programadores estão no [README em inglês](README.md#for-developers).

Mod feito por fã, sem ligação com a Rockstar Games ou a Take-Two Interactive. Nenhum arquivo do jogo é distribuído aqui.
