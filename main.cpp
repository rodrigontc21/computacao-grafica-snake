/* ============================================================
   Trabalho N2 - Computacao Grafica - PUC Goias
   Jogo Snake em OpenGL + freeglut

   Autor: Rodrigo Vieira

   Controles:
     Qualquer tecla  -> comecar a partida
     Setas ou WASD   -> mover a cobra
     P               -> pausar / continuar
     F11 ou F        -> tela cheia
     R               -> reiniciar apos Game Over
     ESC             -> sair
   ============================================================ */

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Janela e grade */
#define WIN_WIDTH   600
#define WIN_HEIGHT  600
#define CELL_SIZE   20
#define GRID_COLS  (WIN_WIDTH  / CELL_SIZE)  /* 30 */
#define GRID_ROWS  (WIN_HEIGHT / CELL_SIZE)  /* 30 */
#define MAX_SNAKE  (GRID_COLS * GRID_ROWS)
#define FREE_CELLS ((GRID_COLS - 2) * (GRID_ROWS - 2))  /* 784 celulas livres */

/* Tamanho da cobra para vencer (para testar: -DWIN_LENGTH=5) */
#ifndef WIN_LENGTH
#define WIN_LENGTH FREE_CELLS
#endif

/* Velocidade */
#define INITIAL_DELAY_MS 150   /* tempo entre passos no inicio */
#define MIN_DELAY_MS      50   /* velocidade maxima            */
#define SPEEDUP_STEP_MS   15   /* reducao a cada 5 pecas       */
#define FRAME_MS          16   /* ~60 FPS                      */

#define INPUT_QUEUE_SIZE   3   /* teclas guardadas na fila     */
#define RECORD_FILE "recorde.txt"

/* Direcoes */
#define DIR_UP     0
#define DIR_DOWN   1
#define DIR_LEFT   2
#define DIR_RIGHT  3

typedef struct {
    int col;
    int row;
} Cell;

/* Estado do jogo */
Cell snake[MAX_SNAKE];
int  snakeLength;
int  direction;
int  inputQueue[INPUT_QUEUE_SIZE];
int  inputCount;
Cell food;
int  score;
int  gameOver;
int  won;
int  delayMs;

int  started;           /* 0 = tela inicial */
int  paused;
int  pauseStart;
int  stepTimerId;

int  highScore;
int  newRecord;
char recordPath[1024];

/* Animacao: posicoes antes do ultimo passo */
Cell headFrom;
Cell tailFrom;
int  lastStepTime;

/* Escala da tela (zoom do Windows / tela cheia) */
float uiScale = 1.0f;
int   winW = WIN_WIDTH;
int   winH = WIN_HEIGHT;

/* Desenha um quadrado na posicao (col, row) da grade.
   Aceita valores fracionarios para a animacao. */
void drawCellF(float col, float row, float r, float g, float b) {
    float x = col * CELL_SIZE;
    float y = row * CELL_SIZE;

    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(x,             y);
        glVertex2f(x + CELL_SIZE, y);
        glVertex2f(x + CELL_SIZE, y + CELL_SIZE);
        glVertex2f(x,             y + CELL_SIZE);
    glEnd();
}

void drawCell(int col, int row, float r, float g, float b) {
    drawCellF((float)col, (float)row, r, g, b);
}

/* Bordas azuis (regra 2) */
void drawBorders(void) {
    int i;
    float r = 0.2f, g = 0.4f, b = 0.9f;

    for (i = 0; i < GRID_COLS; i++) {
        drawCell(i, 0,             r, g, b);
        drawCell(i, GRID_ROWS - 1, r, g, b);
    }
    for (i = 0; i < GRID_ROWS; i++) {
        drawCell(0,             i, r, g, b);
        drawCell(GRID_COLS - 1, i, r, g, b);
    }
}

/* Desenha a cobra. t vai de 0 a 1 entre dois passos: o corpo fica
   parado e so a cabeca e a cauda deslizam. */
