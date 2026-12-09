// Vaga-lume: A Luz da Floresta
// Miguel Teixeira Campos - CJOPROO

#include "raylib.h"
#include <cmath>
#include <vector>
#include <memory>
#include <fstream>

const int LARGURA = 960, ALTURA = 600;      // tamanho da janela
const Color ESCURO = { 5, 5, 15, 250 };    // cor da escuridao

// gera um som por codigo (tom que vai de f0 ate f1)
Sound GerarSom(float f0, float f1, float duracao, bool quadrada) {
    int n = (int)(44100 * duracao);   // quantidade de amostras
    short* dados = (short*)MemAlloc(n * sizeof(short));
    float fase = 0;
    for (int i = 0; i < n; i++) {
        float t = i / 44100.0f;
        fase += 2 * PI * (f0 + (f1 - f0) * t / duracao) / 44100.0f;
        // onda quadrada fica com som de videogame antigo
        float onda = quadrada ? (std::sin(fase) >= 0 ? 0.5f : -0.5f) : std::sin(fase);
        // volume entra rapido e vai sumindo
        dados[i] = (short)(onda * std::fmin(1.0f, t * 80) * std::exp(-t * 6 / duracao) * 19000);
    }
    // transforma as amostras em som da raylib
    Wave w = { (unsigned int)n, 44100, 16, 1, dados };
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

// classe base de tudo que aparece no jogo
class Entidade {
protected:
    Vector2 posicao;      // centro na tela
    float raio;           // tamanho, usado na colisao
    bool ativo = true;    // vira false quando a gota e pega
public:
    Entidade(Vector2 p, float r) : posicao(p), raio(r) {}
    virtual ~Entidade() = default;          // destrutor virtual
    virtual void Atualizar(float dt) = 0;   // cada filha faz o seu
    virtual void Desenhar() const = 0;
    // colisao: dois circulos se encostando
    bool Colide(const Entidade& o) const { return CheckCollisionCircles(posicao, raio, o.posicao, o.raio); }
    Vector2 GetPosicao() const { return posicao; }
    bool EstaAtivo() const { return ativo; }
    void Desativar() { ativo = false; }
};

// o vaga-lume (herda de Entidade)
class Jogador : public Entidade {
    float energia = 100;      // a luz, de 0 a 100
    float invencivel = 0;     // tempo sem tomar dano
    float tempo = 0;          // pra animar as asas
public:
    Jogador() : Entidade({ LARGURA / 2.0f, ALTURA / 2.0f }, 10) {}

    // volta pro meio da tela com a luz cheia
    void Reiniciar() { posicao = { LARGURA / 2.0f, ALTURA / 2.0f }; energia = 100; invencivel = 0; }

    void Atualizar(float dt) override {
        // setas ou WASD
        Vector2 d = { 0, 0 };
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) d.x += 1;
        if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) d.x -= 1;
        if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) d.y += 1;
        if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) d.y -= 1;
        float tam = std::sqrt(d.x * d.x + d.y * d.y);   // normaliza pra diagonal nao ser mais rapida
        if (tam > 0) { posicao.x += d.x / tam * 260 * dt; posicao.y += d.y / tam * 260 * dt; }
        // nao deixa sair da tela
        posicao.x = std::fmax(raio, std::fmin(posicao.x, LARGURA - raio));
        posicao.y = std::fmax(raio, std::fmin(posicao.y, ALTURA - raio));
        energia = std::fmax(0.0f, energia - 4 * dt);   // luz vai apagando
        invencivel -= dt;
        tempo += dt;
    }

    void Desenhar() const override {
        if (invencivel > 0 && (int)(invencivel * 12) % 2 == 0) return;   // pisca
        float asa = 6 + 4 * std::sin(tempo * 30);   // asas batendo
        // brilho, asas, corpo, cauda e olhos
        DrawCircleV(posicao, raio * 2.2f, Fade(YELLOW, 0.25f));
        DrawEllipse(posicao.x - 8, posicao.y - 6, 9, asa, Fade(RAYWHITE, 0.7f));
        DrawEllipse(posicao.x + 8, posicao.y - 6, 9, asa, Fade(RAYWHITE, 0.7f));
        DrawCircleV(posicao, raio, DARKBROWN);
        DrawCircleV({ posicao.x, posicao.y + 6 }, raio * 0.75f, GOLD);
        DrawCircleV({ posicao.x - 4, posicao.y - 4 }, 2, WHITE);
        DrawCircleV({ posicao.x + 4, posicao.y - 4 }, 2, WHITE);
    }

    // a energia so muda por esses dois metodos
    void GanharEnergia(float q) { energia = std::fmin(100.0f, energia + q); }
    void ReceberDano(float q) {   // tira energia e fica 1s invencivel
        if (invencivel > 0) return;
        energia = std::fmax(0.0f, energia - q);
        invencivel = 1;
    }
    bool EstaInvencivel() const { return invencivel > 0; }
    float GetEnergia() const { return energia; }
    float RaioDeLuz() const { return 70 + energia * 2; }   // mais energia, mais luz
};

