# Makefile for Rogue Survivor
# C + raylib 2D Roguelike Shooter Game
#
# Usage:
#   make          - Build
#   make clean    - Remove build artifacts
#   make run      - Build and run
#
# Requires raylib installed at C:/raylib/raylib-6.0_win64_mingw-w64/

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c99
LDFLAGS =

# raylib include / lib paths
RAYLIB_INC = -IC:/raylib/raylib-6.0_win64_mingw-w64/include
RAYLIB_LIB = -LC:/raylib/raylib-6.0_win64_mingw-w64/lib
RAYLIB_LIBS = -lraylibdll -lopengl32 -lgdi32 -lwinmm -lm

# Source files
SRCS = main.c player.c enemy.c bullet.c upgrade.c drop.c game.c utils.c
OBJS = $(SRCS:.c=.o)

TARGET = RogueSurvivor.exe

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(RAYLIB_LIB) $(RAYLIB_LIBS)

%.o: %.c
	$(CC) $(CFLAGS) $(RAYLIB_INC) -c $< -o $@

clean:
	del /f /q $(OBJS) $(TARGET) 2>nul || rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
