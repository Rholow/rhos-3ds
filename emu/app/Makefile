# Compila um executável do emulador: o app de app/ em volta de um núcleo.
# Uso: make NUCLEO=fceumm VERSAO=x BIBLIOTECA=<núcleo .a> SAIDA=<pasta>   (chamado pelo compilar.sh)
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error Compile pela raiz do repositório: tools/compilar.sh emu)
endif
include $(DEVKITARM)/3ds_rules

ALVO	:=	$(SAIDA)/rh-emu-$(NUCLEO)
FONTES	:=	$(wildcard comum/*.c ctr/*.c) nucleos/$(NUCLEO).c
OBJ	:=	$(patsubst %.c,$(SAIDA)/%.o,$(FONTES))

ARCH	:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS	:=	-g -O2 -std=gnu11 -Wall -Wextra -Werror -mword-relocations -ffunction-sections $(ARCH) \
		-D__3DS__ -DAPP_VERSAO=\"$(VERSAO)\" -Icomum -isystem $(LIBRETRO_H) \
		-isystem $(CTRULIB)/include
LDFLAGS	:=	-specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections -Wl,-Map,$(ALVO).map
LIBS	:=	$(BIBLIOTECA) -L$(CTRULIB)/lib -lcitro2d -lcitro3d -lctru -lm

all: $(ALVO).3dsx

$(ALVO).3dsx: $(ALVO).elf $(ALVO).smdh
	3dsxtool $< $@ --smdh=$(ALVO).smdh

$(ALVO).elf: $(OBJ) $(BIBLIOTECA)
	$(CC) $(LDFLAGS) $(OBJ) $(LIBS) -o $@

$(SAIDA)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)
.PHONY: all