// inimigo (herda de Entidade)
class Sombra : public Entidade {
    const Jogador& alvo;          // pra saber onde o jogador esta
    float velocidade;
    float recuo = 0;              // tempo fugindo depois de atacar
    float troca = 0;              // tempo ate trocar de direcao
    float tempo;                  // animacao
    Vector2 direcao = { 1, 0 };   // direcao quando anda a toa
    bool perseguindo = false;
public:
    Sombra(Vector2 p, float v, const Jogador& j) : Entidade(p, 16), alvo(j), velocidade(v), tempo((float)GetRandomValue(0, 100)) {}

    void Recuar() { recuo = 1.5f; }   // chamado quando acerta o jogador

    void Atualizar(float dt) override {
        tempo += dt;
        // distancia ate o jogador
        float dx = alvo.GetPosicao().x - posicao.x, dy = alvo.GetPosicao().y - posicao.y;
        float dist = std::fmax(1.0f, std::sqrt(dx * dx + dy * dy));
        perseguindo = recuo <= 0 && dist < alvo.RaioDeLuz() + 20;   // ve o jogador pela luz
        Vector2 d; float v;
        if (recuo > 0)        { recuo -= dt; d = { -dx / dist, -dy / dist }; v = velocidade * 1.2f; }   // recuando
        else if (perseguindo) { d = { dx / dist, dy / dist }; v = velocidade; }                        // perseguindo
        else {                                                                                        // andando a toa
            if ((troca -= dt) <= 0) {
                float a = GetRandomValue(0, 359) * DEG2RAD;
                direcao = { std::cos(a), std::sin(a) };
                troca = GetRandomValue(10, 30) / 10.0f;
            }
            d = direcao; v = velocidade * 0.4f;
        }
        // move
        posicao.x += d.x * v * dt;
        posicao.y += d.y * v * dt;
        if (posicao.x < raio || posicao.x > LARGURA - raio) direcao.x = -direcao.x;   // bate na borda e volta
        if (posicao.y < raio || posicao.y > ALTURA - raio) direcao.y = -direcao.y;
        posicao.x = std::fmax(raio, std::fmin(posicao.x, LARGURA - raio));
        posicao.y = std::fmax(raio, std::fmin(posicao.y, ALTURA - raio));
    }

    void Desenhar() const override {
        for (int i = 0; i < 5; i++) {   // circulos girando pra parecer fumaca
            float a = tempo * 3 + i * 1.26f;
            DrawCircleV({ posicao.x + std::cos(a) * 5, posicao.y + std::sin(a) * 5 }, raio * 0.85f, { 40, 20, 60, 230 });
        }
        DrawCircleV(posicao, raio, { 25, 10, 40, 255 });
    }

