# Origem dos componentes do 3ds-transfer

As bibliotecas do devkitPro são baixadas do repositório oficial na hora do build. O qrcodegen fica em `source/third_party/`, sem alteração. A lista das ferramentas do grupo está em docs/origem.md, na raiz.

| Componente | Versão | Origem | Licença | Uso |
|---|---|---|---|---|
| libctru | a mais nova no build | https://github.com/devkitPro/libctru | zlib | ligada no app, inclusive o ícone padrão |
| citro3d | a mais nova no build | https://github.com/devkitPro/citro3d | zlib | ligada no app |
| citro2d | a mais nova no build | https://github.com/devkitPro/citro2d | zlib | ligada no app |
| Template de Makefile | ramo master | https://github.com/devkitPro/3ds-examples (templates/application) | domínio público (README do repositório) | base do transfer/Makefile |
| qrcodegen (C) | tag `v1.8.0`, commit `720f62bddb7226106071d4728c292cb1df519ceb` | https://github.com/nayuki/QR-Code-generator/releases/tag/v1.8.0 (pasta `c/`) | MIT | gera o QR Code; em `source/third_party/qrcodegen/`, com a licença |

O ícone, o banner e o som de `gfx/` são nossos, feitos por `tools/arte.py` com o Pillow 13.0.0 (https://github.com/python-pillow/Pillow, licença MIT-CMU). O banner usa letras da fonte Inter (https://github.com/rsms/inter, licença OFL 1.1), que entram só como desenho: o arquivo da fonte não está no repositório.

## Só no teste

| Componente | Versão | Origem | Licença | Uso |
|---|---|---|---|---|
| python-qrcode | 8.3.1 | https://github.com/lincolnloop/python-qrcode | BSD-3-Clause | gerou o resultado esperado em `testes/qr_esperado.h`; o programa não está no repositório |

O FTP (T4) é código próprio, em `source/core/ftp.c`. Nenhuma parte do [ftpd](https://github.com/mtheall/ftpd) (GPL-3.0) foi usada.
