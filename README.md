# Castle Escape

RPG de Sobrevivência 2D
Um jogo de plataforma 2D feito em C com raylib. Sobreviva às ondas de inimigos, desvie dos ataques e atravesse o mapa até chegar ao castelo.

## Controles

- `A` e `D`: mover o personagem
- `W`: pular
- Mouse: mirar
- Botão esquerdo do mouse: disparar
- `F1`: pausar ou continuar o jogo
- Menu de pausa: clique em **Continue** para voltar ou **Quit Game** para sair
- Tela de vitória ou derrota: clique em **Restart** para reiniciar

## Objetivo

Chegue ao final do mapa sem deixar a vida do personagem chegar a zero. O jogador vence ao alcançar o fim do mapa e perde quando sua vida acaba.

## Tecnologias e recursos

O jogo foi desenvolvido em C com a biblioteca raylib. O mapa foi criado no Tiled, e as imagens, o mapa e a música ficam na pasta `resources`.

## Compilação e execução

No Windows, é necessário ter o Visual Studio compatível com o toolset `v145`, a carga de trabalho **Desenvolvimento para desktop com C++** e o Windows SDK.

Execute `build-VisualStudio2026.bat`, abra a solução gerada `raylib-quickstart-main.slnx`, selecione `Debug | x64` e pressione `F5` para compilar e executar.

Também é possível usar `build-MinGW-W64.bat` com o MinGW-W64 instalado e disponível no `PATH`. Mantenha a pasta `resources` junto ao projeto para que o jogo encontre seus arquivos.
