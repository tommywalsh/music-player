# Settings that might need to be changed periodically
APP_NAME := music-player
MODULES := audio collection database ipc ui utils
CXX_SETTINGS := --std=c++20 -g

# Any module-specific rules should be set in that module's Makefile.portion

########################################################
# The rest of this file will only very rarely need to be changed,
# e.g. to fix build bugs or add new build steps
########################################################

.PHONY: api all clean

all: $(APP_NAME) $(SCANNER_NAME)


API_FILES := $(patsubst %, api/%.h, $(MODULES))
BUILD_DIRS := $(patsubst %, build/%, $(MODULES))

# List of all the Makefile.portions, from every module
MODULE_MAKES := $(patsubst %, src/%/Makefile.portion, $(MODULES))
MODULE_LIBS := $(patsubst %, build/%.a, $(MODULES))

# We use the "include/remake" strategy here. Basically, this Makefile creates (part of) itself.
# This makefile includes a file (Makefile.modules), which is assembled by running genmodules.sh,
# which uses modmake.template and each module's Makefile.portion to create make rules for each individual module.
#
# So, in some cases, the make process will auto-restart. It will
#    - Read the makefile, including an out-of-date Makefile.modules
#    - Realize that Makefile.modules is out-of-date
#    - Rebuild Makefile.modules
#    - Restart from scratch, this time reading the up-to-date version of Makefile.modules
Makefile.modules: $(MODULE_MAKES) ./genmodules.sh modmake.template
	./genmodules.sh $(MODULES)

include Makefile.modules


clean:
	rm api/*
	rm -r build/*
	rm Makefile.modules

api: $(API_FILES)

api/%.h: src/%/api.h
	cp $< $@

SYSTEM_LINK_OPTIONS := $(patsubst %, -l%, $(SYSTEM_LIBS))


# For now, we only have limited source files in applications. Just hardcode them instead of making generic build rules
build/$(APP_NAME)/main.o: src/applications/player/main.cpp $(API_FILES)
	mkdir -p build/$(APP_NAME)
	$(CXX) $(CXX_SETTINGS) -I api -c $< -o $@

$(APP_NAME): build/$(APP_NAME)/main.o $(MODULE_LIBS)
	$(CXX) $(CXX_SETTINGS) $< $(MODULE_LIBS) $(EXTRA_LINK_OPTIONS) $(SYSTEM_LINK_OPTIONS) -o $@
