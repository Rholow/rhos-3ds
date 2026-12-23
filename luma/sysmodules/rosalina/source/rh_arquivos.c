#include <3ds.h>
#include "rh_arquivos.h"
#include "rh_jogo.h"
#include "ifile.h"
#include "draw.h"
#include "menu.h"
#include "fmt.h"

FS_ArchiveID RhArquivos_Local(void)
{
    s64 out;
    svcGetSystemInfo(&out, 0x10000, 0x203);
    return (bool)out ? ARCHIVE_SDMC : ARCHIVE_NAND_RW;
}

Result RhArquivos_Gravar(const char *caminho, const void *dados, u32 tamanho)
{
    FS_ArchiveID local = RhArquivos_Local();

    FS_Archive archive;
    Result res = FSUSER_OpenArchive(&archive, local, fsMakePath(PATH_EMPTY, ""));
    if (R_FAILED(res))
        return res;
    // Se já existem, tudo bem
    FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, "/luma/" RH_CFG_PASTA), 0);
    FSUSER_CreateDirectory(archive, fsMakePath(PATH_ASCII, RH_JOGO_PASTA), 0);
    FSUSER_CloseArchive(archive);

    IFile file = {0};
    u64 total;
    res = IFile_Open(&file, local, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, caminho), FS_OPEN_CREATE | FS_OPEN_WRITE);
    if (R_FAILED(res))
        return res;
    res = IFile_Write(&file, &total, dados, tamanho, FS_WRITE_FLUSH);
    if (R_SUCCEEDED(res))
        res = IFile_SetSize(&file, tamanho);
    IFile_Close(&file);

    return res;
}

Result RhArquivos_Apagar(const char *caminho)
{
    IFile file = {0};
    FS_ArchiveID local = RhArquivos_Local();
    if (R_FAILED(IFile_Open(&file, local, fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, caminho), FS_OPEN_READ)))
        return 0;
    IFile_Close(&file);

    FS_Archive archive;
    Result res = FSUSER_OpenArchive(&archive, local, fsMakePath(PATH_EMPTY, ""));
    if (R_FAILED(res))
        return res;
    res = FSUSER_DeleteFile(archive, fsMakePath(PATH_ASCII, caminho));
    FSUSER_CloseArchive(archive);
    return res;
}

s32 RhArquivos_Ler(const char *caminho, void *dados, u32 maximo)
{
    IFile file = {0};
    u64 tamanho = 0, lidos = 0;
    if (R_FAILED(IFile_Open(&file, RhArquivos_Local(), fsMakePath(PATH_EMPTY, ""), fsMakePath(PATH_ASCII, caminho), FS_OPEN_READ)))
        return -1;

    bool certo = R_SUCCEEDED(IFile_GetSize(&file, &tamanho)) && tamanho <= maximo
        && R_SUCCEEDED(IFile_Read(&file, &lidos, dados, (u32)tamanho)) && lidos == tamanho;
    IFile_Close(&file);
    return certo ? (s32)tamanho : -1;
}

void RhArquivos_AvisarFalha(const char *titulo, Result res)
{
    do
    {
        Draw_Lock();
        Draw_DrawString(10, 10, COLOR_TITLE, titulo);
        Draw_DrawFormattedString(10, 30, COLOR_WHITE, "N\xC6o deu para gravar a escolha (0x%08lx).\nNada mudou.\n\nAperte B para voltar.", (u32)res);
        Draw_FlushFramebuffer();
        Draw_Unlock();
    }
    while (!(waitInput() & KEY_B) && !menuShouldExit);
}
