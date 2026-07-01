#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <queue>
#include <conio.h>
#include <windows.h>
#include <fstream> // NOVO: Para salvar o placar

using namespace std;

const int MAP_W = 30;
const int MAP_H = 20;
const int MAX_FASES = 9;
const DWORD TEMPO_MOV_INIMIGO_MS = 450;

struct Vec2 {
    int x;
    int y;
};

// NOVO: Adicionado telas para Dificuldade, Placar e Pause
enum Tela { MENU, CLASSES, JOGO, AJUDA, ITENS, PONTUACAO, LORE, LEVELUP, VITORIA, DERROTA, BATALHA, SAFE_ROOM, LOJA, DIFICULDADE, PLACAR, PAUSE };
enum ClasseJogador { SEM_CLASSE, GUERREIRO, MAGO, LADINO, DEUS };
enum TileTipo { CHAO, PAREDE, PORTA, ARMADILHA, SAIDA };

struct Atributos {
    int forca = 2;
    int agilidade = 2;
    int vitalidade = 2;
    int armadura = 1;
};

struct Jogador {
    Vec2 pos{1, 1};
    int vida = 100;
    int vidaMax = 100;
    int nivel = 1;
    int xp = 0;
    int xpProx = 100;
    int pontosAtributo = 0;
    int chaves = 0;
    int pocao = 0;
    int score = 0;
    int movimentos = 0;
    int dinheiro = 0;
    int armaDur = 30;
    int armaDurMax = 30;
    bool escudo = false;
    bool imuneArmadilha = false;
    ClasseJogador classe = SEM_CLASSE;
    string nomeClasse = "Sem classe";
    string simbolo = "🙂";
    Atributos atr;

    // NOVO: Controle de tempo, visual e BOT
    time_t tempoInicio = 0;
    bool visualAlterado = false;
    bool botAtivo = false;
};

struct Inimigo {
    Vec2 pos{0, 0};
    int vida = 1;
    int vidaMax = 1;
    int dano = 1;
    bool persegue = false;
    bool boss = false;
};

struct Item {
    Vec2 pos{0, 0};
    // NOVO: 0 pocao, 1 chave, 2 escudo, 3 XP, 4 ouro, 5 poçao mutante, 6 apito companheiro
    int tipo = 0;
    bool ativo = true;
};

struct PlacarRegistro {
    string nome;
    int score;
    long tempo;
};

TileTipo mapa[MAP_H][MAP_W];
bool visto[MAP_H][MAP_W];
vector<Inimigo> inimigos;
vector<Item> itens;
Jogador player;
Tela tela = MENU;
int nivelAtual = 1;
bool bossDerrotado = false;
bool chaveLiberada = false;
int inimigoBatalha = -1;
string mensagem = "";
string textoBatalha = "";
Vec2 vendedor{15, 10};

// NOVO: Variáveis globais para novas mecânicas
int dificuldadeJogo = 1; // 0 = Facil, 1 = Normal, 2 = Dificil
bool temCompanheiro = false;
Vec2 posCompanheiro = {1, 1};
bool faseBonusAtiva = false;
Vec2 ultimaPosBot{-1, -1}; // evita o bot ficar indo e voltando no mesmo lugar
int botParadoTicks = 0;     // conta quantas vezes o bot tentou andar e nao conseguiu

// Prototipos de funções que chamam umas as outras
void AcaoBatalha(int opcao);
void TentarMoverJogador(int dx, int dy);
void InteragirSafeRoom();
void ComprarLoja(int op);
void RemoverBlocosVaziosCercados();
void AbrirCorredoresSeguros();
bool CelulaLivreParaItem(int x, int y);
int InimigoMaisProximoNoRange(int range);

// NOVO: Sons do sistema
void TocarSom(int evento) {
    if (evento == 1) Beep(500, 100); // Pegar item
    else if (evento == 2) Beep(300, 150); // Dano / Erro
    else if (evento == 3) Beep(700, 100); // Ataque
    else if (evento == 4) Beep(900, 200); // Vitória / Level Up
}

// NOVO: Sistema de Salvar/Ler Placar
void SalvarPlacarFinal() {
    long tempoFinal = time(nullptr) - player.tempoInicio;
    // Bônus de tempo: quanto mais rápido, mais pontos
    if (tempoFinal < 600) player.score += (600 - tempoFinal) * 2;
    // Bônus dificuldade
    if (dificuldadeJogo == 2) player.score = player.score * 1.5;
    else if (dificuldadeJogo == 0) player.score = player.score * 0.7;

    ofstream arquivo("placar.txt", ios::app);
    if (arquivo.is_open()) {
        arquivo << player.nomeClasse << " " << player.score << " " << tempoFinal << "\n";
        arquivo.close();
    }
}

void MostrarPlacarLideres() {
    ifstream arquivo("placar.txt");
    vector<PlacarRegistro> registros;
    string nome; int score; long tempo;

    if (arquivo.is_open()) {
        while (arquivo >> nome >> score >> tempo) {
            registros.push_back({nome, score, tempo});
        }
        arquivo.close();
    }

    // Ordenar pelo maior score
    sort(registros.begin(), registros.end(), [](const PlacarRegistro& a, const PlacarRegistro& b) {
        return a.score > b.score;
    });

    cout << "🏆 PLACAR DE LIDERES (Top 10) 🏆\n\n";
    if (registros.empty()) {
        cout << "Nenhum registro encontrado ainda.\n";
    } else {
        cout << "CLASSE\t\tSCORE\tTEMPO (s)\n";
        cout << "-------------------------------------\n";
        for (int i = 0; i < min(10, (int)registros.size()); i++) {
            cout << registros[i].nome << "\t" << registros[i].score << "\t" << registros[i].tempo << "\n";
        }
    }
}

void LimparTela() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD inicio = {0, 0};
    SetConsoleCursorPosition(hOut, inicio);
}

void LimparTelaCompleta() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD escritos;
    DWORD tamanho;
    COORD inicio = {0, 0};

    if (!GetConsoleScreenBufferInfo(hOut, &csbi)) {
        system("cls");
        return;
    }

    tamanho = csbi.dwSize.X * csbi.dwSize.Y;
    FillConsoleOutputCharacter(hOut, ' ', tamanho, inicio, &escritos);
    FillConsoleOutputAttribute(hOut, csbi.wAttributes, tamanho, inicio, &escritos);
    SetConsoleCursorPosition(hOut, inicio);
}

void VoltarMenuLimpo() {
    LimparTelaCompleta();
    mensagem = "";
    textoBatalha = "";
    tela = MENU;
}

void LimparFimLinha() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;

    if (!GetConsoleScreenBufferInfo(hOut, &csbi)) {
        cout << "\n";
        return;
    }

    DWORD escritos;
    int faltam = csbi.dwSize.X - csbi.dwCursorPosition.X;
    if (faltam > 0) {
        FillConsoleOutputCharacter(hOut, ' ', faltam, csbi.dwCursorPosition, &escritos);
        FillConsoleOutputAttribute(hOut, csbi.wAttributes, faltam, csbi.dwCursorPosition, &escritos);
    }
}

void ConfigurarConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    GetConsoleMode(hOut, &modo);
    modo |= ENABLE_PROCESSED_OUTPUT | ENABLE_WRAP_AT_EOL_OUTPUT;
    SetConsoleMode(hOut, modo);

    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hOut, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(hOut, &cursorInfo);
}

int DistManhattan(Vec2 a, Vec2 b) {
    return abs(a.x - b.x) + abs(a.y - b.y);
}

bool DentroMapa(int x, int y) {
    return x >= 0 && y >= 0 && x < MAP_W && y < MAP_H;
}

bool Bloqueia(TileTipo t) {
    return t == PAREDE || t == PORTA;
}

bool BordaMapa(int x, int y) {
    return x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1;
}


void RemoverBlocosVaziosCercados() {
    // Remove blocos vazios completamente cercados por 4 paredes sólidas.
    // Isso evita aquele quadrado vazio preso no lado direito do mapa.
    vector<Vec2> buracos;

    for (int y = 1; y < MAP_H - 1; y++) {
        for (int x = 1; x < MAP_W - 1; x++) {
            if (mapa[y][x] != CHAO) continue;

            bool fechado = mapa[y - 1][x] == PAREDE &&
                           mapa[y + 1][x] == PAREDE &&
                           mapa[y][x - 1] == PAREDE &&
                           mapa[y][x + 1] == PAREDE;

            if (fechado) buracos.push_back({x, y});
        }
    }

    for (const Vec2 &b : buracos) {
        mapa[b.y][b.x] = PAREDE;
    }
}

void AbrirCorredoresSeguros() {
    // Abre alguns espaços/corredores fixos no mapa para evitar inimigos presos
    // atrás de paredes sólidas ou salas sem saída.
    int linhasSeguras[3] = {4, 9, 14};
    int colunasSeguras[3] = {7, 15, 23};

    for (int y : linhasSeguras) {
        if (y <= 0 || y >= MAP_H - 1) continue;
        for (int x = 1; x < MAP_W - 1; x++) {
            mapa[y][x] = CHAO;
        }
    }

    for (int x : colunasSeguras) {
        if (x <= 0 || x >= MAP_W - 1) continue;
        for (int y = 1; y < MAP_H - 1; y++) {
            mapa[y][x] = CHAO;
        }
    }

    // Garante que a região inicial e a região da saída continuem acessíveis.
    for (int y = 1; y <= 3; y++)
        for (int x = 1; x <= 3; x++)
            mapa[y][x] = CHAO;

    for (int y = MAP_H - 4; y < MAP_H - 1; y++)
        for (int x = MAP_W - 5; x < MAP_W - 1; x++)
            mapa[y][x] = CHAO;
}

