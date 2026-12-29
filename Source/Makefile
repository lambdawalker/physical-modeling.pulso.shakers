PRODUCT := Semilla
PRODUCT_MACRO := SEMILLA
# Shakers use the shared software surface and a cached CPU depth buffer.
PULSO_BGFX := 0
PULSO_VERSIONED_VST3 := 1
include vendor/pulso/common/mk/plugin.mk
ifneq ($(HAVE_DGL),true)
$(error A graphical DPF build is required for the Semilla editor)
endif
BUILD_CXX_FLAGS += -fno-fast-math
