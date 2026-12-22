CC=g++
CCFlags=-std=c++17 -O3 -Wall -Wextra -I./src -pthread

tmpDir=./tmp/
binDir=./bin/
srcDir=./src/

target=main
srcFiles:=$(shell find $(srcDir) -name '*.cc' -o -name '*.c')
objs:=$(patsubst $(srcDir)%, $(tmpDir)%, $(patsubst %.c, %.o, $(patsubst %.cc, %.o, $(srcFiles))))

all: init $(tmpDir)$(target)

init:
	@mkdir -p $(tmpDir) $(binDir)
	@echo compile $(objs)
	@echo build $(tmpDir)$(target)

$(tmpDir)$(target): $(objs)
	@echo "---- build $@ ----"
	$(CC) $(CCFlags) -o $@ $^
	@echo .

$(tmpDir)%.o: $(srcDir)%.cc
	@mkdir -p $(dir $@)
	@echo "---- Compile $< ----"
	$(CC) $(CCFlags) -o $@ -c $<
	@echo .

$(tmpDir)%.o: $(srcDir)%.c
	@mkdir -p $(dir $@)
	@echo "---- Compile $< ----"
	$(CC) $(CCFlags) -o $@ -c $<
	@echo .

clean:
	rm -rf $(tmpDir) $(binDir)

install: all
	@echo "--- install binaries ... $(target)"
	cp -p $(tmpDir)$(target) $(binDir)
