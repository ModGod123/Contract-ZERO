# CONTRACT: ZERO - GNU Make build (GCC on Linux, MinGW-w64 for Windows x64)
#   make deps      download raylib 5.5 + Box2D 3.1 (checksummed)
#   make linux     build/linux/ContractZero
#   make windows   build/windows/ContractZero.exe (static, no DLLs)
#   make test      run the automated bot headless
#   make wine-test run the Windows build's bot under Wine
#   make package   dist/ContractZero-Windows-x64.zip
RAYLIB := third_party/raylib-5.5
BOX2D  := third_party/box2d-3.1.0
RAYLIB_SHA := aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
BOX2D_SHA  := 7fac19801485efb31ee3745b2284d9d4601f9e8138a3383a7b0df6d788ea5785

SRC  := $(wildcard src/*.cpp)
HDR  := $(wildcard include/*.hpp)
SHD  := $(wildcard shaders/*)
RLC  := rcore rshapes rtextures rtext rmodels raudio utils rglfw
B2C  := $(notdir $(basename $(wildcard $(BOX2D)/src/*.c)))

INC      := -Iinclude -Ibuild/gen -I$(RAYLIB)/src -I$(BOX2D)/include
CXXFLAGS := -std=c++20 -O2 -Wall -Wno-missing-field-initializers -Wno-unused-parameter -Wno-misleading-indentation $(INC)
RLFLAGS  := -std=gnu99 -O2 -w -DPLATFORM_DESKTOP_GLFW -DGRAPHICS_API_OPENGL_33 -I$(RAYLIB)/src -I$(RAYLIB)/src/external/glfw/include
B2FLAGS  := -std=gnu17 -O2 -w -DNDEBUG -I$(BOX2D)/include -I$(BOX2D)/src

L := build/linux
W := build/windows
WCC  := x86_64-w64-mingw32-gcc
WCXX := x86_64-w64-mingw32-g++
WRES := x86_64-w64-mingw32-windres

.PHONY: all linux windows deps test wine-test package clean
all: linux
linux: $(L)/ContractZero
windows: $(W)/ContractZero.exe

deps:
	@mkdir -p third_party
	cd third_party && [ -d raylib-5.5 ] || { curl -fsSL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz -o raylib.tgz && echo "$(RAYLIB_SHA)  raylib.tgz" | sha256sum -c && tar xzf raylib.tgz; }
	cd third_party && [ -d box2d-3.1.0 ] || { curl -fsSL https://github.com/erincatto/box2d/archive/refs/tags/v3.1.0.tar.gz -o box2d.tgz && echo "$(BOX2D_SHA)  box2d.tgz" | sha256sum -c && tar xzf box2d.tgz; }

# GLSL is compiled into the executable so the .exe stands alone
build/gen/shaders_embedded.hpp: $(SHD)
	@mkdir -p build/gen
	@{ echo "#pragma once"; for f in $(SHD); do echo "inline const char* SH_$$(basename $$f | tr . _) = R\"GLSL("; cat $$f; echo ")GLSL\";"; done; } > $@

$(L)/%.o: src/%.cpp $(HDR) build/gen/shaders_embedded.hpp
	@mkdir -p $(L); echo "  CXX $<"; g++ $(CXXFLAGS) -c $< -o $@
$(L)/rl_%.o: $(RAYLIB)/src/%.c
	@mkdir -p $(L); gcc $(RLFLAGS) -D_GLFW_X11 -c $< -o $@
$(L)/b2_%.o: $(BOX2D)/src/%.c
	@mkdir -p $(L); gcc $(B2FLAGS) -c $< -o $@
$(L)/ContractZero: $(SRC:src/%.cpp=$(L)/%.o) $(RLC:%=$(L)/rl_%.o) $(B2C:%=$(L)/b2_%.o)
	g++ $^ -o $@ -lGL -lm -lpthread -ldl -lrt -lX11

$(W)/%.o: src/%.cpp $(HDR) build/gen/shaders_embedded.hpp
	@mkdir -p $(W); echo "  WCXX $<"; $(WCXX) $(CXXFLAGS) -c $< -o $@
$(W)/rl_%.o: $(RAYLIB)/src/%.c
	@mkdir -p $(W); $(WCC) $(RLFLAGS) -c $< -o $@
$(W)/b2_%.o: $(BOX2D)/src/%.c
	@mkdir -p $(W); $(WCC) $(B2FLAGS) -c $< -o $@
$(W)/app.res.o: tools/app.rc tools/app.ico
	@mkdir -p $(W); $(WRES) -Itools $< $@
$(W)/ContractZero.exe: $(SRC:src/%.cpp=$(W)/%.o) $(RLC:%=$(W)/rl_%.o) $(B2C:%=$(W)/b2_%.o) $(W)/app.res.o
	$(WCXX) $^ -o $@ -static -mwindows -lopengl32 -lgdi32 -lwinmm -lole32 -luuid
	x86_64-w64-mingw32-strip $@

test: linux
	sh tests/run_tests.sh $(L)/ContractZero
wine-test: windows
	sh tests/run_tests.sh "env -i PATH=$(PATH) HOME=$(HOME) DISPLAY=$(DISPLAY) WINEDEBUG=-all wine $(W)/ContractZero.exe" quick

package: windows
	rm -rf build/pkg && mkdir -p build/pkg/ContractZero dist
	cp $(W)/ContractZero.exe build/pkg/ContractZero/
	cp README.md DEVELOPMENT.md LICENSE-THIRD-PARTY.txt build/pkg/ContractZero/
	cd build/pkg && rm -f ../../dist/ContractZero-Windows-x64.zip && zip -qr9 ../../dist/ContractZero-Windows-x64.zip ContractZero

clean:
	rm -rf build
