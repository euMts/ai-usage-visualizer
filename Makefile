export PYTHONPATH := $(abspath .)/.tools
PIO := python3 -m platformio
CMAKE := .tools/cmake/data/bin/cmake
SCALE ?= auto
SIMULATOR := $(if $(filter Darwin,$(shell uname -s)),./build/visualizer.app/Contents/MacOS/visualizer,./build/visualizer)

.PHONY: setup simulator run firmware upload monitor wifi api api-remove test
setup:
	env -u PYTHONPATH python3 -m pip install --upgrade --target .tools -r tools/requirements.txt

simulator:
	$(CMAKE) -S . -B build -DCMAKE_BUILD_TYPE=Release $(if $(wildcard .tools/lvgl-8.3.11.tar.gz),-DLVGL_ARCHIVE=$(abspath .tools/lvgl-8.3.11.tar.gz)) $(if $(wildcard .tools/stb.tar.gz),-DSTB_ARCHIVE=$(abspath .tools/stb.tar.gz))
	$(CMAKE) --build build --parallel 6

run: simulator
	$(SIMULATOR) $(SCALE)

firmware:
	$(PIO) run

upload:
	$(PIO) run -t upload

wifi:
	python3 tools/wifi.py $(PORT)

api:
	python3 tools/usage_api.py install

api-remove:
	python3 tools/usage_api.py remove

test:
	python3 -m unittest discover -s tools

monitor:
	$(PIO) device monitor