bool FaseComBoss(int nivel) {
    return nivel % 3 == 0;
}

string NomeBossAtual() {
    if (nivelAtual == 3) return "Riff Vale";
    if (nivelAtual == 6) return "Melodia Vale";
    if (nivelAtual == 9) return "Maestro Noctis";
    return "Guardiao da Cripta";
}

string ParentescoBossAtual() {
    if (nivelAtual == 3) return "seu irmao";
    if (nivelAtual == 6) return "sua mae";
    if (nivelAtual == 9) return "seu pai";
    return "um guardiao";
}

void SetMensagem(const string& txt) {
    mensagem = txt;
}

string NomeClasse(ClasseJogador c) {
    if (c == GUERREIRO) return "Guerreiro";
    if (c == MAGO) return "Mago";
    if (c == LADINO) return "Ladino";
    if (c == DEUS) return "Modo Deus";
    return "Sem classe";
}

void RevelarMapa() {
    int raio = 2;
    for (int y = player.pos.y - raio; y <= player.pos.y + raio; y++) {
        for (int x = player.pos.x - raio; x <= player.pos.x + raio; x++) {
            if (DentroMapa(x, y) && abs(x - player.pos.x) + abs(y - player.pos.y) <= raio + 1) {
                visto[y][x] = true;
            }
        }
    }
}

void AplicarClasse(ClasseJogador c) {
    player.classe = c;
    player.nomeClasse = NomeClasse(c);
    player.visualAlterado = false; // Reset de visual

    if (c == GUERREIRO) {
        player.simbolo = "⚔️";
        player.vidaMax = 150;
        player.vida = player.vidaMax;
        player.atr.forca = 3;
        player.atr.agilidade = 2;
        player.atr.vitalidade = 4;
        player.atr.armadura = 3;
        player.escudo = true;
        player.armaDurMax = 34;
    } else if (c == MAGO) {
        player.simbolo = "🔮";
        player.vidaMax = 100;
        player.vida = player.vidaMax;
        player.atr.forca = 5;
        player.atr.agilidade = 2;
        player.atr.vitalidade = 1;
        player.atr.armadura = 1;
        player.armaDurMax = 26;
    } else if (c == LADINO) {
        player.simbolo = "🗡️";
        player.vidaMax = 115;
        player.vida = player.vidaMax;
        player.atr.forca = 4;
        player.atr.agilidade = 4;
        player.atr.vitalidade = 2;
        player.atr.armadura = 1;
        player.imuneArmadilha = true;
        player.armaDurMax = 30;
    } else if (c == DEUS) {
        player.simbolo = "🖐️";
        player.vidaMax = 400;
        player.vida = player.vidaMax;
        player.atr.forca = 60;
        player.atr.agilidade = 25;
        player.atr.vitalidade = 50;
        player.atr.armadura = 40;
        player.escudo = true;
        player.imuneArmadilha = true;
        player.dinheiro = 500;
        player.pocao = 9;
        player.armaDurMax = 100;
    }
    player.armaDur = player.armaDurMax;
}

void GerarSafeRoom() {
    inimigos.clear();
    itens.clear();
    bossDerrotado = true;
    chaveLiberada = true;
    faseBonusAtiva = false;

    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            visto[y][x] = true;
            mapa[y][x] = (x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1) ? PAREDE : CHAO;
        }
    }

    for (int x = 4; x < MAP_W - 4; x++) {
        if (x != 14 && x != 15) mapa[5][x] = PAREDE;
        if (x != 14 && x != 15) mapa[15][x] = PAREDE;
    }

    vendedor = {15, 10};
    player.pos = {3, 10};
    if (temCompanheiro) posCompanheiro = {2, 10};

    tela = SAFE_ROOM;
    SetMensagem("SAFE ROOM: va ate o vendedor 💰 e aperte E.");
}

int QuantidadeInimigosPorFase(int nivel, int dificuldade) {
    // Quantidade de inimigos comuns por fase.
    // Boss é adicionado separadamente nas fases 3, 6 e 9.
    // dificuldade: 0 = Fácil, 1 = Normal, 2 = Difícil
    int tabela[10][3] = {
        {0, 0, 0}, // índice 0 não usado
        {1, 2, 3}, // fase 1
        {2, 3, 4}, // fase 2
        {0, 1, 2}, // fase 3: boss
        {2, 3, 4}, // fase 4
        {3, 4, 5}, // fase 5
        {0, 1, 2}, // fase 6: boss
        {3, 4, 5}, // fase 7
        {4, 5, 6}, // fase 8
        {0, 0, 1}  // fase 9: boss final
    };

    if (nivel < 1) nivel = 1;
    if (nivel > MAX_FASES) nivel = MAX_FASES;
    if (dificuldade < 0) dificuldade = 0;
    if (dificuldade > 2) dificuldade = 2;

    return tabela[nivel][dificuldade];
}


void GerarMapa(int nivel) {
    inimigos.clear();
    itens.clear();
    bossDerrotado = false;
    chaveLiberada = false;
    faseBonusAtiva = false;

    // NOVO: Fases Bônus e Itens Secretos (15% de chance da fase não ser boss e ser bônus)
    if (!FaseComBoss(nivel) && (rand() % 100) < 15) {
        faseBonusAtiva = true;
    }

    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            visto[y][x] = faseBonusAtiva; // Fase bônus é revelada
            mapa[y][x] = (x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1) ? PAREDE : CHAO;
        }
    }

    if (!faseBonusAtiva) {
        for (int y = 2; y < MAP_H - 2; y += 4) {
            for (int x = 3; x < MAP_W - 3; x++) {
                if (x % 7 != 0) mapa[y][x] = PAREDE;
            }
        }
        for (int x = 5; x < MAP_W - 4; x += 8) {
            for (int y = 4; y < MAP_H - 3; y++) {
                if (y % 5 != 0) mapa[y][x] = PAREDE;
            }
        }
        int blocosLabirinto = 24 + nivel * 3;
        for (int i = 0; i < blocosLabirinto; i++) {
            int x = 2 + rand() % (MAP_W - 4);
            int y = 2 + rand() % (MAP_H - 4);

            bool areaInicial = (x <= 3 && y <= 3);
            bool areaSaida = (x >= MAP_W - 5 && y >= MAP_H - 5);

            if (mapa[y][x] == CHAO && !areaInicial && !areaSaida) {
                mapa[y][x] = PAREDE;
            }
        }

        for (int i = 0; i < 12 + nivel * 2; i++) {
            int x = 2 + rand() % (MAP_W - 4);
            int y = 2 + rand() % (MAP_H - 4);
            if (mapa[y][x] == CHAO && !(x < 4 && y < 4)) mapa[y][x] = ARMADILHA;
        }

        RemoverBlocosVaziosCercados();
        AbrirCorredoresSeguros();
        RemoverBlocosVaziosCercados();
    }

    // Garante espaco livre no inicio.
    for(int y=1; y<=3; y++) for(int x=1; x<=3; x++) mapa[y][x] = CHAO;
    player.pos = {1, 1};
    if (temCompanheiro) posCompanheiro = {1, 2};

    // Garante espaco livre perto da saida.
    for (int y = MAP_H - 4; y < MAP_H - 1; y++) {
        for (int x = MAP_W - 5; x < MAP_W - 1; x++) {
            mapa[y][x] = CHAO;
        }
    }
    mapa[MAP_H - 2][MAP_W - 2] = SAIDA;
    mapa[MAP_H - 2][MAP_W - 3] = PORTA;

    // Distribuir itens
    int numItens = faseBonusAtiva ? 15 : (7 + nivel);
    for (int i = 0; i < numItens; i++) {
        int x, y;
        do {
            x = 2 + rand() % (MAP_W - 4);
            y = 2 + rand() % (MAP_H - 4);
        } while (mapa[y][x] != CHAO);

        // NOVO: Adicionado novos itens na geração (até o tipo 6)
        // 0=Poção, 2=Escudo, 3=XP, 4=Ouro, 5=Poção Mutante(rara), 6=Apito(raro)
        int tiposSemChave[6] = {0, 2, 3, 4, 0, 4}; // Probabilidade base
        int tipoEscolhido = tiposSemChave[rand() % 6];

        if (!faseBonusAtiva && i == 0 && (rand()%100 < 10) && !player.visualAlterado) tipoEscolhido = 5; // 10% poçao mutante
        if (!faseBonusAtiva && i == 1 && (rand()%100 < 5) && !temCompanheiro) tipoEscolhido = 6; // 5% apito

        Item it;
        it.pos = {x, y};
        it.tipo = tipoEscolhido;
        itens.push_back(it);
    }

    // NOVO: Dificuldade afeta Inimigos
    // Quantidade reduzida conforme combinado:
    // F1: 1/2/3 | F2: 2/3/4 | F3: Boss + 0/1/2
    // F4: 2/3/4 | F5: 3/4/5 | F6: Boss + 0/1/2
    // F7: 3/4/5 | F8: 4/5/6 | F9: Boss + 0/0/1
    int numInimigos = QuantidadeInimigosPorFase(nivel, dificuldadeJogo);

    if (!faseBonusAtiva) {
        for (int i = 0; i < numInimigos; i++) {
            int x, y;
            do {
                x = 3 + rand() % (MAP_W - 6);
                y = 3 + rand() % (MAP_H - 6);
            } while (mapa[y][x] != CHAO || DistManhattan({x, y}, player.pos) < 6);

            Inimigo e;
            e.pos = {x, y};
            // Modificador de atributos por dificuldade
            int bonusVidaDif = (dificuldadeJogo == 2) ? 20 : (dificuldadeJogo == 0 ? -10 : 0);
            int bonusDanoDif = (dificuldadeJogo == 2) ? 3 : (dificuldadeJogo == 0 ? -2 : 0);

            e.vidaMax = max(10, 40 + nivel * 9 + bonusVidaDif);
            e.vida = e.vidaMax;
            e.dano = max(2, 7 + nivel * 2 + bonusDanoDif);
            e.persegue = true;
            e.boss = false;
            inimigos.push_back(e);
        }

        if (FaseComBoss(nivel)) {
            Inimigo b;
            b.pos = {MAP_W - 5, MAP_H - 5};
            b.vidaMax = 120 + nivel * 40 + (dificuldadeJogo * 30);
            b.vida = b.vidaMax;
            b.dano = 12 + nivel * 3 + (dificuldadeJogo * 4);
            b.persegue = true;
            b.boss = true;
            inimigos.push_back(b);
        }
    } else {
        // Se for fase bônus, a chave já nasce solta no mapa.
        chaveLiberada = true;
        Item chave;
        chave.pos = {MAP_W / 2, MAP_H / 2};
        chave.tipo = 1;
        chave.ativo = true;
        itens.push_back(chave);
    }

    RevelarMapa();
}

