/*
*   Ajustes por jogo do RH Luma, lidos e aplicados ao abrir o título. O plano está em luma/docs/por-jogo.md.
*
*   Nenhuma falha daqui pode parar o jogo: na dúvida, vale o padrão.
*/

#include <3ds.h>
#include "jogo.h"
#include "patcher.h"
#include "ifile.h"
#include "hbldr.h"

RhJogo jogoAjustes = { RH_JOGO_PADRAO, RH_JOGO_PADRAO, RH_JOGO_PADRAO };

// <title ID>.ini vira <title ID>.bak, no lugar de um .bak antigo
static void renomearParaBak(FS_ArchiveID archiveId, u64 titleId, const char *caminho)
{
    char bak[RH_JOGO_CAMINHO];
    rhJogoCaminho(bak, titleId, "bak");

    FS_Archive archive;
    if (R_FAILED(FSUSER_OpenArchive(&archive, archiveId, fsMakePath(PATH_EMPTY, ""))))
        return;
    FSUSER_DeleteFile(archive, fsMakePath(PATH_ASCII, bak));
    FSUSER_RenameFile(archive, fsMakePath(PATH_ASCII, caminho), archive, fsMakePath(PATH_ASCII, bak));
    FSUSER_CloseArchive(archive);
}

static void lerAjustes(u64 titleId)
{
    FS_ArchiveID archiveId = isSdMode ? ARCHIVE_SDMC : ARCHIVE_NAND_RW;
    char caminho[RH_JOGO_CAMINHO];
    char texto[RH_JOGO_TAMANHO + 1];
    IFile file;
    u64 tamanho = 0, lidos = 0;

    rhJogoCaminho(caminho, titleId, "ini");
    if (R_FAILED(IFile_Open(&file, archiveId, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, caminho), FS_OPEN_READ)))
        return; // o caso comum: jogo sem ajustes

    Result res = IFile_GetSize(&file, &tamanho);
    bool cabe = tamanho <= RH_JOGO_TAMANHO;
    if (R_SUCCEEDED(res) && cabe)
        res = IFile_Read(&file, &lidos, texto, (u32)tamanho);
    IFile_Close(&file);

    // Cartão que não deu para ler não é arquivo corrompido: não mexe nele
    if (R_FAILED(res) || (cabe && lidos != tamanho))
        return;

    if (!cabe || !rhJogoLer(&jogoAjustes, texto, (size_t)tamanho))
        renomearParaBak(archiveId, titleId, caminho);
}

void jogoCarregarAjustes(const ExHeader_Info *exhi)
{
    u64 titleId = exhi->aci.local_caps.title_id;

    jogoAjustes = rhJogoPadrao;

    // Sem a extensão do kernel não há menu para mudar os ajustes. Homebrew .3dsx usa o title ID de outro aplicativo
    if (isLumaWithKext && rhJogoEhJogo(titleId) && !hbldrIs3dsxTitle(titleId))
        lerAjustes(titleId);

    // Só aplicativos: os módulos que um jogo pede são carregados depois dele e não podem mexer no clock
    if (isLumaWithKext && isN3DS && ((titleId >> 32) & ~0x12ull) == 0x00040000)
    {
        u32 cpu = 0;
        if (jogoAjustes.cpu != RH_JOGO_PADRAO)
        {
            // Soma ao que o jogo pede, como faz a opção geral
            const ExHeader_Arm11CoreInfo *core = &exhi->aci.local_caps.core_info;
            cpu = RH_CPU_JOGO_VALE | jogoAjustes.cpu | (core->use_cpu_clockrate_804MHz ? 1 : 0) | (core->enable_l2c ? 2 : 0);
        }
        svcKernelSetState(RH_CPU_JOGO, cpu);
    }
}

u32 jogoEscolhaPlugin(void)
{
    if (jogoAjustes.plugin == RH_JOGO_PADRAO)
        return 0;
    return RH_PLG_ESCOLHIDO | (jogoAjustes.plugin ? RH_PLG_LIGADO : 0);
}
