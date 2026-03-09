# ─── Makefile — Mini E-Commerce System Backend ───────────────────
# Targets:  all         Build CLI executable
#           clean       Remove build artifacts
#           run         Build and run CLI
#           dirs        Create the data/ directory
# Usage:    make             (default: build CLI)
#           make run         (build + run)
# ─────────────────────────────────────────────────────────────────

CC      = gcc
CFLAGS  = -Wall -Wextra -pedantic -std=c99 -g -I./include
LDFLAGS = -lm

# Executable name (auto-detects Windows by .exe)
ifeq ($(OS),Windows_NT)
    TARGET = ecommerce_cli.exe
    RM     = del /Q
else
    TARGET = ecommerce_cli
    RM     = rm -f
endif

# Source files (all .c except future phases like db.c, api.c)
SRCS = src/product.c \
       src/user.c    \
       src/cart.c    \
       src/order.c   \
       src/main_cli.c

OBJS = $(SRCS:.c=.o)

# ─── Rules ───────────────────────────────────────────────────────

.PHONY: all clean run dirs

all: dirs $(TARGET)

dirs:
	@if not exist data mkdir data 2>nul || true

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo.
	@echo  Build successful: $(TARGET)
	@echo  Run with: $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

run: all
	./$(TARGET)

clean:
	$(RM) src\*.o
	$(RM) $(TARGET)
	@echo  Cleaned build artifacts.
