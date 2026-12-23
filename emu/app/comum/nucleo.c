#include "nucleo.h"
#include "caminhos.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAPA_MAX 72
#define AMOSTRAS_AVULSAS 64
#define TROCAS_MAX 8
#define CAMINHO_DO_NUCLEO 255      // o Genesis Plus GX corta o caminho aqui e perderia a extensão

static struct {
    NucleoSaidas saidas;
    const char *pasta_bios;
    const struct retro_core_option_v2_definition *opcoes;
    struct retro_system_av_info av;
    struct retro_game_info_ext jogo;
    struct retro_memory_descriptor mapa[MAPA_MAX];
    unsigned mapa_total;
    void *rom;
    retro_audio_buffer_status_callback_t fila_do_som;
    bool pular;
    enum retro_pixel_format formato;
    int16_t avulsas[AMOSTRAS_AVULSAS * 2];   // núcleos que mandam uma amostra por vez
    size_t avulsas_total;
    char pasta[CAMINHO_MAX + 1], nome[CAMINHO_MAX + 1], extensao[16];
    char curto[32];
} n;

static NucleoOpcao trocas[TROCAS_MAX];     // fora do `n`, que é zerado a cada abertura
static int trocas_total;

bool nucleo_opcao(const char *chave, const char *valor)
{
    if (trocas_total == TROCAS_MAX)
        return false;
    trocas[trocas_total++] = (NucleoOpcao){ chave, valor };
    return true;
}

static void registrar(enum retro_log_level nivel, const char *formato, ...)
{
    if (nivel < RETRO_LOG_WARN || !n.saidas.aviso)
        return;
    char texto[256];
    va_list args;
    va_start(args, formato);
    vsnprintf(texto, sizeof texto, formato, args);
    va_end(args);
    texto[strcspn(texto, "\r\n")] = '\0';
    if (texto[0])
        n.saidas.aviso(nivel == RETRO_LOG_ERROR, texto);
}

// Primeiro as trocas, depois o que o app escolheu e, por fim, o padrão declarado pelo próprio núcleo.
static const char *valor_da_opcao(const char *chave)
{
    for (int i = trocas_total - 1; i >= 0; i--)
        if (strcmp(trocas[i].chave, chave) == 0)
            return trocas[i].valor;
    for (const NucleoOpcao *o = NUCLEO.opcoes; o && o->chave; o++)
        if (strcmp(o->chave, chave) == 0)
            return o->valor;
    for (const struct retro_core_option_v2_definition *d = n.opcoes; d && d->key; d++)
        if (strcmp(d->key, chave) == 0)
            return d->default_value ? d->default_value : d->values[0].value;
    return NULL;
}

static bool ambiente(unsigned comando, void *dados)
{
    switch (comando) {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)dados)->log = registrar;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        n.formato = *(const enum retro_pixel_format *)dados;
        return n.formato == RETRO_PIXEL_FORMAT_RGB565;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *(const char **)dados = n.pasta_bios;
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)dados = true;
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
        *(unsigned *)dados = 2;
        return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:
        n.opcoes = ((const struct retro_core_options_v2 *)dados)->definitions;
        return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL:
        n.opcoes = ((const struct retro_core_options_v2_intl *)dados)->us->definitions;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = dados;
        v->value = valor_da_opcao(v->key);
        return v->value != NULL;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)dados = false;
        return true;
    case RETRO_ENVIRONMENT_GET_GAME_INFO_EXT:
        if (!n.rom)
            return false;
        *(const struct retro_game_info_ext **)dados = &n.jogo;
        return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
        n.av = *(const struct retro_system_av_info *)dados;
        return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        n.av.geometry = *(const struct retro_game_geometry *)dados;
        return true;
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS: {
        const struct retro_memory_map *m = dados;
        n.mapa_total = m->num_descriptors < MAPA_MAX ? m->num_descriptors : MAPA_MAX;
        memcpy(n.mapa, m->descriptors, n.mapa_total * sizeof n.mapa[0]);
        return true;
    }
    case RETRO_ENVIRONMENT_GET_CURRENT_SOFTWARE_FRAMEBUFFER: {
        struct retro_framebuffer *fb = dados;
        size_t passo = 0;
        fb->data = n.saidas.destino ? n.saidas.destino(fb->width, fb->height, &passo) : NULL;
        fb->pitch = passo;
        fb->format = RETRO_PIXEL_FORMAT_RGB565;
        fb->memory_flags = RETRO_MEMORY_TYPE_CACHED;
        return fb->data != NULL;
    }
    case RETRO_ENVIRONMENT_SET_AUDIO_BUFFER_STATUS_CALLBACK: {
        // O núcleo pula o desenho quando o app avisa que o som vai faltar. O app usa isso para pular
        // quando quiser: quem decide é o ritmo, e não a fila do som.
        const struct retro_audio_buffer_status_callback *c = dados;
        n.fila_do_som = c ? c->callback : NULL;
        return true;
    }
    default:
        return false;
    }
}

