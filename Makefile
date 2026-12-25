# Builds page.wasm: smtc, unmodified, with the page around it. No JavaScript toolchain.
SMTC ?= ../smt-timing-compiler
LLVM ?= ../compilers/llvm-project
# libc++ has to match the compiler, so it comes from the same release.
YOSYS ?= yosys
CLANG    ?= clang++-20
LLVM_REF ?= origin/release/20.x

RT  := build/llvm
LIB := $(filter-out $(SMTC)/src/main.cc,$(wildcard $(SMTC)/src/*.cc))
CXXRT := $(addprefix $(RT)/libcxx/src/,algorithm.cpp functional.cpp hash.cpp stdexcept.cpp string.cpp verbose_abort.cpp) \
         $(addprefix $(RT)/libcxxabi/src/,cxa_aux_runtime.cpp cxa_default_handlers.cpp cxa_exception.cpp \
           cxa_exception_storage.cpp cxa_handlers.cpp cxa_personality.cpp cxa_virtual.cpp fallback_malloc.cpp \
           private_typeinfo.cpp stdlib_exception.cpp stdlib_new_delete.cpp stdlib_stdexcept.cpp stdlib_typeinfo.cpp)
OBJ := $(LIB:$(SMTC)/src/%.cc=build/smtc/%.o) $(CXXRT:$(RT)/%.cpp=build/rt/%.o) \
       build/unwind.o build/runtime.o build/math.o build/page.o build/flower.o build/meadow.o build/soil.o build/creatures.o build/oil.o build/kolam.o build/life.o

TARGET := --target=wasm32 -O2 -fwasm-exceptions -mbulk-memory -ffunction-sections -fdata-sections -DNDEBUG
SYS    := -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include
CXXINC := -nostdinc++ -isystem wasm/include -isystem $(RT)/libcxx/include -isystem $(RT)/libcxxabi/include
FLAGS  := $(TARGET) -std=c++20 -fno-c++-static-destructors $(CXXINC) -isystem $(RT)/libunwind/include $(SYS)
RTDEF  := -D_LIBCPP_BUILDING_LIBRARY -D_LIBCXXABI_BUILDING_LIBRARY -DLIBCXX_BUILDING_LIBCXXABI \
          -D_LIBCXXABI_HAS_NO_THREADS -DLIBCXXABI_NON_DEMANGLING_TERMINATE -DLIBCXXABI_SILENT_TERMINATE

.PHONY: all test paintings serve clean
all: page.wasm

# Memory starts big enough that drawing never grows it, which would detach the buffer the page is reading.
page.wasm: $(OBJ)
	wasm-ld-20 --no-entry --gc-sections --strip-all -z stack-size=1048576 --initial-memory=100663296 -o $@ $^

$(RT)/.stamp:
	@mkdir -p $(RT)
	git -C $(LLVM) archive $(LLVM_REF) libcxx/include libcxx/src libcxxabi/include libcxxabi/src \
	  libunwind/include libunwind/src | tar x -C $(RT)
	@touch $@

$(OBJ): $(RT)/.stamp $(wildcard wasm/include/*)

build/smtc/%.o: $(SMTC)/src/%.cc $(SMTC)/src/smtc.h $(SMTC)/src/match.h
	@mkdir -p $(@D)
	$(CLANG) $(FLAGS) -c -o $@ $<
build/rt/%.o: $(RT)/.stamp
	@mkdir -p $(@D)
	$(CLANG) $(FLAGS) $(RTDEF) -std=c++23 -w -I$(RT)/libcxx/src -c -o $@ $(RT)/$*.cpp
build/unwind.o: $(RT)/.stamp
	$(CLANG:clang++%=clang%) $(TARGET) -std=c23 -w -fdeclspec -D_LIBUNWIND_HAS_NO_THREADS -D_LIBUNWIND_IS_BAREMETAL \
	  -isystem wasm/include -isystem $(RT)/libunwind/include $(SYS) -c -o $@ $(RT)/libunwind/src/Unwind-wasm.c
build/runtime.o build/math.o: build/%.o: wasm/%.cc
	@mkdir -p $(@D)
	$(CLANG) $(FLAGS) -fno-builtin -Wall -c -o $@ $<
build/%.o: src/%.cc $(wildcard src/*.h) circuit/life.blif
	@mkdir -p $(@D)
	$(CLANG) $(FLAGS) -Wall -Wextra -Wno-c23-extensions -I$(SMTC)/src --embed-dir=circuit -c -o $@ $<

# The rule, from Verilog to gates. The result is checked in, so only a change to life.v needs Yosys.
circuit/life.blif: circuit/life.v
	$(YOSYS) -q -p "read_verilog $<; synth -flatten -top life; opt_clean; write_blif $@"

# Runs natively, against the smtc library.
test:
	@mkdir -p build
	$(MAKE) -C $(SMTC) build/libsmtc.a
	c++ -std=c++17 -Wall -I$(SMTC)/src -Isrc -o build/test tests/gather.cc src/gather.cc $(SMTC)/build/libsmtc.a
	./build/test $(SMTC)/examples
	c++ -std=c++17 -Wall -O1 -Isrc -o build/test-kolam tests/kolam.cc src/kolam.cc
	./build/test-kolam
	c++ -std=c++17 -Wall -O2 -Isrc -o build/test-meadow tests/meadow.cc src/meadow.cc src/oil.cc
	./build/test-meadow
	c++ -std=c++17 -Wall -O2 -Isrc -o build/test-soil tests/soil.cc src/soil.cc src/creatures.cc src/oil.cc
	./build/test-soil
	c++ -std=c++17 -Wall -O1 -I$(SMTC)/src -Isrc -o build/test-life tests/life.cc src/life.cc $(SMTC)/build/libsmtc.a
	./build/test-life

# The garden and the ground, as pictures. They are checked in, so only a change to them or to the words needs Chrome and Node.
paintings: page.wasm
	node --experimental-websocket paintings/paint.mjs

serve: page.wasm
	python3 -m http.server 8080

clean:
	rm -rf build page.wasm
