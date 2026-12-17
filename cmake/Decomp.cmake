# Decomp build (NSMBU_DECOMP=ON).
# tools/decomp_build/gen.py writes the function list and the hook wrappers into the build directory.
# GEN_DIR must be the output of recomp.py --decomp-hooks with that list.
# The normal build does not compile vendor/decomp.

set(NSMBU_DECOMP_OUT "${CMAKE_BINARY_DIR}/decomp")

function(nsmbu_decomp_fetch dest url marker)
  if(NOT EXISTS "${marker}")
    message(STATUS "decomp build: cloning ${url}")
    execute_process(COMMAND git clone --depth 1 "${url}" "${dest}" RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
      message(FATAL_ERROR "decomp build: git clone ${url} failed")
    endif()
  endif()
endfunction()

function(nsmbu_decomp_prepare)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(out "${NSMBU_DECOMP_OUT}")
  set(third "")
  foreach(name TMPDIR TEMP TMP)
    if(NOT third AND DEFINED ENV{${name}} AND NOT "$ENV{${name}}" STREQUAL "")
      set(third "$ENV{${name}}")
    endif()
  endforeach()
  if(NOT third)
    if(WIN32)
      set(third "$ENV{LOCALAPPDATA}/Temp")
    else()
      set(third "/tmp")
    endif()
  endif()
  set(third "${third}/nsmbu-recomp")
  set(decomp_lib "${CMAKE_SOURCE_DIR}/vendor/decomp/lib")
  set(sead_root "${decomp_lib}/sead")
  if(NOT EXISTS "${sead_root}/engine/library/include/heap/seadDisposer.h")
    set(sead_root "${third}/sead")
    nsmbu_decomp_fetch("${sead_root}" "https://github.com/nsmbu/sead.git"
      "${sead_root}/engine/library/include/heap/seadDisposer.h")
  endif()
  set(ffl_root "${decomp_lib}/ffl")
  if(NOT EXISTS "${ffl_root}/include/nn/ffl.h")
    set(ffl_root "${third}/nw/FFL")
    nsmbu_decomp_fetch("${ffl_root}" "https://github.com/nsmbu/FFL.git"
      "${ffl_root}/include/nn/ffl.h")
  endif()
  set(lyt_root "${decomp_lib}/Lyt")
  if(NOT EXISTS "${lyt_root}/include/nw/lyt/lyt_Types.h")
    set(lyt_root "${third}/nw/Lyt")
    nsmbu_decomp_fetch("${lyt_root}" "https://github.com/nsmbu/Lyt.git"
      "${lyt_root}/include/nw/lyt/lyt_Types.h")
  endif()
  set(g3d_root "${decomp_lib}/G3d")
  if(NOT EXISTS "${g3d_root}/include/nw/g3d/res/g3d_ResFile.h")
    set(g3d_root "${third}/nw/G3d")
    nsmbu_decomp_fetch("${g3d_root}" "https://github.com/nsmbu/G3d.git"
      "${g3d_root}/include/nw/g3d/res/g3d_ResFile.h")
  endif()
  set(snd_root "${decomp_lib}/Snd")
  if(NOT EXISTS "${snd_root}/include/nw/snd/snd_SoundHandle.h")
    set(snd_root "${third}/nw/Snd")
    nsmbu_decomp_fetch("${snd_root}" "https://github.com/nsmbu/Snd.git"
      "${snd_root}/include/nw/snd/snd_SoundHandle.h")
  endif()
  set(sys_root "${decomp_lib}/Sys")
  if(NOT EXISTS "${sys_root}/include/nw/ut/ut_Memory.h")
    set(sys_root "${third}/nw/Sys")
    nsmbu_decomp_fetch("${sys_root}" "https://github.com/nsmbu/Sys.git"
      "${sys_root}/include/nw/ut/ut_Memory.h")
  endif()
  set(eft_root "${decomp_lib}/Eft")
  if(NOT EXISTS "${eft_root}/include/nw/eft/eft_EmitterSet.h")
    set(eft_root "${third}/nw/Eft")
    nsmbu_decomp_fetch("${eft_root}" "https://github.com/nsmbu/Eft.git"
      "${eft_root}/include/nw/eft/eft_EmitterSet.h")
  endif()
  set(drop_args)
  if(EXISTS "${CMAKE_SOURCE_DIR}/tools/decomp_build/drop.txt")
    set(drop_args --drop "${CMAKE_SOURCE_DIR}/tools/decomp_build/drop.txt")
  endif()
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/decomp_build/gen.py"
                          --out "${out}"
                          --root "${CMAKE_SOURCE_DIR}/vendor/decomp"
                          --hooks "${CMAKE_SOURCE_DIR}/recomp"
                          ${drop_args}
                  RESULT_VARIABLE rc OUTPUT_VARIABLE gen_out ERROR_VARIABLE gen_err)
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "decomp build: gen.py failed:\n${gen_out}\n${gen_err}")
  endif()
  message(STATUS "${gen_out}")
  set(list "${out}/decomp_hooks.txt")
  string(CONCAT fix "Translate the game code with the decomp function list:\n"
         "  python3 recomp/recomp.py GAME/code/red-pro2.rpx ${GEN_DIR} --decomp-hooks ${list}\n"
         "Keep the normal build's GEN_DIR unchanged. Use -DGEN_DIR=${CMAKE_SOURCE_DIR}/build/gen-decomp for this build.")
  if(NOT EXISTS "${GEN_DIR}/decomp_hooks.txt")
    message(FATAL_ERROR "NSMBU_DECOMP: ${GEN_DIR} is not decomp build code.\n${fix}")
  endif()
  file(SHA256 "${GEN_DIR}/decomp_hooks.txt" have)
  file(SHA256 "${list}" want)
  if(NOT have STREQUAL want)
    message(FATAL_ERROR "NSMBU_DECOMP: ${GEN_DIR} was made with another decomp function list.\n${fix}")
  endif()
  set(NSMBU_DECOMP_OUT "${out}" PARENT_SCOPE)
  set(NSMBU_DECOMP_THIRD "${third}" PARENT_SCOPE)
  set(NSMBU_DECOMP_SEAD "${sead_root}" PARENT_SCOPE)
  set(NSMBU_DECOMP_FFL "${ffl_root}" PARENT_SCOPE)
  set(NSMBU_DECOMP_LYT "${lyt_root}" PARENT_SCOPE)
  set(NSMBU_DECOMP_G3D "${g3d_root}" PARENT_SCOPE)
  set(NSMBU_DECOMP_SND "${snd_root}" PARENT_SCOPE)
  set(NSMBU_DECOMP_SYS "${sys_root}" PARENT_SCOPE)
  set(NSMBU_DECOMP_EFT "${eft_root}" PARENT_SCOPE)
