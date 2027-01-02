TARGET = ResidentEvilCol
OBJS = src/main.o src/hal_video.o src/hal_audio.o src/hal_input.o src/menu_bgm.o \
       src/pops_launcher.o src/platform_detect.o src/trophies.o

INCDIR = src
COMMON_DEFS = -D_PSP_FW_VERSION=660 -DPSP -DHAVE_PSP -DINLINE="static __inline__"

CFLAGS = -O3 -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w $(COMMON_DEFS) -std=gnu99
CXXFLAGS = -O3 -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w $(COMMON_DEFS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

LIBDIR =
LIBS = -lpspgu -lpsputility -lpspgum -lpspaudio -lpspctrl -lpsprtc -lpsppower -lpspvshbridge -lpspsystemctrl_user -lpspdebug -lm
LDFLAGS =

# BUILD_PRX disabled for large static BSS
PSP_FW_VERSION = 660
PSP_LARGE_MEMORY = 1

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Resident Evil Classic Collection
PSP_EBOOT_ICON = assets/ICON0.PNG
PSP_EBOOT_PIC1 = assets/PIC1.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
