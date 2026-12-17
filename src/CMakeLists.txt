# Core library: everything that must work without a GUI (OCPP, database, REST, logging).
add_library(sleekocpp_core STATIC
    core/AppConfig.h
    core/AppConfig.cpp
    core/Logger.h
    core/Logger.cpp
    core/CentralSystem.h
    core/CentralSystem.cpp
    core/ChargePointCommands.h
    core/ChargePointCommands.cpp
    core/ChargePointModel.h
    core/ChargePointModel.cpp
    core/RestApi.h
    core/RestApi.cpp
    core/db/Database.h
    core/db/Database.cpp
    core/ocpp/OcppMessage.h
    core/ocpp/OcppMessage.cpp
    core/ocpp/ChargePointSession.h
    core/ocpp/ChargePointSession.cpp
    core/ocpp/OcppServer.h
    core/ocpp/OcppServer.cpp
)
target_include_directories(sleekocpp_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sleekocpp_core PUBLIC Qt6::Core Qt6::Network Qt6::WebSockets Qt6::Sql Qt6::HttpServer)

# Application executable: picks GUI or headless mode at startup.
add_executable(sleekocpp main.cpp)
target_link_libraries(sleekocpp PRIVATE sleekocpp_core)

# Application icon, compiled into the executable (window / Dock icon outside a .app bundle too).
set(ICON_DIR ${CMAKE_SOURCE_DIR}/assets/SleekOcpp.iconset)
qt_add_resources(sleekocpp icons PREFIX /icons
    BASE ${ICON_DIR}
    FILES ${ICON_DIR}/icon_16x16.png ${ICON_DIR}/icon_32x32.png ${ICON_DIR}/icon_128x128.png
          ${ICON_DIR}/icon_256x256.png ${ICON_DIR}/icon_512x512.png)

# Build SleekOCPP.app instead of a plain binary (used by packaging/macos.sh, then macdeployqt).
option(SLEEKOCPP_MACOS_BUNDLE "Build a macOS .app bundle" OFF)
if(APPLE AND SLEEKOCPP_MACOS_BUNDLE)
    # The .icns is built from the iconset with `iconutil -c icns` and committed (assets/).
    set(APP_ICNS ${CMAKE_SOURCE_DIR}/assets/SleekOcpp.icns)
    set_source_files_properties(${APP_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(sleekocpp PRIVATE ${APP_ICNS})
    set_target_properties(sleekocpp PROPERTIES
        OUTPUT_NAME SleekOCPP
        MACOSX_BUNDLE ON
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/packaging/Info.plist.in
        MACOSX_BUNDLE_ICON_FILE SleekOcpp.icns
        MACOSX_BUNDLE_COPYRIGHT "Copyright © Zaptec"
        MACOSX_BUNDLE_BUNDLE_NAME SleekOCPP
        MACOSX_BUNDLE_GUI_IDENTIFIER com.zaptec.sleekocpp
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION})
endif()

if(SLEEKOCPP_BUILD_GUI)
    add_library(sleekocpp_gui STATIC
        gui/MainWindow.h
        gui/MainWindow.cpp
        gui/ChargePointListWidget.h
        gui/ChargePointListWidget.cpp
        gui/ChargePointDetailWidget.h
        gui/ChargePointDetailWidget.cpp
        gui/ChargePointConfigurationWidget.h
        gui/ChargePointConfigurationWidget.cpp
        gui/ChargePointControlWidget.h
        gui/ChargePointControlWidget.cpp
        gui/MessagePruneDialog.h
        gui/MessagePruneDialog.cpp
        gui/TransactionsWidget.h
        gui/TransactionsWidget.cpp
        gui/Theme.h
        gui/Theme.cpp
        gui/WindowChrome.h
        gui/WindowChrome.cpp
    )
    target_include_directories(sleekocpp_gui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(sleekocpp_gui PUBLIC sleekocpp_core Qt6::Widgets)

    # Arrow images for the style sheet (12 px chevrons, 1x and 2x).
    file(GLOB THEME_IMAGES ${CMAKE_CURRENT_SOURCE_DIR}/gui/theme/*.png)
    qt_add_resources(sleekocpp_gui theme PREFIX /theme BASE ${CMAKE_CURRENT_SOURCE_DIR}/gui/theme FILES ${THEME_IMAGES})

    # Official Zaptec logo for the header, if present (assets/brand/zaptec-logo.svg or .png, from brand.zaptec.com).
    # Without it the header shows a labelled placeholder; the logo is never redrawn.
    file(GLOB BRAND_LOGO ${CMAKE_SOURCE_DIR}/assets/brand/zaptec-logo.svg ${CMAKE_SOURCE_DIR}/assets/brand/zaptec-logo.png)
    if(BRAND_LOGO)
        qt_add_resources(sleekocpp_gui brand PREFIX /brand BASE ${CMAKE_SOURCE_DIR}/assets/brand FILES ${BRAND_LOGO})
    endif()

    target_link_libraries(sleekocpp PRIVATE sleekocpp_gui)
    target_compile_definitions(sleekocpp PRIVATE SLEEKOCPP_HAS_GUI)
endif()
