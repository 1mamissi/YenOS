.PHONY: all run test
all:
	$(MAKE) -C src pc
run: all
	sh Run.sh
test: all
	python3 src/tests/pc.py
