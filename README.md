# 🐍 Computação Gráfica — Jogo Snake

O clássico **Snake** implementado em **C + OpenGL** com **freeglut**: a cobra anda sozinha pelo
cenário, cresce a cada peça comida e fica mais rápida com o tempo. Além das regras do enunciado, o
jogo tem **movimento suave a 60 FPS**, **fila de teclas**, **pausa**, **recorde salvo em arquivo**,
**tela cheia** e **imagem nítida em qualquer escala do Windows**.

<p align="center">
  <img src="docs/demo.gif" alt="Snake rodando" width="420">
</p>

---

## 🛠️ Tecnologias Utilizadas

* **Linguagem:** C (arquivo `main.cpp`, escrito no estilo C)
* **Gráficos:** OpenGL (modo imediato, projeção 2D com `gluOrtho2D`)
* **Biblioteca:** GLUT (`freeglut`)
* **Compilador:** GCC (MSYS2 / MinGW) ou Code::Blocks
* **Sem dependências extras:** nenhum framework, engine ou biblioteca de terceiros

---

## 🗂️ Estrutura do Projeto

```plaintext
/computacao-grafica-snake
│   README.md
│   main.cpp                  # Código do jogo
│   snake-cg.cbp              # Projeto do Code::Blocks
│   rodar.bat                 # Compila e abre o jogo no Windows
│
├── /docs                     # GIF de demonstração
└── /resultados               # Prints do jogo em execução
```

---

## 📋 Regras do jogo (enunciado)

| # | Requisito | Onde está no código |
|---|---|---|
| 1 | A cobra é feita de quadrados e começa com 3 blocos | `resetGame()` — `snakeLength = 3` |
| 2 | O cenário tem limites nas quatro bordas | `drawBorders()` + verificação em `updateSnake()` |
| 3 | A peça aparece em posição aleatória | `spawnFood()` com `rand()` |
| 4 | A cobra perde ao bater no próprio corpo ou numa borda | `updateSnake()` |
| 5 | Tela de Game Over com a pontuação | `display()` — bloco de `gameOver` |
| 6 | Cada peça vale 1 ponto e aumenta um bloco | `updateSnake()` |
| 7 | Cobra, peça e cenário com cores diferentes | Verde (cobra), vermelho (peça), azul (bordas), cinza (fundo) |
| 8 | Movimento nas quatro direções | `specialKeys()` (setas) e `keyboard()` (WASD) |
| 9 | A cobra não pode inverter a direção de uma vez | `changeDirection()` + fila `inputQueue` |
| 10 | A cobra anda sozinha e muda de direção com as teclas | `timer()` + `updateSnake()` |
| 11 | A velocidade aumenta a cada 5 peças | `delayMs` diminui 15 ms, até o mínimo de 50 ms |

---

## ✅ O que foi feito além do enunciado

* 🎞️ **Movimento suave a 60 FPS** — Dois timers separados: `timer()` cuida da **lógica** (um passo
  da grade por vez) e `frameTimer()` só **redesenha** a cada 16 ms. Entre um passo e outro, a cabeça
  desliza para a próxima célula e a cauda para dentro da seguinte, sem buracos nas curvas.
* ⌨️ **Fila de teclas** — Até 3 direções ficam guardadas em `inputQueue` e são aplicadas uma por
  passo. Duas teclas apertadas rápido (cima e esquerda, por exemplo) viram as duas curvas, e a regra
  de não inverter a direção continua valendo.
* 🏁 **Tela inicial** — A partida só começa quando o jogador aperta uma tecla.
* ⏸️ **Pausa** — Com `P` o jogo congela exatamente onde estava, e o tempo parado é descontado da
  animação para ela continuar do mesmo ponto.
* 🏆 **Recorde** — A melhor pontuação fica salva em `recorde.txt` e continua valendo depois que o jogo é fechado.
* 🥇 **Vitória** — Ao ocupar todas as 784 células livres aparece "VOCE VENCEU!", o que também evita
  que `spawnFood()` fique procurando uma célula livre para sempre.
