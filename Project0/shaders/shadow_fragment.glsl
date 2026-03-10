// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

void main() {
    // Fragment shader vazio: só queremos escrever profundidade
    // O OpenGL automaticamente escreve gl_FragDepth no depth buffer
    // Este shader é usado no shadow pass para gerar o shadow map
}