void drawSnake(float t) {
    int i;
    int last = snakeLength - 1;

    for (i = 1; i <= last; i++)
        drawCell(snake[i].col, snake[i].row, 0.1f, 0.8f, 0.1f);

    /* cauda saindo da celula antiga */
    drawCellF(tailFrom.col + (snake[last].col - tailFrom.col) * t,
              tailFrom.row + (snake[last].row - tailFrom.row) * t,
              0.1f, 0.8f, 0.1f);

    /* cabeca (cor mais clara) */
    drawCellF(headFrom.col + (snake[0].col - headFrom.col) * t,
              headFrom.row + (snake[0].row - headFrom.row) * t,
              0.4f, 1.0f, 0.4f);
}

/* Peca vermelha (regra 7) */
void drawFood(void) {
    drawCell(food.col, food.row, 0.9f, 0.1f, 0.1f);
}

void drawBackground(void) {
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
        glVertex2f(0,         0);
        glVertex2f(WIN_WIDTH, 0);
        glVertex2f(WIN_WIDTH, WIN_HEIGHT);
        glVertex2f(0,         WIN_HEIGHT);
    glEnd();
}

/* Escurece a tela (fundo das telas de texto) */
void drawOverlay(float alpha) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, alpha);
    glBegin(GL_QUADS);
        glVertex2f(0,         0);
        glVertex2f(WIN_WIDTH, 0);
        glVertex2f(WIN_WIDTH, WIN_HEIGHT);
        glVertex2f(0,         WIN_HEIGHT);
    glEnd();
    glDisable(GL_BLEND);
}

/* Fonte pequena maior quando a tela esta ampliada */
void *fontSmall(void) {
    return (uiScale >= 1.5f) ? GLUT_BITMAP_HELVETICA_18 : GLUT_BITMAP_HELVETICA_12;
}

void drawText(float x, float y, void *font, const char *text) {
    const char *c;
    glRasterPos2f(x, y);
    for (c = text; *c != '\0'; c++)
        glutBitmapCharacter(font, *c);
}

/* Largura do texto em unidades do cenario */
float textWidth(void *font, const char *text) {
    return glutBitmapLength(font, (const unsigned char *)text) / uiScale;
}

void drawTextCentered(float y, void *font, const char *text) {
    drawText((WIN_WIDTH - textWidth(font, text)) / 2.0f, y, font, text);
}

int isCellOnSnake(int col, int row) {
    int i;
    for (i = 0; i < snakeLength; i++)
        if (snake[i].col == col && snake[i].row == row)
            return 1;
    return 0;
}

/* Peca em posicao aleatoria, fora da cobra e das bordas (regra 3) */
void spawnFood(void) {
    int col, row;
    do {
        col = 1 + rand() % (GRID_COLS - 2);
        row = 1 + rand() % (GRID_ROWS - 2);
    } while (isCellOnSnake(col, row));

    food.col = col;
    food.row = row;
}

/* Recorde salvo em arquivo na pasta do executavel */
void setupRecordPath(const char *exePath) {
    const char *slash1 = strrchr(exePath, '/');
    const char *slash2 = strrchr(exePath, '\\');
    const char *slash  = (slash1 > slash2) ? slash1 : slash2;
    int dirLen = slash ? (int)(slash - exePath) + 1 : 0;

    if (dirLen + strlen(RECORD_FILE) >= sizeof(recordPath))
        dirLen = 0;
    memcpy(recordPath, exePath, dirLen);
    strcpy(recordPath + dirLen, RECORD_FILE);
}

void loadHighScore(void) {
    FILE *f = fopen(recordPath, "r");
    highScore = 0;
    if (f) {
        if (fscanf(f, "%d", &highScore) != 1 || highScore < 0)
            highScore = 0;
        fclose(f);
    }
}

void saveHighScore(void) {
    FILE *f = fopen(recordPath, "w");
    if (f) {
        fprintf(f, "%d\n", highScore);
        fclose(f);
    }
}

void endGame(void) {
    gameOver = 1;
    if (score > highScore) {
        highScore = score;
        newRecord = 1;
        saveHighScore();
    }
}

/* Timer dos passos. Cada reinicio recebe um id novo, assim um
   timer antigo (de antes da pausa) e ignorado. */
void timer(int value);

void startStepTimer(void) {
    stepTimerId++;
    glutTimerFunc(delayMs, timer, stepTimerId);
}

void stopStepTimer(void) {
    stepTimerId++;
}