    void DesenharOlhos() const {   // desenhado depois da escuridao
        Color c = perseguindo ? RED : Fade(MAROON, 0.8f);
        DrawCircleV({ posicao.x - 5, posicao.y - 3 }, 3, c);
        DrawCircleV({ posicao.x + 5, posicao.y - 3 }, 3, c);
    }
};

// item que devolve luz (herda de Entidade)
class GotaDeLuz : public Entidade {
    float tempo = (float)GetRandomValue(0, 100) / 10;
public:
    GotaDeLuz(Vector2 p) : Entidade(p, 8) {}
    void Atualizar(float dt) override { tempo += dt; }   // so anima
    void Desenhar() const override {
        float pulso = (std::sin(tempo * 4) + 1) / 2;   // 0 a 1, faz pulsar
        DrawCircleV(posicao, raio * (2.5f + pulso), Fade(SKYBLUE, 0.15f + 0.15f * pulso));
        DrawCircleV(posicao, raio, { 200, 240, 255, 255 });
    }
};

// telas do jogo
enum class Estado { MENU, JOGANDO, PAUSADO, FIM };

// controla o jogo todo
class Jogo {
    Estado estado = Estado::MENU;
    Jogador jogador;
    // unique_ptr libera a memoria sozinho
    std::vector<std::unique_ptr<Sombra>> sombras;
    std::vector<std::unique_ptr<GotaDeLuz>> gotas;
    std::vector<Vector3> arvores;   // x, y e tamanho
    int pontos = 0, nivel = 1, gotasPegas = 0, recorde = 0;
    float tempo = 0;          // tempo da partida
    float avisoNivel = 0;     // tempo que "NIVEL X" fica na tela
    bool temSom = false;      // false se o pc nao tiver audio
    Sound somColetar, somDano, somNivel, somFim;

