TARGET = ResidentEvilCol

PCSX_OBJS = \
cores/pcsx/src/r3000a.o \
cores/pcsx/src/misc.o \
cores/pcsx/src/plugins.o \
cores/pcsx/src/psxmem.o \
cores/pcsx/src/psxhw.o \
cores/pcsx/src/psxcounters.o \
cores/pcsx/src/psxdma.o \
cores/pcsx/src/psxbios.o \
cores/pcsx/src/psxhle.o \
cores/pcsx/src/psxevents.o \
cores/pcsx/src/psxcommon.o \
cores/pcsx/src/psxinterpreter.o \
cores/pcsx/src/mdec.o \
cores/pcsx/src/decode_xa.o \
cores/pcsx/src/cdriso.o \
cores/pcsx/src/cdrom.o \
cores/pcsx/src/ppf.o \
cores/pcsx/src/cheat.o \
cores/pcsx/src/sio.o \
cores/pcsx/src/pad.o \
cores/pcsx/src/recompiler/mips/recompiler.o \
	cores/pcsx/src/recompiler/mips/host_asm.o \
	cores/pcsx/src/recompiler/mips/mem_mapping.o \
	cores/pcsx/src/recompiler/mips/mips_codegen.o \
	cores/pcsx/src/recompiler/mips/mips_disasm.o \
	cores/pcsx/src/gte.o \
cores/pcsx/src/gpu/gpu_unai/gpu.o \
cores/pcsx/src/spu/spu_pcsxrearmed/spu.o \
cores/pcsx/src/spu/spu_pcsxrearmed/dma.o \
cores/pcsx/src/spu/spu_pcsxrearmed/freeze.o \
cores/pcsx/src/spu/spu_pcsxrearmed/out.o \
cores/pcsx/src/spu/spu_pcsxrearmed/pspsnd.o \
cores/pcsx/src/spu/spu_pcsxrearmed/registers.o \
cores/pcsx/src/spu/spu_pcsxrearmed/adsr.o \
cores/pcsx/src/spu/spu_pcsxrearmed/reverb.o \
cores/pcsx/src/spu/spu_pcsxrearmed/xa.o \
cores/pcsx/src/plugin_lib/plugin_lib.o \
cores/pcsx/src/plugin_lib/pl_sshot.o \
	cores/pcsx/src/plugin_lib/perfmon.o \
cores/pcsx/src/external_lib/ioapi.o \
cores/pcsx/src/external_lib/unzip.o

OBJS = src/main.o src/hal_video.o src/hal_audio.o src/hal_input.o src/menu_bgm.o \
       src/pops_launcher.o src/platform_detect.o src/psx_runner.o src/trophies.o $(PCSX_OBJS)

INCDIR = src \
         cores/pcsx/src \
         cores/pcsx/src/port/psp \
         cores/pcsx/src/gpu/gpu_unai \
         cores/pcsx/src/recompiler/mips \
         cores/pcsx/src/spu/spu_pcsxrearmed \
         cores/pcsx/src/plugin_lib \
         cores/pcsx/src/external_lib

COMMON_DEFS = -D_PSP_FW_VERSION=660 -DPSP -DHAVE_PSP -DGPU_UNAI -DPSXREC -Dmips -DSPU_PCSXREARMED -DHAVE_NONE -DUSE_BGR15 -DTIME_IN_MSEC -DIOAPI_NO_64 \
              -DSPU_UPDATE_FREQ_DEFAULT=2 -DFORCED_XA_UPDATES_DEFAULT=1 \
              -DINLINE="static __inline__" -Dasm="__asm__ __volatile__"

CFLAGS = -O3 -ffast-math -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w -fsingle-precision-constant -fno-math-errno -fno-strict-aliasing $(COMMON_DEFS) -std=gnu99 -Wno-implicit-function-declaration -Wno-int-conversion -Wno-incompatible-pointer-types
CXXFLAGS = -O3 -ffast-math -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w -fsingle-precision-constant -fno-math-errno -fno-strict-aliasing $(COMMON_DEFS) -fno-exceptions -fno-rtti -fpermissive
ASFLAGS = $(CFLAGS)

LIBDIR =
LIBS = -lpspgu -lpsputility -lpspgum -lpspaudio -lpspctrl -lpsprtc -lpsppower -lpspvshbridge -lpspsystemctrl_user -lpspdebug -lz -lstdc++ -lm
LDFLAGS =

BUILD_PRX = 1
PSP_FW_VERSION = 660
PSP_LARGE_MEMORY = 1

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Resident Evil Classic Collection
PSP_EBOOT_ICON = assets/ICON0.PNG
PSP_EBOOT_PIC1 = assets/PIC1.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
