#include "crt.h"
#include "crt_shbin.h"

#include <3ds.h>
#include <string.h>

#define LADO 8                     // da textura das linhas: o menor que a GPU aceita

static DVLB_s *codigo;
static shaderProgram_s programa;
static int u_projecao, u_destino, u_passo;
static float *cantos;              // na memória linear, que a GPU lê
static C3D_Tex listras;
static C3D_AttrInfo atributos;
static C3D_BufInfo vertices;
static C3D_Mtx projecao;
static bool pronto;

void crt_iniciar(void)
{
    static const float CANTOS[] = { 0, 0, 0, 1, 1, 0, 1, 1 };
    codigo = DVLB_ParseFile((u32 *)crt_shbin, crt_shbin_size);
    cantos = linearAlloc(sizeof CANTOS);
    if (!codigo || !cantos || !C3D_TexInit(&listras, LADO, LADO, GPU_A8))
        return;
    memcpy(cantos, CANTOS, sizeof CANTOS);
    shaderProgramInit(&programa);
    shaderProgramSetVsh(&programa, &codigo->DVLE[0]);
    u_projecao = shaderInstanceGetUniformLocation(programa.vertexShader, "projecao");
    u_destino = shaderInstanceGetUniformLocation(programa.vertexShader, "destino");
    u_passo = shaderInstanceGetUniformLocation(programa.vertexShader, "passo");
    AttrInfo_Init(&atributos);
    AttrInfo_AddLoader(&atributos, 0, GPU_FLOAT, 2);
    BufInfo_Init(&vertices);
    BufInfo_Add(&vertices, cantos, 2 * sizeof(float), 1, 0x0);
    Mtx_OrthoTilt(&projecao, 0.0f, 400.0f, 240.0f, 0.0f, 1.0f, -1.0f, true);

    // Uma linha transparente e uma preta, repetidas. Os pontos ficam na ordem Z da GPU: o bit 1 da
    // posição é o bit 0 da linha.
    u8 *p = listras.data;
    for (int i = 0; i < LADO * LADO; i++)
        p[i] = i & 2 ? 0xFF : 0x00;
    C3D_TexFlush(&listras);
    C3D_TexSetFilter(&listras, GPU_NEAREST, GPU_NEAREST);
    C3D_TexSetWrap(&listras, GPU_REPEAT, GPU_REPEAT);
    pronto = true;
}

void crt_encerrar(void)
{
    if (pronto) {
        shaderProgramFree(&programa);
        C3D_TexDelete(&listras);
    }
    if (codigo)
        DVLB_Free(codigo);
    linearFree(cantos);
    pronto = false;
}

void crt_linhas(float x, float y, float l, float a, float escurecer)
{
    if (!pronto)
        return;
    C2D_Flush();                   // a imagem tem de estar embaixo
    C3D_BindProgram(&programa);
    C3D_SetAttrInfo(&atributos);
    C3D_SetBufInfo(&vertices);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_projecao, &projecao);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, u_destino, x, y, l, a);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, u_passo, 1.0f / LADO, 1.0f / LADO, 0, 0);
    C3D_TexBind(0, &listras);

    // Preto, com a opacidade da textura vezes a força pedida.
    C3D_TexEnv *e = C3D_GetTexEnv(0);
    C3D_TexEnvInit(e);
    C3D_TexEnvSrc(e, C3D_Both, GPU_TEXTURE0, GPU_CONSTANT, 0);
    C3D_TexEnvFunc(e, C3D_Both, GPU_MODULATE);
    C3D_TexEnvColor(e, (u32)(255.0f * escurecer + 0.5f) << 24);
    for (int i = 1; i < 6; i++)
        C3D_TexEnvInit(C3D_GetTexEnv(i));

    C3D_DrawArrays(GPU_TRIANGLE_STRIP, 0, 4);
    C2D_Prepare();                 // devolve a GPU à citro2d, que desenha a tela de baixo
}
