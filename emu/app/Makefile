# Compila um executável do emulador: o app de app/ em volta de um núcleo.
# Uso: make NUCLEO=fceumm VERSAO=x BIBLIOTECA=<núcleo .a> SAIDA=<pasta>   (chamado pelo compilar.sh)
# Sem NUCLEO, compila o menu, que não leva núcleo nenhum.
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error Compile pela raiz do repositório: tools/compilar.sh emu)
endif
include $(DEVKITARM)/3ds_rules

ifeq ($(strip $(NUCLEO)),)
ALVO	:=	$(SAIDA)/rh-emu
FONTES	:=	$(filter-out comum/nucleo.c $(addprefix ctr/,main.c audio.c salvador.c states.c atalhos_tela.c),$(wildcard comum/*.c ctr/*.c)) menu/main.c
else
ALVO	:=	$(SAIDA)/rh-emu-$(NUCLEO)
FONTES	:=	$(wildcard comum/*.c ctr/*.c) nucleos/$(NUCLEO).c
endif
OBJ	:=	$(patsubst %.c,$(SAIDA)/%.o,$(FONTES)) $(SAIDA)/crt_shbin.o

ARCH	:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS	:=	-g -O2 -std=gnu11 -Wall -Wextra -Werror -mword-relocations -ffunction-sections $(ARCH) \
		-D__3DS__ -DAPP_VERSAO=\"$(VERSAO)\" -Icomum -Ictr -I$(SAIDA) -isystem $(LIBRETRO_H) \
		-isystem $(CTRULIB)/include
LDFLAGS	:=	-specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections -Wl,-Map,$(ALVO).map
LIBS	:=	$(BIBLIOTECA) -L$(CTRULIB)/lib -lcitro2d -lcitro3d -lctru -lm

# Núcleos em C++ precisam da biblioteca do C++.
LIGADOR	:=	$(CXX)

all: $(ALVO).3dsx

$(ALVO).3dsx: $(ALVO).elf $(ALVO).smdh
	3dsxtool $< $@ --smdh=$(ALVO).smdh

$(ALVO).elf: $(OBJ) $(BIBLIOTECA)
	$(LIGADOR) $(LDFLAGS) $(OBJ) $(LIBS) -o $@

$(SAIDA)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# O shader vira uma lista de bytes dentro do programa.
$(SAIDA)/crt_shbin.o: ctr/crt.v.pica
	picasso -o $(SAIDA)/crt.shbin $<
	bin2s -a 4 -H $(SAIDA)/crt_shbin.h $(SAIDA)/crt.shbin | $(CC) $(ARCH) -x assembler-with-cpp -c - -o $@
$(SAIDA)/ctr/crt.o: $(SAIDA)/crt_shbin.o

-include $(OBJ:.o=.d)
.PHONY: all
