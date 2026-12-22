/*
*   Nome e versão do RH Luma. É o único lugar para mudar os dois: o arm9 e a Rosalina leem daqui.
*
*   A versão do Luma3DS de base (13.5) é outra coisa e fica no compilar.sh. Ela vai para a memória
*   do MCU e para svcGetSystemInfo(0x10000, 0), que os homebrews consultam. Não troque uma pela outra.
*/

#pragma once

#define RH_LUMA_NOME    "RH Luma"
#define RH_LUMA_VERSAO  "0.1"
#define RH_LUMA_TITULO  RH_LUMA_NOME " " RH_LUMA_VERSAO