void NovoJogo(ClasseJogador classeEscolhida) {
    player = Jogador();
    player.tempoInicio = time(nullptr); // NOVO: Inicia tempo do jogo
    temCompanheiro = false;
    AplicarClasse(classeEscolhida);
    nivelAtual = 1;
    GerarMapa(nivelAtual);
    tela = JOGO;
    SetMensagem("Armon Vale entrou na Cripta Perdida como " + player.nomeClasse + ".");
}

void ColocarApitoDemoPertoDoPlayer() {
    // Garante o apito do companheiro perto do jogador, principalmente para demonstracao no modo 9.
    int ax = player.pos.x + 1;
    int ay = player.pos.y;

    if (!DentroMapa(ax, ay) || Bloqueia(mapa[ay][ax])) {
        ax = player.pos.x;
        ay = player.pos.y + 1;
    }

    // Forca uma celula livre perto do player, sem quebrar borda.
    if (DentroMapa(ax, ay) && !BordaMapa(ax, ay)) {
        mapa[ay][ax] = CHAO;
        visto[ay][ax] = true;

        // Remove item antigo no mesmo lugar para o apito aparecer com certeza.
        for (Item &it : itens) {
            if (it.ativo && it.pos.x == ax && it.pos.y == ay) it.ativo = false;
        }

        Item apito;
        apito.pos = {ax, ay};
        apito.tipo = 6;
        apito.ativo = true;
        itens.push_back(apito);
    }
}

void NovoJogoModo9Demo() {
    player = Jogador();
    player.tempoInicio = time(nullptr);
    AplicarClasse(DEUS);
    temCompanheiro = false;
    nivelAtual = 1; // modo 9 agora começa na fase 1 para demonstrar o apito perto do jogador
    GerarMapa(nivelAtual);
    ColocarApitoDemoPertoDoPlayer();
    tela = JOGO;
    SetMensagem("Modo teste secreto: apito 🦴 apareceu perto de voce. Ligue o bot para ele buscar primeiro.");
}

void NovoJogoFaseFinalTeste() {
    player = Jogador();
    player.tempoInicio = time(nullptr);
    AplicarClasse(DEUS);
    temCompanheiro = false;
    nivelAtual = MAX_FASES;
    GerarMapa(nivelAtual);
    tela = JOGO;
    SetMensagem("Modo teste secreto: fase final liberada.");
}

bool ExisteInimigoEm(int x, int y) {
    for (const Inimigo &e : inimigos) {
        if (e.vida > 0 && e.pos.x == x && e.pos.y == y) return true;
    }
    return false;
}

bool CelulaLivreParaItem(int x, int y) {
    if (!DentroMapa(x, y)) return false;
    if (mapa[y][x] != CHAO) return false;
    if (player.pos.x == x && player.pos.y == y) return false;
    if (ExisteInimigoEm(x, y)) return false;
    for (const Item &it : itens) {
        if (it.ativo && it.pos.x == x && it.pos.y == y) return false;
    }
    return true;
}

int IndiceInimigoEm(int x, int y) {
    for (int i = 0; i < (int)inimigos.size(); i++) {
        if (inimigos[i].vida > 0 && inimigos[i].pos.x == x && inimigos[i].pos.y == y) return i;
    }
    return -1;
}

int InimigoMaisProximoNoRange(int range) {
    int melhorIdx = -1;
    int melhorDist = range + 1;

    for (int i = 0; i < (int)inimigos.size(); i++) {
        if (inimigos[i].vida <= 0) continue;
        int d = DistManhattan(player.pos, inimigos[i].pos);
        if (d <= range && d < melhorDist) {
            melhorDist = d;
            melhorIdx = i;
        }
    }

    return melhorIdx;
}

int ItemEm(int x, int y) {
    for (int i = 0; i < (int)itens.size(); i++) {
        if (itens[i].ativo && itens[i].pos.x == x && itens[i].pos.y == y) return i;
    }
    return -1;
}

bool PosicaoLivreParaInimigo(int x, int y) {
    if (!DentroMapa(x, y)) return false;
    if (Bloqueia(mapa[y][x])) return false;
    if (x == player.pos.x && y == player.pos.y) return false;
    if (ExisteInimigoEm(x, y)) return false;
    return true;
}

void ColetarItens() {
    int idx = ItemEm(player.pos.x, player.pos.y);
    if (idx == -1) return;

    Item &it = itens[idx];
    it.ativo = false;
    player.score += 60;
    TocarSom(1); // Som de item

    if (it.tipo == 0) {
        player.pocao++;
        SetMensagem("Pocao 🧪 coletada! Use na batalha para curar.");
    } else if (it.tipo == 1) {
        player.chaves++;
        SetMensagem("Chave 🔑 coletada! A saida pode ser liberada.");
    } else if (it.tipo == 2) {
        player.escudo = true;
        SetMensagem("Escudo 🛡️ equipado! O proximo dano sera reduzido.");
    } else if (it.tipo == 3) {
        player.xp += 20;
        SetMensagem("Cristal de XP ✨ coletado!");
    } else if (it.tipo == 4) {
        player.dinheiro += 35;
        SetMensagem("Ouro 💰 coletado! +35 moedas.");
    } else if (it.tipo == 5) { // NOVO: Alterar Visual e Bônus
        player.visualAlterado = true;
        player.simbolo = "👹";
        player.atr.forca += 5;
        SetMensagem("Pocao Mutante 👹 consumida! Visual alterado e +5 FORÇA.");
    } else if (it.tipo == 6) { // NOVO: Companheiro
        temCompanheiro = true;
        posCompanheiro = {player.pos.x - 1, player.pos.y};
        SetMensagem("Apito do Companheiro 🐶! Um aliado vai te seguir e atacar.");
    }
}

void AbrirPortas() {
    for (int y = player.pos.y - 1; y <= player.pos.y + 1; y++) {
        for (int x = player.pos.x - 1; x <= player.pos.x + 1; x++) {
            if (DentroMapa(x, y) && mapa[y][x] == PORTA && player.chaves > 0) {
                mapa[y][x] = CHAO;
                player.score += 120;
                SetMensagem("Porta 🚪 aberta. A chave sera usada na saida.");
            }
        }
    }
}

bool TodosInimigosMortos() {
    for (const Inimigo &e : inimigos) {
        if (e.vida > 0) return false;
    }
    return true;
}

void SpawnarChave() {
    int x = -1, y = -1;
    for (int raio = 1; raio <= 8 && x == -1; raio++) {
        for (int dy = -raio; dy <= raio && x == -1; dy++) {
            for (int dx = -raio; dx <= raio; dx++) {
                int tx = player.pos.x + dx;
                int ty = player.pos.y + dy;
                if (abs(dx) + abs(dy) > raio) continue;
                if (DentroMapa(tx, ty) && visto[ty][tx] && CelulaLivreParaItem(tx, ty)) {
                    x = tx; y = ty; break;
                }
            }
        }
    }
    if (x == -1) {
        for (int ty = 1; ty < MAP_H - 1 && x == -1; ty++)
            for (int tx = 1; tx < MAP_W - 1; tx++)
                if (visto[ty][tx] && CelulaLivreParaItem(tx, ty)) { x = tx; y = ty; break; }
    }
    if (x == -1) {
        for (int ty = 1; ty < MAP_H - 1 && x == -1; ty++)
            for (int tx = 1; tx < MAP_W - 1; tx++)
                if (CelulaLivreParaItem(tx, ty)) { x = tx; y = ty; break; }
    }
    if (x == -1) return;

    Item chave;
    chave.pos = {x, y};
    chave.tipo = 1;
    chave.ativo = true;
    itens.push_back(chave);
    visto[y][x] = true;
}

void GanharXP(int valor) {
    player.xp += valor;
    while (player.xp >= player.xpProx) {
        player.xp -= player.xpProx;
        player.nivel++;
        player.pontosAtributo += 1;
        player.xpProx += 60 + player.nivel * 15;
        player.vidaMax += 6;
        player.vida += 12;
        if (player.vida > player.vidaMax) player.vida = player.vidaMax;
        TocarSom(4); // Som level up
        tela = LEVELUP;
    }
}

