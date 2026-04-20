# ============================================================================
# TACTICAL RPG 3D — Makefile
# ============================================================================
# make          → compile raylib (si besoin) + compile le projet
# make run      → compile et lance
# make clean    → nettoie
# ============================================================================

TARGET   = TacticalRPG3D
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

LOGIC_DIR    = logic
RENDERER_DIR = renderer
BRIDGE_DIR   = bridge
BUILD_DIR    = build

# ── Raylib local ────────────────────────────────────────────────────────
RAYLIB_DIR    = raylib/src
RAYLIB_CFLAGS = -I$(RAYLIB_DIR)
RAYLIB_LIB    = $(RAYLIB_DIR)/libraylib.a
SYS_LIBS      = -lGL -lm -lpthread -ldl -lrt -lX11

# ── Fallback : raylib systeme ───────────────────────────────────────────
ifeq ($(wildcard $(RAYLIB_DIR)/raylib.h),)
    RAYLIB_CFLAGS := $(shell pkg-config --cflags raylib 2>/dev/null)
    RAYLIB_LIB    :=
    RAYLIB_LINK   := $(shell pkg-config --libs raylib 2>/dev/null)
    ifeq ($(RAYLIB_LINK),)
        RAYLIB_CFLAGS = -I/usr/local/include
        RAYLIB_LINK   = -L/usr/local/lib -lraylib
    endif
else
    RAYLIB_LINK = $(RAYLIB_LIB)
endif

INCLUDES = -I. -I$(LOGIC_DIR) -I$(RENDERER_DIR) -I$(BRIDGE_DIR) $(RAYLIB_CFLAGS)

SOURCES = main.cpp \
    $(LOGIC_DIR)/Agent.cpp $(LOGIC_DIR)/Guerrier.cpp $(LOGIC_DIR)/Archer.cpp \
    $(LOGIC_DIR)/Soigneur.cpp $(LOGIC_DIR)/ChefEquipe.cpp \
    $(LOGIC_DIR)/Environnement.cpp $(LOGIC_DIR)/Base.cpp

OBJECTS = $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

all: raylib_check dirs $(TARGET)
	@echo ""
	@echo "Compilation reussie ! → ./$(TARGET)"

# Compiler raylib local si present et pas encore compile
raylib_check:
ifneq ($(wildcard $(RAYLIB_DIR)/raylib.h),)
	@if [ ! -f "$(RAYLIB_LIB)" ]; then \
		echo "=== Compilation de raylib ==="; \
		cd $(RAYLIB_DIR) && $(MAKE) PLATFORM=PLATFORM_DESKTOP -j$$(nproc); \
	fi
endif

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(RAYLIB_LINK) $(SYS_LIBS)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

dirs:
	@mkdir -p $(BUILD_DIR)/$(LOGIC_DIR)

run: all
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all run clean dirs raylib_check
