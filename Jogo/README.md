# Vaga-lume: A Luz da Floresta

Jogo 2D feito em **C++** com a biblioteca **[Raylib](https://www.raylib.com)**, como projeto final da disciplina **CJOPROO - Programação Orientada a Objetos** (Tecnologia em Análise e Desenvolvimento de Sistemas - IFSP Campus Campos do Jordão).

- **Aluno:** Miguel Teixeira Campos
- **Professor:** Paulo Giovani de Faria Zeferino

## O jogo

Você é um vaga-lume perdido numa floresta escura. A sua luz vai apagando com o tempo, e você só enxerga o que está perto dele. Para continuar brilhando, colete as **gotas de luz** e fuja das **sombras**. As sombras enxergam você pela sua luz: quanto mais forte você brilha, de mais longe elas te veem.

| Tecla | Ação |
|---|---|
| Setas ou WASD | Mover |
| ENTER | Jogar / jogar de novo |
| P | Pausar |
| ESC | Pausar / voltar ao menu / sair |

**Regras:** a luz cai 4 por segundo; cada gota dá +25 de luz e 10 × nível pontos; encostar numa sombra tira 30 de luz; a cada 8 gotas o nível sobe e aparece uma sombra nova, mais rápida. O recorde fica salvo em `recorde.txt`.

## Orientação a Objetos

- `Entidade`: classe base abstrata (posição, raio, colisão, `Atualizar()` e `Desenhar()` virtuais puros)
- `Jogador`, `Sombra` e `GotaDeLuz`: herdam de `Entidade`
- `Jogo`: controla o game loop, as telas (menu, jogando, pausado, fim), as colisões, os níveis, os sons e o recorde. Atualiza e desenha todos os objetos por **polimorfismo**.

Todo o visual é desenhado com as formas da Raylib, e os sons são gerados pelo próprio código. Não há imagens nem sons baixados.

## Como rodar

O jogo é um arquivo só: `VagaLume.cpp`.

**Red Panda C++:** abra o arquivo e aperte F11. Se der erro de *linker*, coloque `-lraylib -lopengl32 -lgdi32 -lwinmm` nas opções do compilador.

**Linha de comando (Windows, com a Raylib em `C:\raylib`):**
```
g++ VagaLume.cpp -o VagaLume.exe -std=c++17 -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

**Qt Creator:** veja a pasta [`QtCreator`](../QtCreator).

## Arquivos

- `VagaLume.cpp`: código-fonte do jogo
- `Projeto Final - Jogo C++.pdf`: relatório do projeto
