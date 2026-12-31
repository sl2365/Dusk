cmake_minimum_required(VERSION 3.25)
project(Dusk VERSION 1.34.4 LANGUAGES C CXX)

set(JUCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../_Tools/JUCE/_9.0.4")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 9.0.4 not found at: ${JUCE_DIR}")
endif()
add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_plugin(Dusk
    VERSION 1.34.4
    COMPANY_NAME "sl23"
    BUNDLE_ID "com.sl23.dusk"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_AUTO_MANIFEST FALSE
    PLUGIN_MANUFACTURER_CODE sl23
    PLUGIN_CODE dsk1
    FORMATS VST3
    VST3_CATEGORIES Fx Filter
    PRODUCT_NAME "Dusk")

set(ARTWORK_SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Resources/dusk_logo.png")
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.png")
    list(APPEND ARTWORK_SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.png")
    target_compile_definitions(Dusk PRIVATE DCA_HAS_BACKGROUND_PNG=1)
elseif(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.jpg")
    list(APPEND ARTWORK_SOURCES "${CMAKE_CURRENT_LIST_DIR}/../Resources/background.jpg")
    target_compile_definitions(Dusk PRIVATE DCA_HAS_BACKGROUND_JPG=1)
endif()
juce_add_binary_data(DuskResources SOURCES ${ARTWORK_SOURCES})

juce_generate_juce_header(Dusk)
target_sources(Dusk PRIVATE
    PluginProcessor.cpp PluginProcessor.h DuskDistortion.cpp DuskComb.cpp
    DuskFormant.cpp DuskPhaser.cpp DuskModal.cpp DuskSallenKey.cpp
    DuskDiodeLadder.cpp DuskSteinerParker.cpp DuskVactrolLpg.cpp
    DuskKorg35.cpp DuskSpectralBank.cpp
    PluginEditor.cpp PluginEditor.h MidiLearnIcon.h CompactRadioStyle.h
    ThemePalette.h ComponentThemeEditor.h ThemeBackdrop.h CentreDetent.h CentreDetentedSlider.h SmoothKnobTravel.h
    InterfaceStateLogic.h PresetStateCompatibility.h SequencerTargetOwnership.h
    DuskArchitectures.h DuskFilterTypes.h DuskSequencer.h SequencerTrigger.h DuskEnvelope.h)
target_compile_features(Dusk PRIVATE cxx_std_17)
target_compile_definitions(Dusk PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Dusk PRIVATE juce::juce_audio_utils DuskResources
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags
           juce::juce_recommended_lto_flags)
