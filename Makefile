TARGET = ResidentEvilCol

UI_OBJS = src/main.o src/hal_video.o src/hal_audio.o src/hal_input.o src/menu_bgm.o \
          src/pops_launcher.o src/platform_detect.o src/trophies.o src/aspect_cfg.o src/emu_runner.o src/psp_compat.o

CORE_OBJS = src/core/r3000a.o src/core/misc.o src/core/plugins.o src/core/psxmem.o src/core/psxhw.o \
            src/core/psxcounters.o src/core/psxdma.o src/core/psxbios.o src/core/psxhle.o \
            src/core/psxevents.o src/core/psxcommon.o src/core/psxinterpreter.o \
            src/core/mdec.o src/core/decode_xa.o src/core/cdriso.o src/core/cdrom.o \
            src/core/ppf.o src/core/cheat.o src/core/sio.o src/core/pad.o src/core/gte.o \
            src/core/plugin_lib/plugin_lib.o src/core/plugin_lib/pl_sshot.o src/core/plugin_lib/perfmon.o \
            src/core/external_lib/ioapi.o src/core/external_lib/unzip.o \
            src/core/gpu/gpu_unai/gpulib_if.o src/core/gpu/gpulib/gpu.o src/core/gpu/gpulib/vout_port.o \
            src/core/spu/spu_pcsxrearmed/spu.o src/core/spu/spu_pcsxrearmed/dma.o \
            src/core/spu/spu_pcsxrearmed/freeze.o src/core/spu/spu_pcsxrearmed/out.o \
            src/core/spu/spu_pcsxrearmed/nullsnd.o src/core/spu/spu_pcsxrearmed/registers.o \
            src/core/spu/spu_pcsxrearmed/spu_psp.o \
            src/core/recompiler/mips/recompiler.o src/core/recompiler/mips/mips_codegen.o \
            src/core/recompiler/mips/mips_disasm.o src/core/recompiler/mips/mem_mapping.o \
            src/core/recompiler/mips/host_asm.o

OBJS = $(UI_OBJS) $(CORE_OBJS)

INCDIR = src src/core src/core/port/sdl src/core/gpu/gpu_unai src/core/spu/spu_pcsxrearmed src/core/plugin_lib src/core/external_lib src/core/recompiler/mips

COMMON_DEFS = -Dfopen64=fopen -Dftello64=ftello -Dfseeko64=fseeko -D_PSP_FW_VERSION=660 -UPSP -UPSP -DHAVE_PSP -DINLINE="static __inline__" \
              -DXA_HACK -DGPU_UNAI -DUSE_GPULIB -DUSE_BGR15 -DSPU_PCSXREARMED \
              -D__mips__ 

CFLAGS = -UPSP -O3 -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w $(COMMON_DEFS) -std=gnu99 -Wno-error=incompatible-pointer-types -Wno-error=implicit-function-declaration -Wno-error=int-conversion
CXXFLAGS = -UPSP -O3 -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w $(COMMON_DEFS) -fno-exceptions -fno-rtti -fpermissive
ASFLAGS = $(CFLAGS)

LIBDIR =
LIBS = -lpspgu -lpsputility -lpspgum -lpspaudio -lpspctrl -lpsprtc -lpsppower -lpspvshbridge -lpspsystemctrl_user -lpspdebug -lz -lm -lstdc++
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
