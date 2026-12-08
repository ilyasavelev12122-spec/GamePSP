TARGET = game
OBJS = main.o

CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti -std=c++11
ASFLAGS = $(CFLAGS)

LIBDIR =
# Оставляем только дисплей и контроллер
LIBS = -lpspgu -lpspgum -lpspctrl -lpspdisplay -lpspsdk -lc -lpspuser -lpspkernel
LDFLAGS =

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Sniper New Australia

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
