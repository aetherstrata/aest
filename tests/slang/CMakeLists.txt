# Spike: compiles a Slang shader to SPIR-V at build time; aest_compile_shaders
# validates it with spirv-val, so an invalid module fails the build. Moves to
# libs/shader/tests once aest.shader exists.

include(SlangShaders)

aest_compile_shaders(aest_slang_test_shaders SOURCES triangle.slang)