/* Cobra com 3 blocos no centro (regra 1) */
void resetGame(void) {
    int centerCol = GRID_COLS / 2;
    int centerRow = GRID_ROWS / 2;

    snakeLength = 3;
    snake[0].col = centerCol;      snake[0].row = centerRow;
    snake[1].col = centerCol - 1;  snake[1].row = centerRow;
    snake[2].col = centerCol - 2;  snake[2].row = centerRow;

    direction  = DIR_RIGHT;
    inputCount = 0;
    score     = 0;
    gameOver  = 0;
    paused    = 0;
    newRecord = 0;
    won       = 0;
    delayMs   = INITIAL_DELAY_MS;

    headFrom     = snake[0];
    tailFrom     = snake[snakeLength - 1];
    lastStepTime = glutGet(GLUT_ELAPSED_TIME);

    spawnFood();
}

void startGame(void) {
    started      = 1;
    lastStepTime = glutGet(GLUT_ELAPSED_TIME);
    startStepTimer();
}

void togglePause(void) {
    if (!started || gameOver) return;

    if (!paused) {
        paused     = 1;
        pauseStart = glutGet(GLUT_ELAPSED_TIME);
        stopStepTimer();
    } else {
        paused = 0;
        /* desconta o tempo parado para a animacao seguir de onde parou */
        lastStepTime += glutGet(GLUT_ELAPSED_TIME) - pauseStart;
        startStepTimer();
    }
}

/* Avanca a cobra uma celula: colisoes, comida, crescimento e velocidade */
void updateSnake(void) {
    int i;
    int ate = 0;
    Cell newHead;
    Cell oldTail = snake[snakeLength - 1];

    /* proxima direcao da fila */
    if (inputCount > 0) {
        direction = inputQueue[0];
        for (i = 1; i < inputCount; i++)
            inputQueue[i - 1] = inputQueue[i];
        inputCount--;
    }

    newHead = snake[0];
    switch (direction) {
        case DIR_UP:    newHead.row += 1; break;
        case DIR_DOWN:  newHead.row -= 1; break;
        case DIR_LEFT:  newHead.col -= 1; break;
        case DIR_RIGHT: newHead.col += 1; break;
    }

    /* bateu na borda (regra 4) */
    if (newHead.col <= 0 || newHead.col >= GRID_COLS - 1 ||
        newHead.row <= 0 || newHead.row >= GRID_ROWS - 1) {
        endGame();
        return;
    }

    /* bateu no corpo (regra 4). A cauda nao conta: ela sai no mesmo passo. */
    for (i = 0; i < snakeLength - 1; i++) {
        if (snake[i].col == newHead.col && snake[i].row == newHead.row) {
            endGame();
            return;
        }
    }

    /* comeu a peca: +1 ponto e +1 bloco (regra 6) */
    if (newHead.col == food.col && newHead.row == food.row) {
        if (snakeLength < MAX_SNAKE)
            snakeLength++;

        score++;
        ate = 1;

        /* mais rapido a cada 5 pecas (regra 11) */
        if (score % 5 == 0 && delayMs > MIN_DELAY_MS) {
            delayMs -= SPEEDUP_STEP_MS;
            if (delayMs < MIN_DELAY_MS)
                delayMs = MIN_DELAY_MS;
        }
    }

    headFrom = snake[0];
    tailFrom = oldTail;

    /* desloca o corpo e move a cabeca */
    for (i = snakeLength - 1; i > 0; i--)
        snake[i] = snake[i - 1];
    snake[0] = newHead;

    /* nova peca so depois de mover, para nao nascer embaixo da cabeca */
    if (ate) {
        if (snakeLength >= WIN_LENGTH) {
            won = 1;
            endGame();
        } else {
            spawnFood();
        }
    }
}

