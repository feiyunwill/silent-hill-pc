// GPUs inside the processor by the names their drivers give (src/render/gpu/software_gl.h).
#include "render/gpu/software_gl.h"

#include "framework/sh_test.h"

using sh::gpu::is_integrated_adapter;

SH_TEST(adapter_names_of_integrated_gpus) {
    for (const char* name :
         {"Intel(R) Iris(R) Xe Graphics", "Intel(R) UHD Graphics 620", "Intel(R) HD Graphics 4000",
          "Intel(R) Arc(TM) Graphics", "Intel(R) Arc(TM) 140V GPU (16GB)", "Mesa Intel(R) UHD Graphics 770 (ADL-S GT1)",
          "AMD Radeon(TM) Graphics", "AMD Radeon(TM) Vega 8 Graphics", "AMD Radeon 780M Graphics",
          "AMD Radeon Graphics (radeonsi, renoir, LLVM 19.1)", "Apple M2"})
        SH_CHECK(is_integrated_adapter(name));
    for (const char* name : {"NVIDIA GeForce GTX 1650/PCIe/SSE2", "AMD Radeon RX 580", "AMD Radeon RX 6600 XT",
                             "Radeon RX Vega 56", "AMD Radeon Pro WX 5100 Graphics", "Intel(R) Arc(TM) A770 Graphics",
                             "Intel(R) Arc(TM) B580 Graphics", "llvmpipe (LLVM 19.1, 256 bits)", ""})
        SH_CHECK(!is_integrated_adapter(name));
}
