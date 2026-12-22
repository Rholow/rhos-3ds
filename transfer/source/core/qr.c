#include "qr.h"

bool qr_gerar(Qr *qr, const char *texto)
{
    // Correção mínima LOW com boost: usa a mais forte que couber sem aumentar o QR Code,
    // e módulos maiores são mais fáceis de ler na tela do 3DS.
    uint8_t rascunho[sizeof qr->dados];
    bool ok = qrcodegen_encodeText(texto, rascunho, qr->dados, qrcodegen_Ecc_LOW,
                                   1, QR_VERSAO_MAX, qrcodegen_Mask_AUTO, true);
    qr->lado = ok ? qrcodegen_getSize(qr->dados) : 0;
    return ok;
}

bool qr_escuro(const Qr *qr, int x, int y)
{
    return qrcodegen_getModule(qr->dados, x, y);
}

int qr_modulo(const Qr *qr, int area)
{
    return area / (qr->lado + 2 * QR_BORDA);
}
