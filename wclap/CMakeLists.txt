# ChowKick as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations.
# Submodules it needs: chowdsp_utils, chowdsp_wdf and tuning-library. Not JUCE, MTS-ESP or clap-juce-extensions, nor
# foleys_gui_magic: that is the free version in this folder, see NOTES.md.
cmake_minimum_required(VERSION 3.25)
project(chowkick-wclap VERSION 1.2.0 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="ChowKick" JucePlugin_Desc="ChowKick" JucePlugin_Manufacturer="chowdsp"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEBCLAP_EXACT_SMOOTHING=1) # as in the original's JUCE: a very small change of a parameter starts the ramp again, too
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(SRC "${ROOT}/src")
set(CHOWDSP "${ROOT}/modules/chowdsp_utils/modules")
set(BUNDLE "${CMAKE_BINARY_DIR}/chowkick.wclap")

# xsimd 10 has no WebAssembly, but SSE. Emscripten has these intrinsics on WebAssembly's 128 bit, as plain headers that
# wasi-sdk's clang takes as well. SSE4.1 is what the original is built for on Intel Macs.
set(SSE "${CIRCUIT_FORGE_ROOT}/.toolchains/emsdk-7.0.0/upstream/emscripten/system/include/compat")
foreach(header xmmintrin emmintrin pmmintrin tmmintrin smmintrin)
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/sse/${header}.h" CONTENT "#include \"${SSE}/${header}.h\"\n")
endforeach()

# patched(<file in modules/> <copy, below PATCHED> <old> <new>...): the libraries are of the time of JUCE 7. A few lines of them
# don't compile with JUCE 8 or for the web. They are changed in copies, which find the files beside them through the include path.
set(PATCHED "${CMAKE_BINARY_DIR}/patched")
function(patched from to)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ROOT}/modules/${from}")
    file(READ "${ROOT}/modules/${from}" text)
    math(EXPR last "${ARGC} - 1")
    if(ARGC GREATER 2)
        foreach(i RANGE 2 ${last} 2)
            math(EXPR j "${i} + 1")
            string(FIND "${text}" "${ARGV${i}}" position)
            if(position EQUAL -1)
                message(FATAL_ERROR "${from} has no \"${ARGV${i}}\"")
            endif()
            string(REPLACE "${ARGV${i}}" "${ARGV${j}}" text "${text}")
        endforeach()
    endif()
    set(before)
    if(EXISTS "${PATCHED}/${to}")
        file(READ "${PATCHED}/${to}" before)
    endif()
    if(NOT "${before}" STREQUAL "${text}")
        file(WRITE "${PATCHED}/${to}" "${text}")
    endif()
endfunction()

