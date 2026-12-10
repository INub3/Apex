CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -D_WIN32_WINNT=0x0600 -I$(INCDIR)
# -mwindows: sin ventana de consola. WinMain ya es el punto de entrada.
LDFLAGS = -mwindows -lwinhttp -luser32 -lgdi32 -lws2_32 -static

SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = bin

SOURCES = $(SRCDIR)/Main.cpp \
          $(SRCDIR)/DiscordBot.cpp \
          $(SRCDIR)/DiscordBotLogger.cpp \
          $(SRCDIR)/KeyLogger.cpp

OBJECTS = $(OBJDIR)/Main.o \
          $(OBJDIR)/DiscordBot.o \
          $(OBJDIR)/DiscordBotLogger.o \
          $(OBJDIR)/KeyLogger.o

TARGET = $(BINDIR)/Apex.exe

all: directories $(TARGET)

directories:
	@if not exist $(OBJDIR) mkdir $(OBJDIR)
	@if not exist $(BINDIR) mkdir $(BINDIR)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS)

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp $(wildcard $(INCDIR)/*.h)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@if exist $(OBJDIR) rmdir /s /q $(OBJDIR)
	@if exist $(BINDIR) rmdir /s /q $(BINDIR)

# Compilación directa en un solo paso (sin objetos intermedios)
build: directories
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET) $(LDFLAGS)

.PHONY: all clean directories build
