# The game's logic on a PC, with a bot playing it (sim.c)
S ?= ../../src
O ?= obj
SRC = $(filter-out $(S)/main.c,$(wildcard $(S)/*.c))
sim$(X): sim.c routes.h $(SRC) $(wildcard $(S)/*.h) include/libdragon.h include/t3d/t3d.h
	@mkdir -p $(O)
	@$(MAKE) --no-print-directory -s $(patsubst $(S)/%.c,$(O)/%.o,$(SRC))
	gcc -O2 -std=gnu17 -w -DDEV_SIM -Iinclude -I$(S) -I. sim.c $(O)/*.o -lm -o $@
$(O)/%.o: $(S)/%.c $(wildcard $(S)/*.h) include/libdragon.h include/t3d/t3d.h
	gcc -O2 -g -std=gnu17 -w -DDEV_SIM -Iinclude -I$(S) -c $< -o $@
clean:
	rm -rf obj sim
# (an older version of the game: make S=.../src O=... X=_old)
.PHONY: clean
