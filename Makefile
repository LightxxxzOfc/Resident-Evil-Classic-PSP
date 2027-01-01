TARGET = ResidentEvilCol
PCSX_OBJS = \
cores/pcsx/libpcsxcore/cdriso.o cores/pcsx/libpcsxcore/cdrom.o cores/pcsx/libpcsxcore/cdrom-async.o \
cores/pcsx/libpcsxcore/cheat.o cores/pcsx/libpcsxcore/database.o cores/pcsx/libpcsxcore/decode_xa.o \
cores/pcsx/libpcsxcore/disr3000a.o cores/pcsx/libpcsxcore/gpu.o cores/pcsx/libpcsxcore/gte.o \
cores/pcsx/libpcsxcore/gte_divider.o cores/pcsx/libpcsxcore/gte_nf.o cores/pcsx/libpcsxcore/mdec.o \
cores/pcsx/libpcsxcore/misc.o cores/pcsx/libpcsxcore/pad.o cores/pcsx/libpcsxcore/plugins.o \
cores/pcsx/libpcsxcore/ppf.o cores/pcsx/libpcsxcore/psxbios.o cores/pcsx/libpcsxcore/psxcommon.o \
cores/pcsx/libpcsxcore/psxcounters.o cores/pcsx/libpcsxcore/psxdma.o cores/pcsx/libpcsxcore/psxevents.o \
cores/pcsx/libpcsxcore/psxhw.o cores/pcsx/libpcsxcore/psxinterpreter.o cores/pcsx/libpcsxcore/psxmem.o \
cores/pcsx/libpcsxcore/r3000a.o cores/pcsx/libpcsxcore/sio.o cores/pcsx/libpcsxcore/spu.o \
cores/pcsx/gpulib/gpu.o cores/pcsx/gpulib/gpu_async.o cores/pcsx/gpulib/prim.o cores/pcsx/gpulib/vout_pl.o \
cores/pcsx/gpu_unai/gpulib_if.o \
cores/pcsx/dfsound/adsr.o cores/pcsx/dfsound/dma.o cores/pcsx/dfsound/freeze.o \
cores/pcsx/dfsound/nullsnd.o cores/pcsx/dfsound/out.o cores/pcsx/dfsound/psp_out.o \
cores/pcsx/dfsound/registers.o cores/pcsx/dfsound/reverb.o cores/pcsx/dfsound/spu.o cores/pcsx/dfsound/xa.o

OBJS = src/main.o src/hal_video.o src/hal_audio.o src/hal_input.o src/menu_bgm.o \
       src/pops_launcher.o src/platform_detect.o src/psx_runner.o src/trophies.o $(PCSX_OBJS)

INCDIR = src cores/pcsx/include cores/pcsx/libpcsxcore cores/pcsx/gpulib cores/pcsx/gpu_unai cores/pcsx/dfsound cores/pcsx/frontend
CFLAGS = -O2 -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w -fsingle-precision-constant -fno-math-errno -fno-strict-aliasing -D_PSP_FW_VERSION=660 -DPSP -DHAVE_PSP -DGPU_UNAI_NO_OLD -std=gnu99 -Wno-implicit-function-declaration -Wno-int-conversion
CXXFLAGS = -O2 -march=allegrex -mtune=allegrex -mfp32 -mgp32 -DNDEBUG -G0 -w -fsingle-precision-constant -fno-math-errno -fno-strict-aliasing -D_PSP_FW_VERSION=660 -DPSP -DHAVE_PSP -DGPU_UNAI_NO_OLD -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

LIBDIR =
LIBS = -lpspgu -lpsputility -lpspgum -lpspaudio -lpspctrl -lpsprtc -lpsppower -lpspvshbridge -lpspdebug -lstdc++ -lm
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
