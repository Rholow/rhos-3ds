# Pedidos gravados

Pedidos de envio de verdade, guardados byte a byte como chegaram pela rede. Os testes do parser e do servidor partem deles. O conteúdo dos arquivos é inventado.

| Arquivo | Veio de | O que tem |
|---|---|---|
| `pequeno.http` | Chromium 159 | um arquivo de 11 bytes |
| `acentos.http` | Chromium 159 | nome com acento, travessão, japonês e aspas |
| `varios.http` | Chromium 159 | três arquivos num pedido só: um termina com quebra de linha, outro imita a fronteira e o último é vazio |
| `curl.http` | curl 8.5.0 | um campo comum antes do arquivo, `Expect: 100-continue` e aspas no nome |
| `grande.inicio.http`, `grande.fim.http` | Chromium 159 | começo e fim de um envio de 5 MB; o miolo é uma conta, refeita pelo teste |

O `.gitattributes` evita que o git mude as quebras de linha.
