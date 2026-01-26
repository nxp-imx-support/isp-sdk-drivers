# Copyright 2021-2022, 2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

# common build targets and rules
# to be included into particular target makefiles (e.g. build-isim-d.mk)

## remember output directory name
ODIR = $(notdir $(CURDIR))
## remember target platform
OS_DIR = $(filter-out build o d, $(subst -, ,$(ODIR)))
## setting output directory of kernel build system (Kbuild)
KO_BUILD_DIR = $(CURDIR)

## define the default target
.DEFAULT_GOAL := allsub

## fetch the projects build.mk
include $(CURDIR)/../build.mk

# object files from sources
OBJS = $(addsuffix .o,$(basename $(SRCS)))

.PHONY: clean clean_libs headdep doxy debug .headdep
.SILENT: clean

# remember libs are dependencies
SUBS += $(addsuffix _subs, $(LIBS))

# remember libs to be cleaned
CLEAN_SUBS += $(addsuffix _clean_subs, $(LIBS))

# postfix rule how to build object files from cpp files
.cpp.o:
	@echo $@:
	@echo "  "$<
	@$(CXX) $(IPATH) $(CXFLAGS) -c $< -o $@

# postfix rule how to build object files from c files
.c.o:
	@echo $@:
	@echo "  "$<
	@$(CC) $(IPATH) $(CCFLAGS) -c $< -o $@

## build library
$(OUT_LIB): headdep $(OBJS)
	@echo $@:
	@echo "  "$(OBJS)
	@ar rcs $@ $(OBJS)

## build application - forced rebuild each time
# $(OUT_APP): $(CCF_DEPS) headdep $(OBJS) $(LIBS)
$(OUT_APP): pre-build headdep $(OBJS) $(LIBS)
	@echo $@:
	@echo "  "$(OBJS)
	@echo "  "$(LIBS)
	@$(CXX) -o $@ $(OBJS) $(LIBS) $(CCF_LIBS_DIRS) $(CCF_LIBS) $(EXT_LIB_DIRS) $(EXT_LIBS)

# build static lib dependencies
%.a:
	$(MAKE) -C $(dir $@)

$(OUT_KO):
	$(info KDIR=$(KDIR) OS_DIR=$(OS_DIR))
	$(MAKE) -C $(KDIR) M=$(KO_BUILD_DIR) src=$(KO_SRC_DIR) V=1 modules OS_DIR=$(OS_DIR) CFLAGS_MODULE="$(KO_FLAGS)"


# force all dependencies rebuild
allsub: $(SUBS) $(OUT_LIB) $(OUT_APP) $(OUT_KO)

# build all dependencies
%_subs:
	$(MAKE) -C $(dir $@)

# pre-build depends on CMakeCache. If the timestamp of the cache file is older
# than
ifeq ($(BUILD_CCF),1)
pre-build: $(SDK_DIR)/modules/ccf/$(ODIR)/cmake_vm/CMakeCache.txt
	@echo ""
	@echo "Running cmake to build ccf library:"
	cmake --build $(SDK_DIR)/modules/ccf/$(ODIR)/cmake_vm
	cmake --install $(SDK_DIR)/modules/ccf/$(ODIR)/cmake_vm
else
pre-build:

endif

$(SDK_DIR)/modules/ccf/$(ODIR)/cmake_vm/CMakeCache.txt: $(SDK_DIR)/modules/ccf/CMakeLists.txt
	@echo "Running cmake to configure project"
	cmake -S $(SDK_DIR)/modules/ccf -B $(SDK_DIR)/modules/ccf/$(ODIR)/cmake_vm -G "Unix Makefiles" -DREV=$(REV) -DCCF_BUILD_TESTS=OFF -DCMAKE_INSTALL_PREFIX=$(SDK_DIR)/$(ODIR)/install -DPLATFORM=Linux

## clean
ifdef KO_SRC_DIR
clean:
	$(MAKE) -C $(KDIR) M=$(KO_BUILD_DIR) src=$(KO_SRC_DIR) V=1 clean OS_DIR=$(OS_DIR)
	rm -f $(OUT_APP) *.o *.a *.d $(KO_SRC_DIR)/*.o $(KO_SRC_DIR)/.*.o.cmd
else
clean:
	rm -f $(OUT_APP) *.o *.a *.d *.c *.h *.cpp *.hpp .headdep
endif

cleansub: $(CLEAN_SUBS) clean

# clean lib dependencies
%_clean_subs:
	$(MAKE) -C $(dir $@) clean

## build header dependencies
headdep: .headdep

## header dependencies only if any sources specified
# e.g. .ko build may have no src visible for this build system
ifdef SRCS
.headdep: $(SRCS)
	@rm -f "$@"
	@$(CXX) $(CXFLAGS) $(IPATH) -MM $^ > "$@"

# avoid use of header dependencies for clean and cleansub targets
ifeq ($(MAKECMDGOALS),clean)
else
ifeq ($(MAKECMDGOALS),cleansub)
else
ifeq ($(YOCTO),1)
else
# headdep inclusion is optional if file does not exist
-include .headdep
endif
endif
endif
endif

## doxygen documentation
DOXY_LIB = $(SDK_DIR)/docs/doxy/$(basename $(OUT_LIB))
DOXY_APP = $(SDK_DIR)/docs/doxy/$(basename $(OUT_APP))
doxy:
	@if [ ! -z $(OUT_LIB) ]; then if [ -d $(DOXY_LIB) ]; then cd $(DOXY_LIB)/; doxygen doxy.conf; else echo "No doxy folder: $(DOXY_LIB)"; fi; fi;
	@if [ ! -z $(OUT_APP) ]; then if [ -d $(DOXY_APP) ]; then cd $(DOXY_APP)/; doxygen doxy.conf;  else echo "No doxy folder: $(DOXY_LIB)"; fi; fi;

## debug target - prints each variable listed in V (e.g. run make debug V="CXX CXFLAGS")
debug:
	$(foreach v,$(V),$(warning $(v) = $($(v))))