void AplicarBonusBoss() {
    if (nivelAtual == 3) {
        player.vidaMax += 10;
        player.vida = min(player.vidaMax, player.vida + 10);
        SetMensagem("Bonus do boss: +10 de vida maxima.");
    } else if (nivelAtual == 6) {
        player.atr.armadura += 1;
        SetMensagem("Bonus do boss: +1 de armadura.");
    } else if (nivelAtual == 9) {
        player.atr.forca += 1;
        SetMensagem("Artefato final obtido: +1 de forca.");
    }
}

void EncerrarBatalha(bool venceu) {
    if (venceu && inimigoBatalha >= 0 && inimigoBatalha < (int)inimigos.size()) {
        Inimigo &e = inimigos[inimigoBatalha];
        e.vida = 0;
        int recompensa = e.boss ? 90 + nivelAtual * 10 : 10 + nivelAtual * 3;
        player.dinheiro += recompensa;
        player.score += e.boss ? 700 : 150;
        GanharXP(e.boss ? 90 + nivelAtual * 8 : 25 + nivelAtual * 3);

        if (e.boss) {
            bossDerrotado = true;

            // Garante que a chave sempre apareça após derrotar um boss.
            if (!chaveLiberada) {
                SpawnarChave();
                chaveLiberada = true;
            }

            if (nivelAtual == MAX_FASES) {
                SalvarPlacarFinal();
                tela = VITORIA;
                return;
            }

            AplicarBonusBoss();
            SetMensagem(NomeBossAtual() + " foi derrotado! A chave apareceu! 💀 SAFE ROOM liberada.");
            TocarSom(4);
        } else {
            SetMensagem("Inimigo derrotado! +" + to_string(recompensa) + " moedas.");
        }
    }
    inimigoBatalha = -1;
    textoBatalha = "";
    if (player.vida <= 0) { SalvarPlacarFinal(); tela = DERROTA; }
    else if (tela != LEVELUP) tela = JOGO;
}

void TurnoInimigo() {
    if (inimigoBatalha < 0 || inimigoBatalha >= (int)inimigos.size()) return;
    Inimigo &e = inimigos[inimigoBatalha];
    if (e.vida <= 0) return;

    int dano = max(1, e.dano - player.atr.armadura * 2);
    int esquiva = player.atr.agilidade * 3;
    // NOVO: Dificuldade afeta esquiva (Fácil = +10%, Difícil = -10%)
    if (dificuldadeJogo == 0) esquiva += 10;
    else if (dificuldadeJogo == 2) esquiva -= 10;

    if ((rand() % 100) < esquiva) {
        textoBatalha += " Voce esquivou do contra-ataque!";
        return;
    }

    if (player.escudo) {
        dano /= 2;
        player.escudo = false;
        textoBatalha += " Seu escudo reduziu o dano.";
    }

    player.vida -= dano;
    TocarSom(2); // Som de Dano
    textoBatalha += " Inimigo causou " + to_string(dano) + " de dano.";
    if (player.vida <= 0) { SalvarPlacarFinal(); tela = DERROTA; }
}

void AcaoBatalha(int opcao) {
    if (inimigoBatalha < 0 || inimigoBatalha >= (int)inimigos.size()) {
        tela = JOGO;
        return;
    }

    Inimigo &e = inimigos[inimigoBatalha];

    if (opcao == 1) {
        int danoBase = 8;
        if (player.classe == GUERREIRO) danoBase = 9;
        else if (player.classe == MAGO) danoBase = 13;
        else if (player.classe == LADINO) danoBase = 10;

        int dano = danoBase + (player.atr.forca * 3) / 2 + player.nivel;
        if (player.armaDur <= player.armaDurMax / 3) dano = dano * 70 / 100;

        bool criticoArcano = false;
        if (player.classe == MAGO && (rand() % 100) < 20) {
            dano = dano * 3 / 2;
            criticoArcano = true;
        }

        int acerto = 70 + player.atr.agilidade * 4;
        if (player.armaDur > 0) player.armaDur--;

        if ((rand() % 100) < acerto) {
            e.vida -= dano;
            player.score += 25;
            TocarSom(3); // Som Ataque
            textoBatalha = criticoArcano ? "Passiva do Mago ativou! Dano arcano: " : "Voce atacou e causou ";
            textoBatalha += to_string(dano) + " de dano.";
            if (e.vida <= 0) {
                EncerrarBatalha(true);
                return;
            }
        } else {
            textoBatalha = "Voce atacou, mas errou!";
        }
        TurnoInimigo();
    } else if (opcao == 2) {
        if (player.pocao > 0) {
            player.pocao--;
            int cura = 45 + player.atr.vitalidade * 5;
            player.vida = min(player.vidaMax, player.vida + cura);
            textoBatalha = "Voce usou uma pocao e recuperou vida.";
            TurnoInimigo();
        } else if (!player.escudo) {
            player.escudo = true;
            textoBatalha = "Sem pocoes. Voce preparou um escudo defensivo.";
            TurnoInimigo();
        } else {
            textoBatalha = "Voce nao tem itens de cura disponiveis.";
        }
    } else if (opcao == 3) {
        if (e.boss) {
            textoBatalha = "Nao da para fugir do chefe!";
            TurnoInimigo();
        } else {
            int chance = 45 + player.atr.agilidade * 5;
            if ((rand() % 100) < chance) {
                SetMensagem("Voce fugiu da batalha.");
                inimigoBatalha = -1;
                textoBatalha = "";
                tela = JOGO;
            } else {
                textoBatalha = "Falha ao fugir!";
                TurnoInimigo();
            }
        }
    }
}

void IniciarBatalha(int idx) {
    if (idx < 0 || idx >= (int)inimigos.size()) return;
    if (inimigos[idx].vida <= 0) return;
    inimigoBatalha = idx;
    tela = BATALHA;
    textoBatalha = inimigos[idx].boss ? (NomeBossAtual() + ", " + ParentescoBossAtual() + ", apareceu! Escolha sua acao.") : "Um inimigo apareceu! Escolha sua acao.";
}

Vec2 MelhorPassoPerseguicao(const Inimigo &e) {
    Vec2 opcoes[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int i = 0; i < 4; i++) {
        int j = rand() % 4;
        Vec2 temp = opcoes[i]; opcoes[i] = opcoes[j]; opcoes[j] = temp;
    }
    Vec2 melhor = {0, 0};
    int melhorDist = DistManhattan(e.pos, player.pos);
    for (int i = 0; i < 4; i++) {
        int nx = e.pos.x + opcoes[i].x;
        int ny = e.pos.y + opcoes[i].y;
        if (!PosicaoLivreParaInimigo(nx, ny)) continue;
        int novaDist = DistManhattan({nx, ny}, player.pos);
        if (novaDist < melhorDist) { melhorDist = novaDist; melhor = opcoes[i]; }
    }
    return melhor;
}

Vec2 PassoAleatorioInimigo(const Inimigo &e) {
    Vec2 opcoes[4] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int tent = 0; tent < 8; tent++) {
        int r = rand() % 4;
        int nx = e.pos.x + opcoes[r].x; int ny = e.pos.y + opcoes[r].y;
        if (PosicaoLivreParaInimigo(nx, ny)) return opcoes[r];
    }
    return {0, 0};
}

bool PosicaoLivreParaCompanheiro(int x, int y) {
    if (!DentroMapa(x, y)) return false;
    if (Bloqueia(mapa[y][x])) return false;
    if (x == player.pos.x && y == player.pos.y) return false;
    if (ExisteInimigoEm(x, y)) return false;
    if (tela == SAFE_ROOM && x == vendedor.x && y == vendedor.y) return false;
    return true;
}

void AtualizarCompanheiro() {
    if (!temCompanheiro || tela != JOGO) return;

    auto TeleportarCompanheiroPerto = [&]() {
        // Se o companheiro ficou longe ou preso, ele "aparece" perto do jogador.
        // Isso evita ele ficar perdido do outro lado do mapa.
        Vec2 dirs[8] = {
            {1,0}, {-1,0}, {0,1}, {0,-1},
            {1,1}, {1,-1}, {-1,1}, {-1,-1}
        };

        for (Vec2 d : dirs) {
            int nx = player.pos.x + d.x;
            int ny = player.pos.y + d.y;
            if (PosicaoLivreParaCompanheiro(nx, ny)) {
                posCompanheiro = {nx, ny};
                return true;
            }
        }
        return false;
    };

    // Se estiver muito longe, teleporta para perto do jogador.
    if (DistManhattan(posCompanheiro, player.pos) > 6) {
        TeleportarCompanheiroPerto();
        return;
    }

    // Se estiver em cima do jogador por algum motivo, reposiciona.
    if (posCompanheiro.x == player.pos.x && posCompanheiro.y == player.pos.y) {
        TeleportarCompanheiroPerto();
        return;
    }

    // Companheiro morde inimigo adjacente a ele.
    for (Inimigo &e : inimigos) {
        if (e.vida > 0 && DistManhattan(posCompanheiro, e.pos) <= 1) {
            int danoCompanheiro = 8 + player.nivel * 2;
            e.vida -= danoCompanheiro;
            SetMensagem("O seu companheiro 🐶 mordeu o inimigo e causou " + to_string(danoCompanheiro) + " de dano!");
            if (e.vida <= 0) player.score += 50;
            return;
        }
    }

    // Segue o jogador sem atravessar paredes, inimigos ou o proprio player.
    if (DistManhattan(posCompanheiro, player.pos) > 2) {
        Vec2 dirs[4] = {{1,0},{-1,0},{0,1},{0,-1}};
        Vec2 melhor = {0, 0};
        int melhorDist = DistManhattan(posCompanheiro, player.pos);

        for (Vec2 d : dirs) {
            int nx = posCompanheiro.x + d.x;
            int ny = posCompanheiro.y + d.y;
            if (!PosicaoLivreParaCompanheiro(nx, ny)) continue;
            int novaDist = DistManhattan({nx, ny}, player.pos);
            if (novaDist < melhorDist) {
                melhorDist = novaDist;
                melhor = d;
            }
        }

        if (melhor.x != 0 || melhor.y != 0) {
            posCompanheiro.x += melhor.x;
            posCompanheiro.y += melhor.y;
        } else {
            // Se ele esta perto, mas totalmente travado, reposiciona tambem.
            TeleportarCompanheiroPerto();
        }
    }
}