static void video(const void *imagem, unsigned largura, unsigned altura, size_t passo)
{
    if (n.saidas.video)
        n.saidas.video(imagem, largura, altura, passo);
}

static void entregar_avulsas(void)
{
    if (n.avulsas_total && n.saidas.audio)
        n.saidas.audio(n.avulsas, n.avulsas_total);
    n.avulsas_total = 0;
}

static void amostra(int16_t esquerda, int16_t direita)
{
    n.avulsas[n.avulsas_total * 2] = esquerda;
    n.avulsas[n.avulsas_total * 2 + 1] = direita;
    if (++n.avulsas_total == AMOSTRAS_AVULSAS)
        entregar_avulsas();
}

static size_t amostras(const int16_t *dados, size_t quadros)
{
    if (n.saidas.audio && quadros)
        n.saidas.audio(dados, quadros);
    return quadros;
}

static void ler_controles(void) {}

static int16_t controle(unsigned porta, unsigned tipo, unsigned indice, unsigned id)
{
    (void)indice;
    if (porta != 0 || (tipo & RETRO_DEVICE_MASK) != RETRO_DEVICE_JOYPAD || !n.saidas.botoes)
        return 0;
    uint16_t b = n.saidas.botoes();
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)b;
    return id < 16 ? (b >> id) & 1 : 0;
}

static NucleoErro ler_rom(const char *rom, size_t *tamanho)
{
    FILE *f = fopen(rom, "rb");
    if (!f)
        return errno == ENOENT || errno == ENOTDIR ? NUCLEO_ROM_NAO_EXISTE : NUCLEO_ROM_ILEGIVEL;
    NucleoErro r = NUCLEO_ROM_ILEGIVEL;
    long total;
    if (fseek(f, 0, SEEK_END) == 0 && (total = ftell(f)) > 0) {
        rewind(f);
        n.rom = malloc((size_t)total);
        if (!n.rom)
            r = NUCLEO_ROM_GRANDE;
        else if (fread(n.rom, 1, (size_t)total, f) == (size_t)total)
            r = NUCLEO_OK;
        *tamanho = (size_t)total;
    }
    fclose(f);
    return r;
}

static void descrever_jogo(const char *rom, size_t tamanho)
{
    const char *nome = caminho_nome(rom), *ponto = strrchr(nome, '.');
    size_t pasta = nome > rom ? (size_t)(nome - rom - 1) : 0;
    snprintf(n.pasta, sizeof n.pasta, "%.*s", (int)pasta, rom);
    snprintf(n.nome, sizeof n.nome, "%.*s", ponto ? (int)(ponto - nome) : (int)strlen(nome), nome);
    snprintf(n.extensao, sizeof n.extensao, "%s", ponto ? ponto + 1 : "");
    // A ROM já está na memória: o caminho só serve para o núcleo ver a extensão.
    snprintf(n.curto, sizeof n.curto, "jogo.%s", n.extensao);
    n.jogo = (struct retro_game_info_ext){
        .full_path = strlen(rom) > CAMINHO_DO_NUCLEO ? n.curto : rom, .dir = n.pasta, .name = n.nome, .ext = n.extensao,
        .data = n.rom, .size = tamanho, .persistent_data = true,
    };
}