# Reading a line is from a gist without a licence in the original: wclap/shim/getline.h does it here
patched(tuning-library/include/Tunings.h tuning-library/Tunings.h)
patched(tuning-library/include/TuningsImpl.h tuning-library/TuningsImpl.h
    "#include <math.h>\n" "#include <math.h>\n#include \"getline.h\"\n"
    "// Thank you to: https://gist.github.com/josephwb/df09e3a71679461fc104\ninline std::istream &getlineEndingIndependent(std::istream &is, std::string &t)\n{" "#if 0\n{"
    "inline double locale_atof(" "#endif\ninline double locale_atof("
    # The original always takes the first repetition of the mapping and reads outside of the keys if the reference note isn't in it
    "    int posScale0 = 256 + k.middleNote;" "    int middleNote = k.middleNote;
    if (k.count > 0)
    {
        const int distance = k.tuningConstantNote - middleNote;
        middleNote += (distance / k.count - (distance % k.count < 0 ? 1 : 0)) * k.count;
    }
    int posScale0 = 256 + middleNote;"
    "k.tuningConstantNote - k.middleNote;" "k.tuningConstantNote - middleNote;"
    # and behind the scale if a key has a degree above it
    "                    thisRound = cm - 1;" "                    thisRound = cm - 1;
                    if (thisRound >= s.count)
                    {
                        rounds += thisRound / s.count;
                        thisRound %= s.count;
                    }")

# Reading the numbers of a version is from an answer on Stack Overflow in the original: shim/version_number.h does it here
set(NUMBERS chowdsp_utils/modules/plugin/chowdsp_version)
patched(${NUMBERS}/chowdsp_version.h chowdsp_version/chowdsp_version.h "Version/chowdsp_VersionDetail.h" "version_number.h")
patched(${NUMBERS}/chowdsp_version.cpp chowdsp_version/chowdsp_version.cpp)
patched(${NUMBERS}/Version/chowdsp_Version.h chowdsp_version/Version/chowdsp_Version.h "version_detail::stoi" "version_detail::firstNumberIn")
patched(${NUMBERS}/Version/chowdsp_Version.cpp chowdsp_version/Version/chowdsp_Version.cpp)
patched(${NUMBERS}/Version/chowdsp_VersionComparisons.h chowdsp_version/Version/chowdsp_VersionComparisons.h)

# So is joining strings when compiling. Nothing uses it: it isn't in the copy
set(STRINGS chowdsp_utils/modules/common/chowdsp_core/DataStructures/chowdsp_StringHelpers.h)
file(READ "${ROOT}/modules/${STRINGS}" text)
string(FIND "${text}" "#if (defined(__cplusplus)" begin)
string(FIND "${text}" "} // namespace chowdsp" end REVERSE)
math(EXPR length "${end} - ${begin}")
string(SUBSTRING "${text}" ${begin} ${length} joining)
patched(${STRINGS} chowdsp_core/DataStructures/chowdsp_StringHelpers.h "${joining}" "")

file(GLOB PRESETS "${ROOT}/res/presets/*.chowpreset")
set(RESOURCES ${PRESETS})
set(MODULES dsp/chowdsp_filters dsp/chowdsp_math dsp/chowdsp_dsp_data_structures plugin/chowdsp_parameters
    plugin/chowdsp_presets plugin/chowdsp_version)
set(AVAILABLE core simd math dsp_data_structures filters sources json listeners reflection parameters version presets plugin_base)
if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    list(APPEND RESOURCES "${ROOT}/res/gui.xml" "${ROOT}/res/cog-solid.svg")
    list(APPEND MODULES plugin/chowdsp_plugin_utils)
    list(APPEND AVAILABLE gui foleys plugin_utils)

    set(GUI chowdsp_utils/modules/gui/chowdsp_gui)
    set(WIDTH "juce::GlyphArrangement::getStringWidthInt")
    patched(${GUI}/chowdsp_gui.h chowdsp_gui/chowdsp_gui.h)
    patched(${GUI}/chowdsp_gui.cpp chowdsp_gui/chowdsp_gui.cpp)
    patched(${GUI}/InfoUtils/chowdsp_SystemInfo.h chowdsp_gui/InfoUtils/chowdsp_SystemInfo.h
        "#if JUCE_WINDOWS" "#if JUCE_WASM\n        return \"Web\";\n#elif JUCE_WINDOWS" "N/A" "WASM")
    patched(${GUI}/PluginComponents/chowdsp_InfoComp.h chowdsp_gui/PluginComponents/chowdsp_InfoComp.h)
    patched(${GUI}/PluginComponents/chowdsp_InfoComp.cpp chowdsp_gui/PluginComponents/chowdsp_InfoComp.cpp
        "g.getCurrentFont().getStringWidthFloat (totalStr)" "juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), totalStr)"
        "font.getStringWidth (text)" "${WIDTH} (font, text)")
    patched(${GUI}/PluginComponents/chowdsp_TitleComp.cpp chowdsp_gui/PluginComponents/chowdsp_TitleComp.cpp
        "curFont.getStringWidth (text)" "${WIDTH} (curFont, text)")
    patched(${GUI}/PluginComponents/chowdsp_TooltipComp.cpp chowdsp_gui/PluginComponents/chowdsp_TooltipComp.cpp
        "font.getStringWidth (whitespace)" "${WIDTH} (font, whitespace)" "font.getStringWidth (name + \": \")" "${WIDTH} (font, name + \": \")")
    patched(${GUI}/Presets/chowdsp_PresetsComp.cpp chowdsp_gui/Presets/chowdsp_PresetsComp.cpp # not used: WebPresetsComp.h asks instead
        "NativeMessageBox::showMessageBox (" "NativeMessageBox::showMessageBoxAsync (" "cannot be undone.\")" "cannot be undone.\", nullptr, nullptr)")
endif()
circuit_forge_binary_data(BINARY_DATA BinaryData ${RESOURCES})
list(TRANSFORM MODULES REPLACE "(.+)/(.+)" "${CHOWDSP}/\\1/\\2/\\2.cpp")
list(TRANSFORM MODULES REPLACE ".+/chowdsp_version/" "${PATCHED}/chowdsp_version/")
list(TRANSFORM AVAILABLE REPLACE "(.+)" "JUCE_MODULE_AVAILABLE_chowdsp_\\1=1")

file(GLOB DSP "${SRC}/dsp/*.cpp")
add_library(chowkick_processor OBJECT "${SRC}/ChowKick.cpp" "${SRC}/presets/PresetManager.cpp" ${DSP} ${MODULES} ${BINARY_DATA})
target_include_directories(chowkick_processor PUBLIC "${CMAKE_BINARY_DIR}/sse" "${CMAKE_CURRENT_LIST_DIR}/shim" "${PATCHED}"
    "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}"
    "${CHOWDSP}/common" "${CHOWDSP}/dsp" "${CHOWDSP}/gui" "${CHOWDSP}/plugin"
    "${ROOT}/modules/chowdsp_wdf/include" "${PATCHED}/tuning-library")
target_compile_definitions(chowkick_processor PUBLIC ${AVAILABLE}
    FOLEYS_SHOW_GUI_EDITOR_PALLETTE=0 FOLEYS_ENABLE_BINARY_DATA=1 FOLEYS_ENABLE_TOOLTIP_WINDOW=0
    __SSE__=1 __SSE2__=1 __SSE3__=1 __SSSE3__=1 __SSE4_1__=1)
target_compile_options(chowkick_processor PRIVATE -w)
target_link_libraries(chowkick_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    target_sources(chowkick_processor PRIVATE "${PATCHED}/chowdsp_gui/chowdsp_gui.cpp")
    target_include_directories(chowkick_processor BEFORE PUBLIC "${PATCHED}")
    target_include_directories(chowkick_processor PUBLIC "${CHOWDSP}/gui/chowdsp_gui" "${CHOWDSP}/gui/chowdsp_gui/PluginComponents"
        "${CHOWDSP}/gui/chowdsp_gui/Presets")
    target_compile_definitions(chowkick_processor PUBLIC JUCE_MODULE_AVAILABLE_foleys_gui_magic=1)
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    add_executable(chowkick_editor editor.cpp "${SRC}/gui/FilterViewer.cpp" "${SRC}/gui/PulseViewer.cpp" "${SRC}/gui/TuningMenu.cpp"
        "${SRC}/gui/SettingsButton.cpp" "${SRC}/gui/ModulatableSlider.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/foleys_gui_magic/foleys_gui_magic.cpp" ${WEB_FONTS})
    target_compile_options(chowkick_editor PRIVATE -w)
    target_link_libraries(chowkick_editor PRIVATE chowkick_processor)
    circuit_forge_editor(chowkick_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    target_compile_definitions(chowkick_processor PUBLIC CHOWKICK_HEADLESS=1)
    target_include_directories(chowkick_processor BEFORE PUBLIC "${CMAKE_CURRENT_LIST_DIR}/shim/headless")
    add_executable(chowkick_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(chowkick_module PRIVATE chowkick_processor)
    circuit_forge_module(chowkick_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET chowkick_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()