void AtualizarInimigos() {
    for (int i = 0; i < (int)inimigos.size(); i++) {
        Inimigo &e = inimigos[i];
        if (e.vida <= 0) continue;

        if (DistManhattan(e.pos, player.pos) <= 1) {
            IniciarBatalha(i);
            return;
        }

        // NOVO: Inimigos destroem itens no chao
        int itemChao = ItemEm(e.pos.x, e.pos.y);
        if (itemChao != -1 && itens[itemChao].tipo != 1) { // Só não destrói a chave
            itens[itemChao].ativo = false;
        }

        Vec2 passo = {0, 0};
        int distancia = DistManhattan(e.pos, player.pos);

        if (e.boss || distancia <= 12) passo = MelhorPassoPerseguicao(e);
        if (passo.x == 0 && passo.y == 0) passo = PassoAleatorioInimigo(e);

        int nx = e.pos.x + passo.x;
        int ny = e.pos.y + passo.y;

        if (PosicaoLivreParaInimigo(nx, ny)) e.pos = {nx, ny};

        if (DistManhattan(e.pos, player.pos) <= 1) {
            IniciarBatalha(i);
            return;
        }
    }

    AtualizarCompanheiro();
}

bool CelulaAndavelBot(int x, int y) {
    if (!DentroMapa(x, y)) return false;
    if (Bloqueia(mapa[y][x])) return false;
    if (tela == SAFE_ROOM && x == vendedor.x && y == vendedor.y) return false;
    if (ExisteInimigoEm(x, y)) return false;
    return true;
}

Vec2 PrimeiroPassoAte(Vec2 inicio, Vec2 alvo) {
    Vec2 nenhum = {0, 0};
    if (!DentroMapa(alvo.x, alvo.y)) return nenhum;
    if (inicio.x == alvo.x && inicio.y == alvo.y) return nenhum;

    bool visitado[MAP_H][MAP_W] = {};
    Vec2 anterior[MAP_H][MAP_W];
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) anterior[y][x] = {-1, -1};
    }

    queue<Vec2> fila;
    fila.push(inicio);
    visitado[inicio.y][inicio.x] = true;

    int dirs[4][2] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
    bool achou = false;

    while (!fila.empty()) {
        Vec2 atual = fila.front();
        fila.pop();

        if (atual.x == alvo.x && atual.y == alvo.y) {
            achou = true;
            break;
        }

        for (auto &d : dirs) {
            int nx = atual.x + d[0];
            int ny = atual.y + d[1];
            if (!DentroMapa(nx, ny) || visitado[ny][nx]) continue;
            if (!CelulaAndavelBot(nx, ny)) continue;

            visitado[ny][nx] = true;
            anterior[ny][nx] = atual;
            fila.push({nx, ny});
        }
    }

    if (!achou) return nenhum;

    Vec2 passo = alvo;
    while (!(anterior[passo.y][passo.x].x == inicio.x && anterior[passo.y][passo.x].y == inicio.y)) {
        passo = anterior[passo.y][passo.x];
        if (passo.x == -1 || passo.y == -1) return nenhum;
    }

    return {passo.x - inicio.x, passo.y - inicio.y};
}

bool AlvoAlcancavelBot(Vec2 alvo) {
    if (alvo.x == -1 || alvo.y == -1) return false;
    if (player.pos.x == alvo.x && player.pos.y == alvo.y) return true;
    Vec2 passo = PrimeiroPassoAte(player.pos, alvo);
    return passo.x != 0 || passo.y != 0;
}

Vec2 EscolherAlvoBot() {
    // 1) Se ja tem chave, a prioridade absoluta e ir para a saida.
    Vec2 saida = {MAP_W - 2, MAP_H - 2};
    if (player.chaves > 0 && AlvoAlcancavelBot(saida)) return saida;

    // 2) Para demonstracao: se ainda nao tem companheiro, o bot prioriza o apito.
    if (!temCompanheiro) {
        for (const Item &it : itens) {
            if (it.ativo && it.tipo == 6 && AlvoAlcancavelBot(it.pos)) return it.pos;
        }
    }

    // 3) Se a chave ja apareceu, vai buscar a chave.
    if (chaveLiberada) {
        for (const Item &it : itens) {
            if (it.ativo && it.tipo == 1 && AlvoAlcancavelBot(it.pos)) return it.pos;
        }
    }

    // 4) Pega o item util mais perto que tenha caminho real ate ele.
    Vec2 melhorItem = {-1, -1};
    int distItem = 999;
    for (const Item &it : itens) {
        if (!it.ativo || it.tipo == 1) continue;
        int d = DistManhattan(player.pos, it.pos);
        if (d < distItem && d <= 10 && AlvoAlcancavelBot(it.pos)) {
            distItem = d;
            melhorItem = it.pos;
        }
    }
    if (melhorItem.x != -1) return melhorItem;

    // 5) Caca o inimigo mais proximo usando distancia de Manhattan.
    // O alvo e uma casa livre ao lado do inimigo, para iniciar batalha sem ficar batendo nele.
    Vec2 alvo = {-1, -1};
    int melhorDist = 999;
    int dirs[4][2] = {{1,0}, {-1,0}, {0,1}, {0,-1}};

    for (const Inimigo &e : inimigos) {
        if (e.vida <= 0) continue;

        for (auto &d : dirs) {
            int ax = e.pos.x + d[0];
            int ay = e.pos.y + d[1];
            if (!CelulaAndavelBot(ax, ay)) continue;

            Vec2 candidato = {ax, ay};
            if (!AlvoAlcancavelBot(candidato)) continue;

            int dist = DistManhattan(player.pos, candidato);
            if (dist < melhorDist) {
                melhorDist = dist;
                alvo = candidato;
            }
        }
    }

    return alvo;
}

bool MovimentoSeguroBot(int dx, int dy) {
    if (dx == 0 && dy == 0) return false;
    int nx = player.pos.x + dx;
    int ny = player.pos.y + dy;
    if (!DentroMapa(nx, ny)) return false;
    if (Bloqueia(mapa[ny][nx])) return false;
    if (tela == SAFE_ROOM && nx == vendedor.x && ny == vendedor.y) return false;
    if (ExisteInimigoEm(nx, ny)) return false;
    if (mapa[ny][nx] == ARMADILHA && !player.imuneArmadilha) return false;
    return true;
}

Vec2 PassoManhattanBot(Vec2 alvo, bool evitarVoltar) {
    // Escolhe o passo que mais diminui a distancia de Manhattan.
    // Se evitarVoltar=true, ele evita voltar para a casa anterior, impedindo o vai-e-volta.
    Vec2 dirs[4] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
    Vec2 melhor = {0, 0};
    int distAtual = DistManhattan(player.pos, alvo);
    int melhorDist = distAtual;

    for (int i = 0; i < 4; i++) {
        int nx = player.pos.x + dirs[i].x;
        int ny = player.pos.y + dirs[i].y;
        if (!MovimentoSeguroBot(dirs[i].x, dirs[i].y)) continue;
        if (evitarVoltar && nx == ultimaPosBot.x && ny == ultimaPosBot.y) continue;

        int d = DistManhattan({nx, ny}, alvo);
        if (d < melhorDist) {
            melhorDist = d;
            melhor = dirs[i];
        }
    }

    return melhor;
}

Vec2 CorrigirVaiEVoltaBot(Vec2 passo, Vec2 alvo) {
    // Se o proximo passo faz o bot voltar exatamente para a casa anterior,
    // tenta trocar por um passo Manhattan que aproxime do alvo.
    if (passo.x == 0 && passo.y == 0) return passo;

    int nx = player.pos.x + passo.x;
    int ny = player.pos.y + passo.y;

    if (nx == ultimaPosBot.x && ny == ultimaPosBot.y) {
        Vec2 melhor = PassoManhattanBot(alvo, true);
        if (melhor.x != 0 || melhor.y != 0) return melhor;

        // Se nao existe passo que avance sem voltar, fica parado nesta rodada.
        // Isso e melhor do que ficar esquerda-direita infinitamente.
        return {0, 0};
    }

    return passo;
}

Vec2 PassoLivreBot(Vec2 alvo, bool evitarVoltar) {
    // Plano C: quando a busca fica presa, escolhe qualquer passo seguro.
    // Primeiro tenta reduzir Manhattan; se nao der, tenta explorar sem voltar.
    Vec2 dirs[4] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
    Vec2 melhor = {0, 0};
    int melhorDist = 99999;

    for (Vec2 d : dirs) {
        int nx = player.pos.x + d.x;
        int ny = player.pos.y + d.y;
        if (!MovimentoSeguroBot(d.x, d.y)) continue;
        if (evitarVoltar && nx == ultimaPosBot.x && ny == ultimaPosBot.y) continue;

        int dist = (alvo.x != -1 && alvo.y != -1) ? DistManhattan({nx, ny}, alvo) : 0;
        if (dist < melhorDist) {
            melhorDist = dist;
            melhor = d;
        }
    }

    if (melhor.x != 0 || melhor.y != 0) return melhor;

    // Se nao achou sem voltar, tenta qualquer direcao segura para nao ficar congelado.
    for (Vec2 d : dirs) {
        if (MovimentoSeguroBot(d.x, d.y)) return d;
    }

    return {0, 0};
}