* 🖥️ **Tela cheia e redimensionamento** — `F11` ou `F` alternam a tela cheia. O `reshape` usa o maior
  quadrado que cabe na janela como viewport, então as células nunca ficam distorcidas.
* 🔍 **Nítido em qualquer escala do Windows** — `SetProcessDPIAware` faz o Windows não esticar a
  imagem em 125% ou 150%. Como a projeção continua `gluOrtho2D(0, 600, 0, 600)`, o OpenGL desenha o
  mesmo cenário com mais pixels.
* 🌑 **Game Over por cima do jogo** — Um quadrado preto semitransparente (`GL_BLEND`) escurece a
  cena final, que continua visível ao fundo.

---

## 🎮 Controles

| Tecla | Ação |
|---|---|
| Setas ou `W` `A` `S` `D` | Muda a direção da cobra |
| Qualquer tecla | Começa a partida (na tela inicial) |
| `P` | Pausa / continua |
| `F11` ou `F` | Liga / desliga a tela cheia |
| `R` | Reinicia depois do Game Over |
| `ESC` | Fecha o jogo |

---

## 🚀 Como executar o projeto

1. Clone este repositório:
```bash
   git clone https://github.com/rodrigontc21/computacao-grafica-snake.git
   cd computacao-grafica-snake
```

2. Instale o compilador e o freeglut pelo **MSYS2 UCRT64** (só precisa uma vez):
```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut
```

3. Compile e execute:
```bash
   g++ main.cpp -o snake.exe -lfreeglut -lglu32 -lopengl32 -lgdi32
   ./snake.exe
```

> 💡 No Windows também dá para dar dois cliques no `rodar.bat`, que compila e abre o jogo.
> Pelo **Code::Blocks**, é só abrir o `snake-cg.cbp` e apertar **F9**.

---

## 🖼️ Resultados

| Tela inicial | Início da partida |
|---|---|
| ![Tela inicial](resultados/00-tela-inicial.png) | ![Início](resultados/01-inicio.png) |

| Jogando | Game Over com novo recorde |
|---|---|
| ![Jogando](resultados/02-jogando.png) | ![Game Over](resultados/03-game-over.png) |

| Pausa | Vitória |
|---|---|
| ![Pausa](resultados/04-pausa.png) | ![Vitória](resultados/06-vitoria.png) |

<p align="center">
  <img src="resultados/05-tela-cheia.png" alt="Tela cheia" width="80%"><br>
  <sub>Tela cheia (1920×1080): o cenário continua quadrado e centralizado.</sub>
</p>

> O print de vitória foi gerado com uma versão de teste compilada com `-DWIN_LENGTH=5`
> (vitória com 5 blocos). O código é o mesmo, só muda o tamanho necessário para vencer.

---

## 🧠 Como funciona

* **Grade** — O cenário é uma grade de **30 × 30 células** de 20 × 20 pixels. Tudo (cobra, peça e
  bordas) ocupa células inteiras, o que deixa a colisão simples.
* **Cobra como array** — `snake[0]` é a cabeça. A cada passo o corpo anda uma posição em direção à
  cabeça e a cabeça avança uma célula, sem recalcular cada bloco.
* **Peça sorteada depois do passo** — A nova peça só é sorteada depois que a cobra anda, para nunca
  nascer escondida embaixo da cabeça.
* **Timer que não duplica** — Cada vez que o timer dos passos é reiniciado ele recebe um número novo
  (`stepTimerId`), e um timer antigo que ainda dispare é ignorado. Assim a cobra não anda duas vezes
  seguidas depois de uma pausa.

---

## 📚 Sobre o Projeto (Fins Educacionais)

Este repositório contém o **Trabalho N2** da disciplina de Computação Gráfica (PUC Goiás — ECEC).
O objetivo é praticar o **pipeline fixo do OpenGL** em 2D (`glBegin` / `glEnd`
com `GL_QUADS`), **projeção ortográfica**, **timers** e **entrada de teclado** com o GLUT.

---

## 👤 Autor

**Rodrigo Vieira** — Estudante

---

## 📝 Licença

Projeto desenvolvido com fins didáticos e acadêmicos.  
Uso livre para estudos e aprimoramento de portfólio.
