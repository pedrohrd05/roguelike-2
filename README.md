# Roguelike C++ - Cripta Perdida

Roguelike desenvolvido em C++ para a disciplina de Programação II.

## Sobre

O jogador controla Armon Vale, um guerreiro que entra na Cripta Perdida para enfrentar sua própria linhagem amaldiçoada. Durante a jornada é possível evoluir atributos, coletar itens, enfrentar inimigos em batalhas por turnos e derrotar três chefes principais.

## Funcionalidades

- Seleção de classes
  - Guerreiro
  - Mago
  - Ladino
- Modo secreto
- Sistema de níveis e experiência
- Distribuição de atributos
- Combate por turnos
- 9 fases com progressão
- 3 batalhas contra chefes
- Fog of War
- Safe Room com comerciante
- Sistema de loja
- Ranking salvo em arquivo
- Três níveis de dificuldade
- Itens especiais
- Poção Mutante
- Companheiro controlado por IA
- Bot automático para demonstração
- Sala bônus com chance aleatória

## Controles

| Tecla | Ação |
|-------|------|
| W A S D | Movimentação |
| E | Interagir |
| Espaço | Atacar inimigos próximos |
| B | Ativar/Desativar Bot |
| P | Pausar |
| ESC | Voltar ao menu |

## Compilação

### g++

```bash
g++ roguept2.cpp -o roguelike
```

### Windows (MinGW)

```bash
g++ roguept2.cpp -std=c++17 -o roguelike.exe
```

## Estrutura

- Classes com atributos próprios
- Sistema de batalhas
- IA de perseguição utilizando distância de Manhattan
- Progressão por fases
- Sistema de placar em arquivo
- Geração procedural de mapas

## Tecnologias

- C++
- STL
- Windows Console
- Arquivos (.txt)

