#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// O maior é "http://255.255.255.255:65535".
#define ENDERECO_TAMANHO 32

// Os IPs aqui estão na ordem da rede, como a gethostid() devolve.

// Falso para o que o sistema devolve quando não há rede que o celular alcance:
// 0.0.0.0, 255.255.255.255, 127.x.x.x e 169.254.x.x (sem resposta do roteador).
bool endereco_ip_valido(uint32_t ip);

// Verdadeiro só para as redes locais: 10.x.x.x, 172.16.x.x a 172.31.x.x e 192.168.x.x.
bool endereco_rede_local(uint32_t ip);

// Monta "http://IP:porta", com o protocolo dado. Falso se não couber.
bool endereco_montar(char *saida, size_t tamanho, const char *protocolo, uint32_t ip, int porta);
