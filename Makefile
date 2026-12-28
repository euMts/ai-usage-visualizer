export PYTHONPATH := $(abspath .)/.tools
PIO := python3 -m platformio
CMAKE := .tools/cmake/data/bin/cmake
SCALE ?= auto

.PHONY: setup simulator run firmware upload monitor wifi
setup:
	python3 -m pip install --upgrade --target .tools -r tools/requirements.txt

simulator:
	$(CMAKE) -S . -B build -DCMAKE_BUILD_TYPE=Release $(if $(wildcard .tools/lvgl-8.3.11.tar.gz),-DLVGL_ARCHIVE=$(abspath .tools/lvgl-8.3.11.tar.gz))
	$(CMAKE) --build build --parallel 6

run: simulator
	./build/visualizer.app/Contents/MacOS/visualizer $(SCALE)

firmware:
	$(PIO) run

upload:
	$(PIO) run -t upload

wifi:
	python3 tools/wifi.py $(PORT)

monitor:
	$(PIO) device monitor
