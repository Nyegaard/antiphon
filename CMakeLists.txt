# SPDX-License-Identifier: AGPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)
project(Antiphon VERSION 0.1.0)

# Two choirs in one plugin. Neither is copied: parts/evensong and parts/throng are the two projects themselves, each at the commit written down here
# (see README.md for how to take over something new from them)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_property(GLOBAL PROPERTY USE_FOLDERS ON)
if(NOT WIN32)
    message(FATAL_ERROR "Only tried on Windows so far")
endif()

set(E ${CMAKE_SOURCE_DIR}/parts/evensong/Source)
set(T ${CMAKE_SOURCE_DIR}/parts/throng)

# --- shaders: Throng's five, and the picture of the two choirs
set(SHADER_OUT ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADER_OUT})
file(GLOB DXC_FOUND "C:/Program Files (x86)/Windows Kits/10/bin/10.*/x64/dxc.exe")
if(NOT DXC_FOUND)
    message(FATAL_ERROR "No dxc.exe: install the Windows 10 or 11 SDK")
endif()
list(SORT DXC_FOUND COMPARE NATURAL ORDER DESCENDING)
list(GET DXC_FOUND 0 DXC)
file(GLOB INCS ${T}/shared/*.hlsli ${T}/throng/*.hlsli)
foreach(from ${T}/throng/tg_mouth ${T}/throng/tg_sing ${T}/throng/tg_talk ${T}/throng/tg_look ${T}/throng/tg_view ${CMAKE_SOURCE_DIR}/antiphon/an_view)
    get_filename_component(name ${from} NAME)
    set(out ${SHADER_OUT}/${name}.h)
    add_custom_command(OUTPUT ${out} COMMAND ${DXC} -nologo -T cs_6_0 -E main -O3 -Vn g_${name} -Fh ${out} ${from}.hlsl DEPENDS ${from}.hlsl ${INCS} COMMENT "kernel ${name}" VERBATIM)
    list(APPEND KERNELS ${out})
endforeach()
add_custom_target(Antiphon_kernels DEPENDS ${KERNELS})

add_compile_options(/MP /wd4324)
add_compile_definitions(_CRT_SECURE_NO_WARNINGS)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

add_library(gpu STATIC ${T}/shared/Gpu.cpp)
juce_add_binary_data(ThrongThroats NAMESPACE throats HEADER_NAME ThrongThroats.h SOURCES ${T}/throng/throats.bin)

set(EVENSONG_ENGINE ${E}/Phones.cpp ${E}/Glottis.cpp ${E}/Engine.cpp ${E}/Script.cpp ${E}/Presets.cpp ${E}/Record.cpp)
set(EVENSONG ${E}/PluginProcessor.cpp ${E}/PluginEditor.cpp ${E}/Ui.cpp ${E}/Panels.cpp ${E}/Render.cpp ${EVENSONG_ENGINE})
set(THRONG ${T}/throng/Plugin.cpp ${T}/throng/Engine.cpp ${T}/shared/Ui.cpp)
set(OWN antiphon/Plugin.cpp antiphon/Window.cpp)

# Both grew out of one family and have a namespace called fam with other things in it: Evensong's gets another name in here. And a plugin has one way in, not three
set_source_files_properties(${EVENSONG_ENGINE} PROPERTIES COMPILE_OPTIONS "/O2;/fp:precise" COMPILE_DEFINITIONS "fam=fam_of_evensong")
set_source_files_properties(${E}/PluginEditor.cpp ${E}/Ui.cpp ${E}/Panels.cpp ${E}/Render.cpp PROPERTIES COMPILE_DEFINITIONS "fam=fam_of_evensong")
set_source_files_properties(${E}/PluginProcessor.cpp PROPERTIES COMPILE_DEFINITIONS "fam=fam_of_evensong;createPluginFilter=evensongByItself")
set_source_files_properties(${T}/throng/Plugin.cpp PROPERTIES COMPILE_DEFINITIONS "createPluginFilter=throngByItself")

juce_add_plugin(Antiphon
    COMPANY_NAME "Thousandfold" PRODUCT_NAME "Antiphon"
    PLUGIN_MANUFACTURER_CODE Thsf PLUGIN_CODE Anti
    FORMATS VST3 Standalone
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth)
target_sources(Antiphon PRIVATE ${OWN} ${EVENSONG} ${THRONG})
target_include_directories(Antiphon PRIVATE ${SHADER_OUT})
target_compile_definitions(Antiphon PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Antiphon PRIVATE gpu ThrongThroats juce::juce_audio_utils juce::juce_dsp juce::juce_opengl PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
add_dependencies(Antiphon Antiphon_kernels)

# --- pretend hosts: Throng's own, for what every plugin has to get right, and one that looks at how the two sing together
foreach(tool AntiphonHost:${T}/tools/Host.cpp Together:tools/Together.cpp)
    string(REPLACE ":" ";" pair ${tool})
    list(GET pair 0 name)
    string(REPLACE "${name}:" "" from ${tool})
    juce_add_console_app(${name} PRODUCT_NAME "${name}")
    target_sources(${name} PRIVATE ${from} ${OWN} ${EVENSONG} ${THRONG})
    target_include_directories(${name} PRIVATE ${SHADER_OUT} ${CMAKE_SOURCE_DIR})
    target_compile_definitions(${name} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Antiphon"
        PLUGIN_HEADER="antiphon/Window.h" PLUGIN_SPACE=an PLUGIN_SYNTH=1 PLUGIN_TITLE="Antiphon")
    target_link_libraries(${name} PRIVATE gpu ThrongThroats juce::juce_audio_utils juce::juce_dsp juce::juce_opengl PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    target_link_options(${name} PRIVATE /STACK:67108864)
    add_dependencies(${name} Antiphon_kernels)
endforeach()