    // sorteia uma posicao longe do jogador
    Vector2 LongeDoJogador(float distMin) {
        Vector2 p;
        int tentativas = 0;
        do {
            p = { (float)GetRandomValue(40, LARGURA - 40), (float)GetRandomValue(70, ALTURA - 40) };
        } while (Vector2Distancia(p, jogador.GetPosicao()) < distMin && ++tentativas < 100);
        return p;
    }
    static float Vector2Distancia(Vector2 a, Vector2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

    // sombras novas sao mais rapidas a cada nivel
    void CriarSombra() { sombras.push_back(std::make_unique<Sombra>(LongeDoJogador(280), 80 + nivel * 12.0f, jogador)); }
    void CriarGota()   { gotas.push_back(std::make_unique<GotaDeLuz>(LongeDoJogador(120))); }
    void Tocar(Sound& s) { if (temSom) PlaySound(s); }

    // zera tudo e comeca com 2 sombras e 4 gotas
    void NovaPartida() {
        jogador.Reiniciar();
        sombras.clear(); gotas.clear();
        pontos = 0; nivel = 1; gotasPegas = 0; tempo = 0; avisoNivel = 2;
        for (int i = 0; i < 2; i++) CriarSombra();
        for (int i = 0; i < 4; i++) CriarGota();
        estado = Estado::JOGANDO;
    }

    // a cada 8 gotas: +1 nivel, +1 sombra e bonus de luz
    void SubirNivel() {
        nivel++;
        CriarSombra();
        jogador.GanharEnergia(15);
        avisoNivel = 2;
        Tocar(somNivel);
    }

    void VerificarColisoes() {
        for (auto& g : gotas)
            if (jogador.Colide(*g)) {   // pegou gota: +25 de luz e pontos
                g->Desativar();
                jogador.GanharEnergia(25);
                pontos += 10 * nivel;
                Tocar(somColetar);
                if (++gotasPegas % 8 == 0) SubirNivel();
            }
        for (size_t i = 0; i < gotas.size(); ) {   // tira as gotas pegas
            if (!gotas[i]->EstaAtivo()) gotas.erase(gotas.begin() + i); else i++;
        }
        while (gotas.size() < 4) CriarGota();   // sempre 4 na tela
        for (auto& s : sombras)
            if (jogador.Colide(*s) && !jogador.EstaInvencivel()) {   // encostou na sombra: -30 de luz
                jogador.ReceberDano(30);
                s->Recuar();
                Tocar(somDano);
            }
    }

    // tudo que acontece durante a partida
    void AtualizarJogando(float dt) {
        tempo += dt;
        avisoNivel -= dt;
        // polimorfismo: cada um roda o seu Atualizar
        std::vector<Entidade*> todos = { &jogador };
        for (auto& s : sombras) todos.push_back(s.get());
        for (auto& g : gotas) todos.push_back(g.get());
        for (Entidade* e : todos) e->Atualizar(dt);
        VerificarColisoes();
        if (jogador.GetEnergia() <= 0) {   // acabou a luz = fim de jogo
            if (pontos > recorde) { recorde = pontos; std::ofstream("recorde.txt") << recorde; }
            Tocar(somFim);
            estado = Estado::FIM;
        }
    }

    // chao verde e as arvores
    void DesenharFloresta() const {
        DrawRectangle(0, 0, LARGURA, ALTURA, { 18, 42, 28, 255 });
        for (auto& a : arvores) {   // tronco + copa
            DrawRectangle(a.x - 6 * a.z, a.y - 40 * a.z, 12 * a.z, 40 * a.z, { 70, 45, 25, 255 });
            DrawCircle(a.x, a.y - 55 * a.z, 30 * a.z, { 20, 80, 40, 255 });
            DrawCircle(a.x - 18 * a.z, a.y - 42 * a.z, 20 * a.z, { 25, 95, 45, 255 });
            DrawCircle(a.x + 18 * a.z, a.y - 42 * a.z, 20 * a.z, { 15, 70, 35, 255 });
        }
    }

    // escuridao: aneis cada vez mais escuros em volta da luz
    void DesenharEscuridao(Vector2 c, float r) const {
        for (int i = 0; i < 16; i++) {
            Color cor = ESCURO;
            cor.a = (unsigned char)(ESCURO.a * (i + 1) / 16.0f);
            float r0 = r * 0.55f + i * r * 0.45f / 16;
            DrawRing(c, r0, r0 + r * 0.45f / 16, 0, 360, 72, cor);
        }
        DrawRing(c, r, 1500, 0, 360, 72, ESCURO);   // resto da tela todo escuro
    }

    // escreve um texto centralizado
    void Texto(const char* t, int y, int tam, Color c) const { DrawText(t, (LARGURA - MeasureText(t, tam)) / 2, y, tam, c); }

    // desenha a tela de acordo com o estado
    void Desenhar() const {
        ClearBackground(BLACK);
        DesenharFloresta();
        if (estado == Estado::MENU) {   // menu
            DesenharEscuridao({ LARGURA / 2.0f, 330 }, 180);
            Texto("VAGA-LUME", 90, 70, GOLD);
            Texto("A Luz da Floresta", 170, 30, RAYWHITE);
            Texto("Setas ou WASD: mover  |  P: pausar", 430, 20, LIGHTGRAY);
            Texto("Colete as gotas de luz e fuja das sombras!", 460, 20, LIGHTGRAY);
            Texto("Pressione ENTER para jogar", 510, 26, SKYBLUE);
            Texto(TextFormat("Recorde: %d", recorde), 555, 20, GOLD);
            return;
        }
        // cada objeto se desenha
        for (auto& g : gotas) g->Desenhar();
        for (auto& s : sombras) s->Desenhar();
        jogador.Desenhar();
        DesenharEscuridao(jogador.GetPosicao(), jogador.RaioDeLuz());
        for (auto& g : gotas) DrawCircleV(g->GetPosicao(), 4, Fade(SKYBLUE, 0.55f));   // aparece no escuro
        for (auto& s : sombras) s->DesenharOlhos();
        // placar
        float luz = jogador.GetEnergia() / 100;
        DrawRectangle(0, 0, LARGURA, 44, Fade(BLACK, 0.6f));
        DrawText("LUZ", 16, 13, 20, RAYWHITE);
        DrawRectangle(62, 12, 204, 22, DARKGRAY);
        DrawRectangle(64, 14, (int)(200 * luz), 18, luz > 0.3f ? GOLD : RED);
        DrawText(TextFormat("PONTOS: %d   NIVEL: %d   TEMPO: %.0fs   RECORDE: %d", pontos, nivel, tempo, recorde), 290, 13, 20, RAYWHITE);
        if (avisoNivel > 0 && estado == Estado::JOGANDO) Texto(TextFormat("NIVEL %d", nivel), 120, 50, SKYBLUE);
        if (estado == Estado::PAUSADO) {   // pausa
            DrawRectangle(0, 0, LARGURA, ALTURA, Fade(BLACK, 0.5f));
            Texto("PAUSADO", 230, 60, RAYWHITE);
            Texto("P: continuar  |  ESC: menu", 310, 22, LIGHTGRAY);
        }
        if (estado == Estado::FIM) {   // fim de jogo
            DrawRectangle(0, 0, LARGURA, ALTURA, Fade(BLACK, 0.7f));
            Texto("SUA LUZ SE APAGOU...", 160, 50, RED);
            Texto(TextFormat("Pontos: %d   Nivel: %d", pontos, nivel), 250, 30, RAYWHITE);
            if (pontos == recorde && pontos > 0) Texto("NOVO RECORDE!", 310, 30, GOLD);
            Texto("ENTER: jogar novamente  |  ESC: menu", 420, 22, LIGHTGRAY);
        }
    }

public:
    // abre a janela, cria os sons e carrega o recorde
    Jogo() {
        InitWindow(LARGURA, ALTURA, "Vaga-lume: A Luz da Floresta");
        SetTargetFPS(60);
        SetExitKey(KEY_NULL);   // pro ESC nao fechar direto
        InitAudioDevice();
        if ((temSom = IsAudioDeviceReady())) {   // sons gerados no codigo
            somColetar = GerarSom(880, 1320, 0.15f, false);
            somDano    = GerarSom(220, 90, 0.30f, true);
            somNivel   = GerarSom(523, 1046, 0.40f, false);
            somFim     = GerarSom(392, 200, 0.70f, true);
        }
        std::ifstream("recorde.txt") >> recorde;   // le o recorde salvo
        for (int i = 0; i < 26; i++)   // 26 arvores em lugares aleatorios
            arvores.push_back({ (float)GetRandomValue(0, LARGURA), (float)GetRandomValue(60, ALTURA), GetRandomValue(70, 130) / 100.0f });
    }

    // libera os sons e fecha a janela
    ~Jogo() {
        if (temSom) { UnloadSound(somColetar); UnloadSound(somDano); UnloadSound(somNivel); UnloadSound(somFim); CloseAudioDevice(); }
        CloseWindow();
    }

    // game loop: le teclado, atualiza e desenha, 60 vezes por segundo
    void Executar() {
        while (!WindowShouldClose()) {
            float dt = GetFrameTime();
            bool enter = IsKeyPressed(KEY_ENTER), esc = IsKeyPressed(KEY_ESCAPE), p = IsKeyPressed(KEY_P);
            switch (estado) {   // o que cada tecla faz em cada tela
                case Estado::MENU:    if (enter) NovaPartida(); if (esc) return; break;
                case Estado::JOGANDO: if (p || esc) estado = Estado::PAUSADO; else AtualizarJogando(dt); break;
                case Estado::PAUSADO: if (p || enter) estado = Estado::JOGANDO; if (esc) estado = Estado::MENU; break;
                case Estado::FIM:     if (enter) NovaPartida(); if (esc) estado = Estado::MENU; break;
            }
            BeginDrawing();
            Desenhar();
            EndDrawing();
        }
    }
};

int main() {
    ChangeDirectory(GetApplicationDirectory());   // recorde.txt do lado do exe
    Jogo jogo;
    jogo.Executar();
}
