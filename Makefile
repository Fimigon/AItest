# make        builds the new game (v2)
# make run    builds and starts it
# make test   checks the maps and lets a bot finish the game
# make v1     builds the first version
.PHONY: v2 v1 run test clean
v2:
	$(MAKE) -C v2
v1:
	$(MAKE) -C v1
run test:
	$(MAKE) -C v2 $@
clean:
	$(MAKE) -C v2 clean
	$(MAKE) -C v1 clean