// NOVO: Lógica Automática (BOT)
void PassoDoBot() {
    if (tela == JOGO) {
        // Se ha inimigo colado, entra na batalha imediatamente.
        int dirs[4][2] = {{1,0}, {-1,0}, {0,1}, {0,-1}};
        for (auto &d : dirs) {
            int idx = IndiceInimigoEm(player.pos.x + d[0], player.pos.y + d[1]);
            if (idx != -1) {
                botParadoTicks = 0;
                IniciarBatalha(idx);
                return;
            }
        }

        Vec2 alvo = EscolherAlvoBot();
        Vec2 passo = {0, 0};

        if (alvo.x != -1 && alvo.y != -1) {
            // Primeiro tenta caminho real pelo mapa.
            passo = PrimeiroPassoAte(player.pos, alvo);

            // Se o caminho real falhar, usa Manhattan.
            if (passo.x == 0 && passo.y == 0) {
                passo = PassoManhattanBot(alvo, true);
            }

            // Evita o vai-e-volta, mas sem congelar o bot.
            passo = CorrigirVaiEVoltaBot(passo, alvo);
        }

        // Se ainda nao achou passo, faz exploracao segura.
        // Isso resolve o problema de ficar parado sem fazer nada.
        if (passo.x == 0 && passo.y == 0) {
            botParadoTicks++;
            passo = PassoLivreBot(alvo, botParadoTicks < 3);
        }

        if (passo.x != 0 || passo.y != 0) {
            botParadoTicks = 0;
            ultimaPosBot = player.pos;
            TentarMoverJogador(passo.x, passo.y);
        } else {
            SetMensagem("Bot nao achou movimento seguro nesta rodada.");
        }
    }
    else if (tela == SAFE_ROOM) {
        // Na Safe Room, o bot anda ate ficar ao lado do vendedor e abre a loja sozinho.
        if (DistManhattan(player.pos, vendedor) <= 1) {
            botParadoTicks = 0;
            InteragirSafeRoom();
            return;
        }

        Vec2 melhorAlvo = {-1, -1};
        Vec2 candidatos[4] = {{vendedor.x + 1, vendedor.y}, {vendedor.x - 1, vendedor.y}, {vendedor.x, vendedor.y + 1}, {vendedor.x, vendedor.y - 1}};
        int melhorDist = 9999;
        for (Vec2 c : candidatos) {
            if (!CelulaAndavelBot(c.x, c.y)) continue;
            Vec2 teste = PrimeiroPassoAte(player.pos, c);
            if (teste.x == 0 && teste.y == 0) continue;
            int d = DistManhattan(player.pos, c);
            if (d < melhorDist) {
                melhorDist = d;
                melhorAlvo = c;
            }
        }

        Vec2 passo = {0, 0};
        if (melhorAlvo.x != -1) passo = PrimeiroPassoAte(player.pos, melhorAlvo);
        if (passo.x == 0 && passo.y == 0) passo = PassoLivreBot(melhorAlvo, true);

        if (passo.x != 0 || passo.y != 0) {
            ultimaPosBot = player.pos;
            TentarMoverJogador(passo.x, passo.y);
        } else {
            SetMensagem("Bot nao achou acesso ao vendedor.");
        }
    }
    else if (tela == BATALHA) {
        if (player.vida < player.vidaMax / 3 && player.pocao > 0) AcaoBatalha(2);
        else AcaoBatalha(1);
    }
}

void TentarMoverJogador(int dx, int dy) {
    int nx = player.pos.x + dx;
    int ny = player.pos.y + dy;

    int idx = IndiceInimigoEm(nx, ny);
    if (idx != -1) {
        IniciarBatalha(idx);
        return;
    }

    if (!DentroMapa(nx, ny) || Bloqueia(mapa[ny][nx])) return;

    // Fisica do vendedor: na Safe Room ele funciona como um bloco solido.
    // O jogador pode interagir perto dele com E, mas nao pode entrar em cima dele.
    if (tela == SAFE_ROOM && nx == vendedor.x && ny == vendedor.y) {
        SetMensagem("O vendedor bloqueia o caminho. Aperte E perto dele para abrir a loja.");
        return;
    }

    player.pos = {nx, ny};
    player.movimentos++;
    player.score = max(0, player.score - 1);

    if (mapa[ny][nx] == ARMADILHA) {
        if (player.imuneArmadilha) {
            mapa[ny][nx] = CHAO;
            SetMensagem("Ladino desarmou a armadilha 🕳️ sem dano.");
        } else {
            int dano = max(1, 12 + nivelAtual - player.atr.armadura);
            player.vida -= dano;
            mapa[ny][nx] = CHAO;
            player.score = max(0, player.score - 50);
            TocarSom(2);
            SetMensagem("Armadilha 🕳️ ativada! Sofreu " + to_string(dano) + " de dano.");
        }
    }

    if (mapa[ny][nx] == SAIDA) {
        if (player.chaves <= 0) {
            SetMensagem("Saida trancada. Derrote todos os inimigos e pegue a chave.");
        } else if (FaseComBoss(nivelAtual) && !bossDerrotado) {
            SetMensagem("Derrote o boss desta fase antes de sair!");
        } else if (FaseComBoss(nivelAtual) && bossDerrotado) {
            player.chaves--;
            GerarSafeRoom();
            return;
        } else if (nivelAtual < MAX_FASES) {
            player.chaves--;
            nivelAtual++;
            GerarMapa(nivelAtual);
            SetMensagem("Fase avancada! Inimigos ficaram mais fortes.");
            return;
        } else {
            player.chaves--;
            SalvarPlacarFinal();
            tela = VITORIA;
            return;
        }
    }

    ColetarItens();
    RevelarMapa();

    if (!chaveLiberada && TodosInimigosMortos()) {
        SpawnarChave();
        chaveLiberada = true;
        SetMensagem(faseBonusAtiva ? "A sala do tesouro esta segura!" : "Todos os inimigos mortos! A chave 🔑 apareceu.");
    }

    if (player.vida <= 0) { SalvarPlacarFinal(); tela = DERROTA; }
}

void InteragirSafeRoom() {
    if (DistManhattan(player.pos, vendedor) <= 1) {
        tela = LOJA;
        SetMensagem("Vendedor: escolha o que deseja comprar.");
    } else {
        SetMensagem("Chegue perto do vendedor 💰 para interagir.");
    }
}

void ComprarLoja(int op) {
    if (op == 1) {
        if (player.dinheiro >= 25) { player.dinheiro -= 25; player.pocao++; SetMensagem("Comprou uma pocao 🧪."); }
        else SetMensagem("Dinheiro insuficiente para pocao.");
    } else if (op == 2) {
        if (player.dinheiro >= 40) { player.dinheiro -= 40; player.vida = player.vidaMax; SetMensagem("Vida curada."); }
        else SetMensagem("Dinheiro insuficiente para curar.");
    } else if (op == 3) {
        if (player.dinheiro >= 35) { player.dinheiro -= 35; player.escudo = true; SetMensagem("Escudo restaurado 🛡️."); }
        else SetMensagem("Dinheiro insuficiente para escudo.");
    } else if (op == 4) {
        if (player.dinheiro >= 30) { player.dinheiro -= 30; player.armaDur = player.armaDurMax; SetMensagem("Arma restaurada."); }
        else SetMensagem("Dinheiro insuficiente.");
    } else if (op == 5) {
        if (player.dinheiro >= 60) { player.dinheiro -= 60; player.atr.forca++; player.armaDurMax += 4; player.armaDur = player.armaDurMax; SetMensagem("Melhoria comprada."); }
        else SetMensagem("Dinheiro insuficiente.");
    }
}

void SairLojaEAvancar() {
    if (nivelAtual < MAX_FASES) {
        nivelAtual++;
        GerarMapa(nivelAtual);
        tela = JOGO;
        SetMensagem("Voce saiu da SAFE ROOM. Fase avancada!");
    } else {
        SalvarPlacarFinal();
        tela = VITORIA;
    }
}

string SimboloTile(int x, int y) {
    if (BordaMapa(x, y) && mapa[y][x] == PAREDE) return "🧱";
    if (tela == JOGO && !visto[y][x]) return "  ";

    if (tela == SAFE_ROOM && x == vendedor.x && y == vendedor.y) return "💰";
    if (player.pos.x == x && player.pos.y == y) return player.simbolo;
    if (temCompanheiro && posCompanheiro.x == x && posCompanheiro.y == y) return "🐶";

    for (const Inimigo &e : inimigos) {
        if (e.vida > 0 && e.pos.x == x && e.pos.y == y) return e.boss ? "💀" : "👾";
    }

    if (mapa[y][x] == PAREDE) return "🧱";
    if (mapa[y][x] == PORTA) return "🚪";
    if (mapa[y][x] == ARMADILHA) return "🕳️";
    if (mapa[y][x] == SAIDA) return "🚩";

    int itemIdx = ItemEm(x, y);
    if (itemIdx != -1) {
        int tipo = itens[itemIdx].tipo;
        if (tipo == 0) return "🧪";
        if (tipo == 1) return "🔑";
        if (tipo == 2) return "🛡️";
        if (tipo == 3) return "✨";
        if (tipo == 4) return "💰"; // Ouro
        if (tipo == 5) return "👹"; // Poção Mutante
        if (tipo == 6) return "🦴"; // Apito
    }

    return "  ";
}

