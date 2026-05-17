cmake_minimum_required(VERSION 3.14.0)

option(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES "Enable VST 3 Plug-in Examples" OFF)
option(SMTG_ENABLE_VST3_HOSTING_EXAMPLES "Enable VST 3 Hosting Examples" OFF)

set(CMAKE_OSX_DEPLOYMENT_TARGET 10.13 CACHE STRING "")

set(vst3sdk_SOURCE_DIR "C:/VST_SDK/vst3sdk" CACHE PATH "Path to VST3 SDK")
if(NOT vst3sdk_SOURCE_DIR)
    message(FATAL_ERROR "Path to VST3 SDK is empty!")
endif()

project(formantfilter
    # This is your plug-in version number. Change it here only.
    # Version number symbols usable in C++ can be found in
    # source/version.h and ${PROJECT_BINARY_DIR}/projectversion.h.
    VERSION 1.0.0.0 
    DESCRIPTION "FormantFilter VST 3 Plug-in"
)

set(SMTG_VSTGUI_ROOT "${vst3sdk_SOURCE_DIR}")

add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

smtg_add_vst3plugin(formantfilter
    source/version.h
    source/cids.h
    source/entry.cpp
    source/dsp/dsp.h
    source/dsp/dsp.cpp
    source/dsp/formant_model.h
    source/dsp/formant_model.cpp
    source/dsp/parameters.h
    source/gui/formant_views.h
    source/gui/formant_views.cpp
    source/vst_processor/processor.h
    source/vst_processor/processor.cpp
    source/vst_controller/controller.h
    source/vst_controller/controller.cpp
)

#- VSTGUI Wanted ----
if(SMTG_ENABLE_VSTGUI_SUPPORT)
    target_sources(formantfilter
        PRIVATE
            resource/editor.uidesc
    )
    target_link_libraries(formantfilter
        PRIVATE
            vstgui_support
    )
    smtg_target_add_plugin_resources(formantfilter
        RESOURCES
            "resource/editor.uidesc"
    )
endif(SMTG_ENABLE_VSTGUI_SUPPORT)
# -------------------

smtg_target_add_plugin_snapshots (formantfilter
    RESOURCES
        resource/95CA603D44A357C6982D5E5706B76F8A_snapshot.png
        resource/95CA603D44A357C6982D5E5706B76F8A_snapshot_2.0x.png
)

target_link_libraries(formantfilter
    PRIVATE
        sdk
)

smtg_target_configure_version_file(formantfilter)

if(SMTG_MAC)
    smtg_target_set_bundle(formantfilter
        BUNDLE_IDENTIFIER net.mogesystem.formantfilter
        COMPANY_NAME "mogesystem"
    )
    smtg_target_set_debug_executable(formantfilter
        "/Applications/VST3PluginTestHost.app"
        "--pluginfolder;$(BUILT_PRODUCTS_DIR)"
    )
elseif(SMTG_WIN)
    target_sources(formantfilter PRIVATE 
        resource/win32resource.rc
    )
    if(MSVC)
        set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT formantfilter)

        smtg_target_set_debug_executable(formantfilter
            "$(ProgramW6432)/Steinberg/VST3PluginTestHost/VST3PluginTestHost.exe"
            "--pluginfolder \"$(OutDir)/\""
        )
    endif()
endif(SMTG_MAC)