endfunction()

function(nsmbu_decomp_link target)
  file(GLOB wraps CONFIGURE_DEPENDS "${NSMBU_DECOMP_OUT}/wrap_*.cpp")
  target_sources(${target} PRIVATE ${wraps} "${NSMBU_DECOMP_OUT}/slots.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/decomp/decomp.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/decomp/sdk_bridge.cpp")
  set(sead "${NSMBU_DECOMP_SEAD}")
  set(ffl "${NSMBU_DECOMP_FFL}")
  target_include_directories(${target} PRIVATE
    "${CMAKE_SOURCE_DIR}/tools/decomp_build/include"
    "${NSMBU_DECOMP_OUT}/cafe_shim"
    "${CMAKE_SOURCE_DIR}/vendor/decomp/include"
    "${sead}/engine/library/include"
    "${sead}/packages/agl/include"
    "${sead}/packages/nw_ptcl/library/include"
    "${NSMBU_DECOMP_LYT}/include"
    "${NSMBU_DECOMP_G3D}/include"
    "${NSMBU_DECOMP_SND}/include"
    "${NSMBU_DECOMP_SYS}/include"
    "${NSMBU_DECOMP_EFT}/include"
    "${ffl}/include")
  set_source_files_properties(${wraps} PROPERTIES
    COMPILE_OPTIONS "-w;-Wno-register;-fdelayed-template-parsing;-include;${CMAKE_SOURCE_DIR}/tools/decomp_build/host_prefix.h;-ffp-contract=off;-fno-fast-math;-fno-strict-aliasing;-fwrapv")
  target_compile_definitions(${target} PRIVATE NSMBU_DECOMP=1)
  target_sources(${target} PRIVATE
    "${CMAKE_SOURCE_DIR}/runtime/src/decomp/missing_stub.cpp"
    "${CMAKE_SOURCE_DIR}/runtime/src/decomp/missing_stubs.cpp")
endfunction()