NucleoErro nucleo_abrir(const char *rom, const char *pasta_bios, const NucleoSaidas *saidas)
{
    memset(&n, 0, sizeof n);
    n.saidas = *saidas;
    n.pasta_bios = pasta_bios;

    size_t tamanho = 0;
    NucleoErro erro = ler_rom(rom, &tamanho);
    if (erro == NUCLEO_OK) {
        descrever_jogo(rom, tamanho);
        retro_set_environment(ambiente);
        retro_set_video_refresh(video);
        retro_set_audio_sample(amostra);
        retro_set_audio_sample_batch(amostras);
        retro_set_input_poll(ler_controles);
        retro_set_input_state(controle);
        retro_init();
        struct retro_game_info info = { .path = n.jogo.full_path, .data = n.rom, .size = tamanho };
        if (retro_load_game(&info)) {
            retro_get_system_av_info(&n.av);
            return NUCLEO_OK;
        }
        retro_deinit();
        erro = NUCLEO_ROM_RECUSADA;
    }
    free(n.rom);
    n.rom = NULL;
    return erro;
}

void nucleo_pular(bool pular) { n.pular = pular; }
bool nucleo_sabe_pular(void) { return n.fila_do_som != NULL; }

const NucleoControles *nucleo_controles(const char *sistema)
{
    const NucleoControles *c = NUCLEO.controles;
    while (c->sistema && strcmp(c->sistema, sistema) != 0)
        c++;
    return c;
}

void nucleo_quadro(void)
{
    if (n.fila_do_som)
        n.fila_do_som(true, n.pular ? 0 : 100, n.pular);
    retro_run();
    entregar_avulsas();
}

void nucleo_fechar(void)
{
    retro_unload_game();
    retro_deinit();
    free(n.rom);
    n.rom = NULL;
    n.mapa_total = 0;
}

const struct retro_system_av_info *nucleo_av(void) { return &n.av; }

EstadoDono nucleo_estado_dono(void)
{
    return (EstadoDono){ NUCLEO.id, nucleo_versao(), (uint32_t)n.jogo.size };
}

EstadoResultado nucleo_estado_salvar(const char *arquivo, int64_t hora, const Miniatura *mini)
{
    size_t tamanho = retro_serialize_size();
    void *dados = tamanho ? calloc(1, tamanho) : NULL;
    EstadoDono dono = nucleo_estado_dono();
    EstadoResultado r = ESTADO_RECUSADO;
    if (dados && retro_serialize(dados, tamanho))
        r = estado_gravar(arquivo, &dono, hora, mini, dados, tamanho);
    free(dados);
    return r;
}

EstadoResultado nucleo_estado_carregar(const char *arquivo)
{
    void *dados;
    size_t tamanho;
    EstadoDono dono = nucleo_estado_dono();
    EstadoResultado r = estado_ler(arquivo, &dono, &dados, &tamanho);
    if (r != ESTADO_OK)
        return r;
    if (!retro_unserialize(dados, tamanho))
        r = ESTADO_RECUSADO;
    free(dados);
    return r;
}

const uint8_t *nucleo_memoria(const char *espaco, size_t endereco, size_t *restante)
{
    for (unsigned i = 0; i < n.mapa_total; i++) {
        const struct retro_memory_descriptor *d = &n.mapa[i];
        const char *nome = d->addrspace ? d->addrspace : "";
        // Nos espaços com nome, o endereço conta a partir do começo do bloco.
        size_t inicio = nome[0] ? 0 : d->start;
        if (d->ptr && strcmp(nome, espaco) == 0 && endereco >= inicio && endereco - inicio < d->len) {
            *restante = d->len - (endereco - inicio);
            return (const uint8_t *)d->ptr + d->offset + (endereco - inicio);
        }
    }
    return NULL;
}

const char *nucleo_nome(void)
{
    struct retro_system_info info = { 0 };
    retro_get_system_info(&info);
    return info.library_name;
}

const char *nucleo_versao(void)
{
    struct retro_system_info info = { 0 };
    retro_get_system_info(&info);
    return info.library_version;
}
