# Baseado no template oficial do devkitPro (3ds-examples, templates/application).
# Tudo sai em build/, que é apagada a cada compilação: só o build mais novo fica guardado.
#---------------------------------------------------------------------------------
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error Compile pela raiz do repositório: tools/compilar.sh transfer)
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

#---------------------------------------------------------------------------------
# O app
#---------------------------------------------------------------------------------
VERSAO		:=	0.3.0
TARGET		:=	3ds-transfer
BUILD		:=	build
# Os .o ficam todos juntos em build/: não repita nome de arquivo entre as pastas.
SOURCES		:=	source source/core source/third_party/qrcodegen
INCLUDES	:=	include source/core source/third_party/qrcodegen
GRAPHICS	:=	gfx
# A romfs só entra quando tiver algum arquivo (o .gitkeep não conta).
ROMFS		:=	$(if $(wildcard romfs/*),romfs)

export APP_TITLE	:=	3ds-transfer
export APP_DESCRIPTION	:=	Envio de arquivos por QR Code
export APP_AUTHOR	:=	Rholow

#---------------------------------------------------------------------------------
# Opções do compilador
#---------------------------------------------------------------------------------
ARCH	:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS	:=	-g -Wall -Wextra -O2 -std=gnu11 -mword-relocations \
			-ffunction-sections $(ARCH)
CFLAGS	+=	$(INCLUDE) -D__3DS__ -DAPP_VERSAO=\"$(VERSAO)\"

ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections -Wl,-Map,$(notdir $*.map)

LIBS	:=	-lcitro2d -lcitro3d -lctru -lm
LIBDIRS	:=	$(CTRULIB) $(PORTLIBS)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(BUILD)/$(TARGET)
export TOPDIR	:=	$(CURDIR)
export DEPSDIR	:=	$(CURDIR)/$(BUILD)
export VPATH	:=	$(foreach dir,$(SOURCES) $(GRAPHICS),$(CURDIR)/$(dir))
export LD	:=	$(CC)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
PICAFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.v.pica)))
GFXFILES	:=	$(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))

export T3XFILES		:=	$(GFXFILES:.t3s=.t3x)
export OFILES_SOURCES	:=	$(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES_BIN	:=	$(PICAFILES:.v.pica=.shbin.o) $(addsuffix .o,$(T3XFILES))
export OFILES		:=	$(OFILES_BIN) $(OFILES_SOURCES)
export HFILES		:=	$(PICAFILES:.v.pica=_shbin.h) $(GFXFILES:.t3s=.h)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)
export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

# Sem gfx/icon.png, vale o ícone padrão da libctru.
ifneq ($(wildcard $(GRAPHICS)/icon.png),)
export APP_ICON	:=	$(TOPDIR)/$(GRAPHICS)/icon.png
endif

export _3DSXDEPS	:=	$(OUTPUT).smdh
export _3DSXFLAGS	+=	--smdh=$(OUTPUT).smdh $(if $(ROMFS),--romfs=$(CURDIR)/$(ROMFS))

.PHONY: all clean

all:
	@rm -rf $(BUILD)
	@mkdir -p $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@rm -rf $(BUILD)

#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------

$(OUTPUT).3dsx	:	$(OUTPUT).elf $(_3DSXDEPS)

$(OFILES_SOURCES) : $(HFILES)

# Código de terceiros, sem alteração: estes avisos do -Wextra são inofensivos.
qrcodegen.o	:	CFLAGS += -Wno-type-limits

$(OUTPUT).elf	:	$(OFILES)

.PRECIOUS	:	%.t3x %.shbin

%.t3x.o	%_t3x.h :	%.t3x
	$(SILENTMSG) $(notdir $<)
	$(bin2o)

%.shbin.o %_shbin.h : %.shbin
	$(SILENTMSG) $(notdir $<)
	$(bin2o)

-include $(DEPSDIR)/*.d

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