void DesenharMapaConsole() {
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            cout << SimboloTile(x, y);
        }
        LimparFimLinha();
        cout << "\n";
    }
}

void DesenharHUD() {
    // NOVO: Cálculo de tempo em tela
    long tempoJogado = player.tempoInicio == 0 ? 0 : time(nullptr) - player.tempoInicio;

    cout << "\nFase: " << nivelAtual << "/" << MAX_FASES
         << (faseBonusAtiva ? " (SALA SECRETA)" : "")
         << " | Classe: " << player.nomeClasse
         << " | HP: " << max(0,player.vida) << "/" << player.vidaMax
         << " | $: " << player.dinheiro
         << " | Chaves: " << player.chaves
         << " | Tempo: " << tempoJogado << "s";
    LimparFimLinha();
    cout << "\nXP: " << player.xp << "/" << player.xpProx
         << " | Pocoes: " << player.pocao
         << " | Arma: " << player.armaDur << "/" << player.armaDurMax
         << " | Escudo: " << (player.escudo ? "SIM" : "NAO")
         << " | Bot: " << (player.botAtivo ? "ON" : "OFF");
    LimparFimLinha();
    cout << "\nFOR " << player.atr.forca << " | AGI " << player.atr.agilidade << " | VIT " << player.atr.vitalidade
         << " | ARM " << player.atr.armadura << " | Score: " << player.score;
    LimparFimLinha();
    cout << "\n";
    cout << "\nW/A/S/D mover | E interagir | ESPACO batalha | P pausar | B bot | ESC menu";
    LimparFimLinha();
    cout << "\n";
    if (!mensagem.empty()) { cout << "\n>> " << mensagem; LimparFimLinha(); cout << "\n"; }
}

void DesenharJogo() {
    LimparTela();
    DesenharMapaConsole();
    DesenharHUD();
}

void DesenharSafeRoom() {
    // Usa apenas LimparTela() para atualizar o console sem apagar tudo.
    // Isso diminui a piscada enquanto o jogador anda na Safe Room.
    LimparTela();
    DesenharMapaConsole();
    cout << "\nSAFE ROOM | Sem inimigos | Vendedor bloqueia passagem\n";
    DesenharHUD();
}

void DesenharBatalha() {
    LimparTelaCompleta();
    if (inimigoBatalha < 0 || inimigoBatalha >= (int)inimigos.size()) return;
    Inimigo &e = inimigos[inimigoBatalha];

    cout << (e.boss ? "💀 BATALHA CONTRA O BOSS 💀\n" : "👾 BATALHA 👾\n");
    if (e.boss) cout << "Chefe: " << NomeBossAtual() << " (" << ParentescoBossAtual() << ")\n";
    cout << "\nInimigo HP: " << max(0, e.vida) << "/" << e.vidaMax << " | Dano: " << e.dano << "\n";
    cout << player.simbolo << " " << player.nomeClasse << " HP: " << max(0, player.vida) << "/" << player.vidaMax
         << " | Pocoes: " << player.pocao
         << " | Escudo: " << (player.escudo ? "SIM" : "NAO")
         << " | Arma: " << player.armaDur << "/" << player.armaDurMax << "\n";
    cout << "\n[1] Atacar\n[2] Curar / Defender\n[3] Fugir\n";
    if (!textoBatalha.empty()) cout << "\n>> " << textoBatalha << "\n";
}

void DesenharLoja() {
    LimparTelaCompleta();
    cout << "💰 SAFE ROOM - VENDEDOR 💰\n\n";
    cout << "Moedas: " << player.dinheiro << " | HP: " << player.vida << "/" << player.vidaMax
         << " | Arma: " << player.armaDur << "/" << player.armaDurMax << " | Pocoes: " << player.pocao << "\n\n";
    cout << "[1] Comprar pocao 🧪 - 25 moedas\n";
    cout << "[2] Curar toda a vida ❤️ - 40 moedas\n";
    cout << "[3] Comprar escudo 🛡️ - 35 moedas\n";
    cout << "[4] Restaurar durabilidade arma ⚔️ - 30 moedas\n";
    cout << "[5] Melhorar arma e forca 🔥 - 60 moedas\n";
    cout << "[ENTER] Sair e ir para proxima fase\n";
    if (!mensagem.empty()) cout << "\n>> " << mensagem << "\n";
}

void DesenharMenu() {
    LimparTelaCompleta();
    cout << "🏰 ROGUE DA CRIPTA PERDIDA 🏰\n\n";
    cout << "[ENTER] Escolher classe e Iniciar\n";
    cout << "[1] Como funciona\n";
    cout << "[2] Itens\n";
    cout << "[3] Pontuacao\n";
    cout << "[4] Lore\n";
    cout << "[5] Dificuldade (Atual: " << (dificuldadeJogo == 0 ? "Facil" : (dificuldadeJogo == 1 ? "Normal" : "Dificil")) << ")\n";
    cout << "[6] Placar de Lideres\n";
    cout << "[ESC] Sair\n";
}

void DesenharClasses() {
    LimparTelaCompleta();
    cout << "ESCOLHA SUA CLASSE\n\n";
    cout << "[1] ⚔️ GUERREIRO - Vida maior, armadura alta, comeca com escudo.\n";
    cout << "[2] 🔮 MAGO - Vida baixa, dano alto, passiva: critico arcano.\n";
    cout << "[3] 🗡️ LADINO - Agil, bom dano, imune a armadilhas.\n";
    cout << "\nESC volta ao menu.\n";
}

void DesenharTexto(const string& titulo, const vector<string>& linhas) {
    LimparTelaCompleta();
    cout << titulo << "\n\n";
    for (const string &l : linhas) cout << l << "\n";
    cout << "\nPressione ESC para voltar.\n";
}

void DesenharLevelUp() {
    LimparTelaCompleta();
    cout << "⭐ SUBIU DE NIVEL! ⭐\n\n";
    cout << "Pontos disponiveis: " << player.pontosAtributo << "\n\n";
    cout << "[1] Forca: aumenta dano\n";
    cout << "[2] Agilidade: aumenta acerto/esquiva\n";
    cout << "[3] Vitalidade: aumenta vida maxima\n";
    cout << "[4] Armadura: reduz dano recebido\n";
}

void DistribuirAtributo(int op) {
    if (player.pontosAtributo <= 0) return;
    if (op == 1) player.atr.forca++;
    if (op == 2) player.atr.agilidade++;
    if (op == 3) {
        player.atr.vitalidade++;
        player.vidaMax += 15;
        player.vida += 15;
        if (player.vida > player.vidaMax) player.vida = player.vidaMax;
    }
    if (op == 4) player.atr.armadura++;
    player.pontosAtributo--;
    if (player.pontosAtributo <= 0) tela = JOGO;
}