void display(void) {
    char buffer[64];
    float t;
    int now = paused ? pauseStart : glutGet(GLUT_ELAPSED_TIME);

    /* progresso do passo atual (0 a 1) */
    t = (now - lastStepTime) / (float)delayMs;
    if (t > 1.0f) t = 1.0f;
    if (t < 0.0f) t = 0.0f;

    glClear(GL_COLOR_BUFFER_BIT);

    drawBackground();
    drawBorders();
    if (!won) drawFood();
    drawSnake(t);

    /* pontuacao e recorde */
    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buffer, "Pontuacao: %d", score);
    drawText(30, WIN_HEIGHT - 15, fontSmall(), buffer);
    sprintf(buffer, "Recorde: %d", highScore);
    drawText(WIN_WIDTH - 30 - textWidth(fontSmall(), buffer), WIN_HEIGHT - 15,
             fontSmall(), buffer);

    /* tela inicial */
    if (!started) {
        drawOverlay(0.65f);

        glColor3f(0.4f, 1.0f, 0.4f);
        drawTextCentered(WIN_HEIGHT / 2 + 140,
                         GLUT_BITMAP_TIMES_ROMAN_24, "SNAKE");

        glColor3f(1.0f, 1.0f, 1.0f);
        drawTextCentered(WIN_HEIGHT / 2 + 100,
                         GLUT_BITMAP_HELVETICA_18,
                         "Pressione qualquer tecla para comecar");

        glColor3f(0.8f, 0.8f, 0.8f);
        drawTextCentered(WIN_HEIGHT / 2 + 70, fontSmall(),
                         "Setas ou W A S D: mover");
        drawTextCentered(WIN_HEIGHT / 2 + 50, fontSmall(),
                         "P: pausar     F11 ou F: tela cheia     ESC: sair");
    }

    /* pausa */
    if (paused) {
        drawOverlay(0.5f);

        glColor3f(1.0f, 1.0f, 0.4f);
        drawTextCentered(WIN_HEIGHT / 2 + 10,
                         GLUT_BITMAP_TIMES_ROMAN_24, "PAUSADO");

        glColor3f(1.0f, 1.0f, 1.0f);
        drawTextCentered(WIN_HEIGHT / 2 - 20, fontSmall(),
                         "Pressione P para continuar");
    }

    /* Game Over (regra 5) ou vitoria */
    if (gameOver) {
        drawOverlay(0.65f);

        if (won) {
            glColor3f(0.4f, 1.0f, 0.4f);
            drawTextCentered(WIN_HEIGHT / 2 + 30,
                             GLUT_BITMAP_TIMES_ROMAN_24, "VOCE VENCEU!");
        } else {
            glColor3f(1.0f, 0.3f, 0.3f);
            drawTextCentered(WIN_HEIGHT / 2 + 30,
                             GLUT_BITMAP_TIMES_ROMAN_24, "GAME OVER");
        }

        sprintf(buffer, "Pontuacao final: %d", score);
        glColor3f(1.0f, 1.0f, 1.0f);
        drawTextCentered(WIN_HEIGHT / 2 - 5,
                         GLUT_BITMAP_HELVETICA_18, buffer);

        if (newRecord) {
            glColor3f(1.0f, 0.85f, 0.2f);
            drawTextCentered(WIN_HEIGHT / 2 - 30, fontSmall(),
                             "NOVO RECORDE!");
        } else {
            sprintf(buffer, "Recorde: %d", highScore);
            glColor3f(0.8f, 0.8f, 0.8f);
            drawTextCentered(WIN_HEIGHT / 2 - 30, fontSmall(), buffer);
        }

        glColor3f(1.0f, 1.0f, 1.0f);
        drawTextCentered(WIN_HEIGHT / 2 - 60, fontSmall(),
                         "Pressione R para jogar novamente");
        drawTextCentered(WIN_HEIGHT / 2 - 80, fontSmall(),
                         "ESC para sair");
    }

    glutSwapBuffers();
}

/* Movimento automatico da cobra (regra 10) */
void timer(int value) {
    if (value != stepTimerId) return;
    if (!started || paused || gameOver) return;

    updateSnake();
    lastStepTime = glutGet(GLUT_ELAPSED_TIME);
    glutPostRedisplay();

    if (!gameOver)
        glutTimerFunc(delayMs, timer, value);
}

/* Redesenha a ~60 FPS para a animacao ficar suave */
void frameTimer(int value) {
    (void)value;
    glutPostRedisplay();
    glutTimerFunc(FRAME_MS, frameTimer, 0);
}

int oppositeOf(int dir) {
    switch (dir) {
        case DIR_UP:    return DIR_DOWN;
        case DIR_DOWN:  return DIR_UP;
        case DIR_LEFT:  return DIR_RIGHT;
        default:        return DIR_LEFT;
    }
}

