#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "qrcodegen.h"

#define QR_VERSAO_MAX 4 // até 78 caracteres: sobra para qualquer endereço IP:porta
#define QR_BORDA      4 // módulos claros em volta, o mínimo do padrão

typedef struct {
    int lado; // módulos por lado, sem a borda
    uint8_t dados[qrcodegen_BUFFER_LEN_FOR_VERSION(QR_VERSAO_MAX)];
} Qr;

// Falso se o texto não couber.
bool qr_gerar(Qr *qr, const char *texto);

bool qr_escuro(const Qr *qr, int x, int y);

// Maior módulo, em pixels inteiros, para o QR Code com a borda caber na área.
int qr_modulo(const Qr *qr, int area);