int main() {
    srand((unsigned)time(nullptr));
    ConfigurarConsole();

    bool rodando = true;
    while (rodando) {
        if (tela == MENU) {
            DesenharMenu();
            int c = _getch();
            if (c == 13) tela = CLASSES;
            else if (c == '1') tela = AJUDA;
            else if (c == '2') tela = ITENS;
            else if (c == '3') tela = PONTUACAO;
            else if (c == '4') { LimparTelaCompleta(); tela = LORE; }
            else if (c == '5') tela = DIFICULDADE;
            else if (c == '6') tela = PLACAR;
            else if (c == 27) { LimparTelaCompleta(); rodando = false; }
        } else if (tela == DIFICULDADE) { // NOVO
            LimparTelaCompleta();
            cout << "ESCOLHA A DIFICULDADE\n\n[1] Facil (Inimigos fracos)\n[2] Normal (Padrao)\n[3] Dificil (Inimigos +fortes e mais numerosos, mas +Pontos)\n";
            int c = _getch();
            if (c == '1') dificuldadeJogo = 0;
            else if (c == '2') dificuldadeJogo = 1;
            else if (c == '3') dificuldadeJogo = 2;
            VoltarMenuLimpo();
        } else if (tela == PLACAR) { // NOVO
            LimparTelaCompleta();
            MostrarPlacarLideres();
            cout << "\n[ESC] Voltar\n";
            while (_getch() != 27);
            VoltarMenuLimpo();
        } else if (tela == CLASSES) {
            DesenharClasses();
            int c = _getch();
            if (c == '1') { LimparTelaCompleta(); NovoJogo(GUERREIRO); }
            else if (c == '2') { LimparTelaCompleta(); NovoJogo(MAGO); }
            else if (c == '3') { LimparTelaCompleta(); NovoJogo(LADINO); }
            else if (c == '9') { LimparTelaCompleta(); NovoJogoModo9Demo(); }
            else if (c == '7') { LimparTelaCompleta(); NovoJogoFaseFinalTeste(); }
            else if (c == 27) VoltarMenuLimpo();
        } else if (tela == PAUSE) { // NOVO
            LimparTelaCompleta();
            cout << "⏸️ JOGO PAUSADO ⏸️\n\nPressione P novamente para voltar ao jogo.\nESC para abandonar e voltar ao menu.";
            int c = _getch();
            if (c == 'p' || c == 'P') tela = JOGO;
            else if (c == 27) VoltarMenuLimpo();
        } else if (tela == JOGO) {
            static DWORD ultimoMovimentoInimigo = GetTickCount();
            static DWORD ultimoMovBot = GetTickCount();

            DesenharJogo();

            if (player.botAtivo) {
                // NOVO: Fluxo de jogo quando BOT está ligado
                DWORD agora = GetTickCount();
                if (agora - ultimoMovBot >= 300) { // Bot joga a cada 300ms
                    PassoDoBot();
                    ultimoMovBot = agora;
                }
                if (agora - ultimoMovimentoInimigo >= TEMPO_MOV_INIMIGO_MS) {
                    AtualizarInimigos();
                    ultimoMovimentoInimigo = agora;
                    if (player.vida <= 0) { SalvarPlacarFinal(); tela = DERROTA; }
                }

                if (_kbhit()) {
                    int c = _getch();
                    if (c == 'b' || c == 'B') { player.botAtivo = false; SetMensagem("Bot DESATIVADO."); }
                }
            } else {
                // Fluxo de jogador manual
                if (_kbhit()) {
                    int c = _getch();
                    mensagem = "";
                    if (c == 'w' || c == 'W') TentarMoverJogador(0, -1);
                    else if (c == 's' || c == 'S') TentarMoverJogador(0, 1);
                    else if (c == 'a' || c == 'A') TentarMoverJogador(-1, 0);
                    else if (c == 'd' || c == 'D') TentarMoverJogador(1, 0);
                    else if (c == 'e' || c == 'E') AbrirPortas();
                    else if (c == 'p' || c == 'P') tela = PAUSE; // NOVO: Pausa
                    else if (c == 'b' || c == 'B') { player.botAtivo = true; SetMensagem("Bot ATIVADO!"); } // NOVO: Ativa o Bot
                    else if (c == ' ') {
                        // Range grande proposital para evitar o jogador ficar preso por inimigo inacessivel.
                        int idx = InimigoMaisProximoNoRange(12);
                        if (idx != -1) IniciarBatalha(idx);
                        else SetMensagem("Nenhum inimigo no alcance grande para batalhar.");
                    } else if (c == 27) VoltarMenuLimpo();
                }

                DWORD agora = GetTickCount();
                if (tela == JOGO && agora - ultimoMovimentoInimigo >= TEMPO_MOV_INIMIGO_MS) {
                    AtualizarInimigos();
                    ultimoMovimentoInimigo = agora;
                    if (player.vida <= 0) { SalvarPlacarFinal(); tela = DERROTA; }
                }
            }

            Sleep(1);
        } else if (tela == SAFE_ROOM) {
            static DWORD ultimoMovBotSafe = GetTickCount();
            DesenharSafeRoom();

            if (player.botAtivo) {
                DWORD agora = GetTickCount();
                if (agora - ultimoMovBotSafe >= 300) {
                    PassoDoBot();
                    ultimoMovBotSafe = agora;
                }
                if (_kbhit()) {
                    int c = _getch();
                    if (c == 'b' || c == 'B') { player.botAtivo = false; SetMensagem("Bot DESATIVADO."); }
                    else if (c == 27) VoltarMenuLimpo();
                }
                Sleep(1);
            } else {
                int c = _getch();
                mensagem = "";
                if (c == 'w' || c == 'W') TentarMoverJogador(0, -1);
                else if (c == 's' || c == 'S') TentarMoverJogador(0, 1);
                else if (c == 'a' || c == 'A') TentarMoverJogador(-1, 0);
                else if (c == 'd' || c == 'D') TentarMoverJogador(1, 0);
                else if (c == 'e' || c == 'E') InteragirSafeRoom();
                else if (c == 'b' || c == 'B') { player.botAtivo = true; SetMensagem("Bot ATIVADO!"); }
                else if (c == 27) VoltarMenuLimpo();
            }
        } else if (tela == BATALHA) {
            DesenharBatalha();

            if (player.botAtivo) {
                Sleep(600); // Dá um tempo pro humano ler antes do bot atacar
                PassoDoBot();
            } else {
                int c = _getch();
                if (c == 27) VoltarMenuLimpo();
                else if (c == '1') AcaoBatalha(1);
                else if (c == '2') AcaoBatalha(2);
                else if (c == '3') AcaoBatalha(3);
            }
        } else if (tela == LOJA) {
            DesenharLoja();
            int c = _getch();
            mensagem = "";
            if (c == '1') ComprarLoja(1);
            else if (c == '2') ComprarLoja(2);
            else if (c == '3') ComprarLoja(3);
            else if (c == '4') ComprarLoja(4);
            else if (c == '5') ComprarLoja(5);
            else if (c == 13) SairLojaEAvancar();
            else if (c == 27) VoltarMenuLimpo();
        } else if (tela == LEVELUP) {
            DesenharLevelUp();
            int c = _getch();
            if (c == '1') DistribuirAtributo(1);
            else if (c == '2') DistribuirAtributo(2);
            else if (c == '3') DistribuirAtributo(3);
            else if (c == '4') DistribuirAtributo(4);
            else if (c == 27) VoltarMenuLimpo();
        } else if (tela == AJUDA) {
            DesenharTexto("COMO FUNCIONA", {
                "Explore 9 fases, revele o mapa escuro e sobreviva ate o boss final.",
                "Movimento em grade igual Bomberman: W/A/S/D anda um bloco por vez.",
                "Pressione 'P' para pausar e 'B' para ligar o BOT que joga sozinho.",
                "Aperte ESPACO para iniciar batalha contra inimigo em alcance grande.",
                "Mate todos os inimigos para liberar a chave.",
                "A cada 3 fases existe um boss; depois dele abre uma SAFE ROOM."
            });
            if (_getch() == 27) VoltarMenuLimpo();
        } else if (tela == ITENS) {
            DesenharTexto("ITENS", {
                "🧪 Pocao: cura na batalha e gasta uma rodada.",
                "🔑 Chave: aparece apos derrotar todos os inimigos.",
                "🛡️ Escudo: reduz o proximo dano recebido.",
                "✨ Cristal: concede experiencia.",
                "💰 Ouro: Da moedas extras (Destrutível por inimigos).",
                "👹 Pocao Mutante: Muda seu visual e te da +FOR.",
                "🐶 Apito: Invoca o companheiro para morder inimigos.",
                "🕳️ Armadilha: causa dano, exceto no Ladino."
            });
            if (_getch() == 27) VoltarMenuLimpo();
        } else if (tela == LORE) {
            DesenharTexto("LORE - A CRIPTA PERDIDA", {
                "Ha seculos, a Cripta Perdida era governada por Maestro Noctis,",
                "um antigo rei demonio que desejava unir o mundo dos homens",
                "ao reino das trevas.",
                "",
                "Durante uma guerra, Noctis se apaixonou por uma humana que tentou",
                "mudar seu destino. Dessa uniao nasceu Armon Vale, uma crianca",
                "marcada por duas naturezas: humana e demoniaca.",
                "",
                "Temendo o poder do proprio filho, Maestro Noctis lancou uma maldicao",
                "sobre sua linhagem. Cada membro da familia passou a carregar",
                "um fragmento de sua essencia corrompida.",
                "",
                "Para impedir que Armon herdasse o trono das trevas, sua mae selou",
                "as memorias do filho e se prendeu nas profundezas da cripta.",
                "Seu irmao mais velho virou o primeiro guardiao da entrada.",
                "",
                "Agora, Armon retorna a Cripta Perdida para descobrir a verdade.",
                "Cada inimigo derrotado fortalece o sangue demonico dentro dele,",
                "e cada boss revela um pedaco esquecido de sua propria historia.",
                "",
                "O irmao guarda a entrada. A mae protege o ultimo selo.",
                "O pai, Maestro Noctis, espera no trono final.",
                "",
                "Mas a maior revelacao e que a maldicao nunca poderia ser destruida.",
                "Ela apenas escolheria um novo hospedeiro.",
                "",
                "No fim, Armon tera uma escolha: sacrificar seu poder para quebrar",
                "o ciclo ou aceitar sua heranca e assumir o Trono da Cripta Perdida."
            });
            if (_getch() == 27) VoltarMenuLimpo();
        } else if (tela == PONTUACAO) {
            DesenharTexto("PONTUACAO", {
                "+ pontos por itens, portas, inimigos, bosses e progresso.",
                "+ pontos se fechar a dungeon rapido (Bonus de Tempo).",
                "+ dinheiro ao derrotar inimigos; bosses dao mais moedas.",
                "O HUD mostra vida, classe, dinheiro, arma, XP e atributos."
            });
            if (_getch() == 27) VoltarMenuLimpo();
        } else if (tela == VITORIA) {
            LimparTelaCompleta();
            cout << "🏆 PARABENS! 🏆\n\n";
            cout << "Armon Vale derrotou Maestro Noctis, seu pai e Senhor da Cripta.\n";
            cout << "Obrigado por jogar este projeto.\n";
            cout << "Fim da aventura.\n\n";
            cout << "Pontuacao final: " << player.score << "\n\n";
            cout << "ENTER: jogar novamente | ESC: menu\n";
            int c = _getch();
            if (c == 13) tela = CLASSES;
            else if (c == 27) VoltarMenuLimpo();
        } else if (tela == DERROTA) {
            LimparTelaCompleta();
            cout << "💀 DERROTA 💀\n";
            cout << "Sua vida chegou a zero.\n";
            cout << "Pontuacao final: " << player.score << "\n\n";
            cout << "ENTER: tentar novamente | ESC: menu\n";
            int c = _getch();
            if (c == 13) tela = CLASSES;
            else if (c == 27) VoltarMenuLimpo();
        }
    }

    return 0;
}