/* Coloca a direcao na fila. So aceita direcao perpendicular a
   ultima pedida, entao a cobra nunca inverte de uma vez (regra 9). */
void changeDirection(int newDirection) {
    int last;
    if (gameOver || paused) return;

    last = (inputCount > 0) ? inputQueue[inputCount - 1] : direction;
    if (newDirection == last || newDirection == oppositeOf(last))
        return;

    if (inputCount < INPUT_QUEUE_SIZE)
        inputQueue[inputCount++] = newDirection;
}

void toggleFullScreen(void);

/* Setas (regra 8) e F11 */
void specialKeys(int key, int x, int y) {
    (void)x; (void)y;
    if (key == GLUT_KEY_F11) {
        toggleFullScreen();
        return;
    }
    if (!started) startGame();

    switch (key) {
        case GLUT_KEY_UP:    changeDirection(DIR_UP);    break;
        case GLUT_KEY_DOWN:  changeDirection(DIR_DOWN);  break;
        case GLUT_KEY_LEFT:  changeDirection(DIR_LEFT);  break;
        case GLUT_KEY_RIGHT: changeDirection(DIR_RIGHT); break;
    }
}

/* WASD, P, R, F e ESC */
void keyboard(unsigned char key, int x, int y) {
    (void)x; (void)y;
    if (key == 27) exit(0);
    if (key == 'f' || key == 'F') {
        toggleFullScreen();
        return;
    }

    if (!started) {
        startGame();
        if (key == 'p' || key == 'P') return;
    } else if (key == 'p' || key == 'P') {
        togglePause();
        return;
    }

    switch (key) {
        case 'w': case 'W': changeDirection(DIR_UP);    break;
        case 's': case 'S': changeDirection(DIR_DOWN);  break;
        case 'a': case 'A': changeDirection(DIR_LEFT);  break;
        case 'd': case 'D': changeDirection(DIR_RIGHT); break;
    }
    if ((key == 'r' || key == 'R') && gameOver) {
        resetGame();
        startStepTimer();
        glutPostRedisplay();
    }
}

/* Usa o maior quadrado que cabe na janela, centralizado,
   para as celulas nao ficarem distorcidas */
void reshape(int w, int h) {
    int size = (w < h) ? w : h;
    if (size < 1) size = 1;

    glViewport((w - size) / 2, (h - size) / 2, size, size);
    uiScale = size / (float)WIN_WIDTH;
}

int fullScreen = 0;

void toggleFullScreen(void) {
    fullScreen = !fullScreen;
    if (fullScreen) {
        glutFullScreen();
    } else {
        glutReshapeWindow(winW, winH);
        glutPositionWindow(100, 100);
    }
}

/* Com zoom do Windows (125%, 150%...) a imagem ficaria esticada e
   borrada. Aqui o jogo cuida da escala e abre a janela no tamanho real. */
void setupDpiScale(void) {
#ifdef _WIN32
    typedef BOOL (WINAPI *SetDpiAwareFn)(void);
    HDC   screen;
    float maxScale;
    SetDpiAwareFn setDpiAware = (SetDpiAwareFn)
        GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware");

    if (setDpiAware == NULL) return;
    setDpiAware();

    screen  = GetDC(NULL);
    uiScale = GetDeviceCaps(screen, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, screen);

    /* no maximo ~85% da altura da tela */
    maxScale = GetSystemMetrics(SM_CYSCREEN) * 0.85f / WIN_HEIGHT;
    if (uiScale > maxScale) uiScale = maxScale;
    if (uiScale < 1.0f)     uiScale = 1.0f;
#endif
    winW = (int)(WIN_WIDTH  * uiScale + 0.5f);
    winH = (int)(WIN_HEIGHT * uiScale + 0.5f);
}

void init(void) {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_WIDTH, 0, WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    srand((unsigned int)time(NULL));
    loadHighScore();
    resetGame();
    started = 0;
}

int main(int argc, char** argv) {
    setupRecordPath(argv[0]);
    setupDpiScale();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Snake - Trabalho N2 CG");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(FRAME_MS, frameTimer, 0);

    glutMainLoop();
    return 0;
}
