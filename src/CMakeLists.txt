# The app's code, except main.cpp, is a static library, so the tests link it.
qt_add_library(iec_core STATIC
    App.cpp App.h
    Settings.cpp Settings.h
    SingleInstance.cpp SingleInstance.h
    accounts/Account.cpp accounts/Account.h
    accounts/SecretStore.cpp accounts/SecretStore.h
    mail/CheckResult.h
    mail/GmailApi.cpp mail/GmailApi.h
    mail/GmailChecker.cpp mail/GmailChecker.h
    mail/GoogleSignIn.cpp mail/GoogleSignIn.h
    mail/ImapChecker.cpp mail/ImapChecker.h
    mail/ImapProtocol.cpp mail/ImapProtocol.h
    mail/MailChecker.h
    mail/MailMonitor.cpp mail/MailMonitor.h
    mail/MimeHeaders.cpp mail/MimeHeaders.h
    mail/Network.cpp mail/Network.h
    platform/ActiveSpace.h
    platform/CurrentDesktop.h
    platform/Foreground.h
    platform/LoginItem.h
    platform/Notifier.h
    platform/Tray.h
    platform/TrayBadge.cpp platform/TrayBadge.h
    ui/AccountDialog.cpp ui/AccountDialog.h
    ui/DialogPlace.cpp ui/DialogPlace.h
    ui/MainWindow.cpp ui/MainWindow.h
    ui/UpdateNotifier.cpp ui/UpdateNotifier.h
)
target_include_directories(iec_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(iec_core PUBLIC Qt6::Widgets Qt6::Network Qt6::Svg qt6keychain shared::update_check)
target_compile_definitions(iec_core PUBLIC
    IEC_VERSION="${PROJECT_VERSION}"
    IEC_GOOGLE_CLIENT_SETTINGS=$<BOOL:${IEC_GOOGLE_CLIENT_SETTINGS}>)
# The built-in Google client, in the one file that reads it.
set_source_files_properties(Settings.cpp PROPERTIES COMPILE_DEFINITIONS
    "IEC_GOOGLE_CLIENT_ID=\"${IEC_GOOGLE_CLIENT_ID}\";IEC_GOOGLE_CLIENT_SECRET=\"${IEC_GOOGLE_CLIENT_SECRET}\"")
iec_set_warnings(iec_core)

# Each system's own code, in src/platform/: one file per system behind one
# header. macOS code is Objective-C++, built with ARC.
if(WIN32)
    target_sources(iec_core PRIVATE
        platform/ActiveSpaceNone.cpp platform/CurrentDesktopWin.cpp platform/ForegroundWin.cpp
        platform/LoginItemWin.cpp platform/NotifierQt.cpp platform/TrayQt.cpp)
    # Virtual desktops (COM) and the cloaked state of windows.
    target_link_libraries(iec_core PRIVATE Ole32 Dwmapi)
elseif(APPLE)
    set(mac_sources
        platform/ActiveSpaceMac.mm platform/LoginItemMac.mm platform/NotifierMac.mm platform/TrayMac.mm)
    target_sources(iec_core PRIVATE ${mac_sources} platform/CurrentDesktopNone.cpp platform/ForegroundNone.cpp)
    set_source_files_properties(${mac_sources} PROPERTIES COMPILE_OPTIONS -fobjc-arc)
    target_link_libraries(iec_core PRIVATE
        "-framework AppKit" "-framework ServiceManagement" "-framework UserNotifications")
else()
    target_sources(iec_core PRIVATE
        platform/ActiveSpaceNone.cpp platform/CurrentDesktopNone.cpp platform/ForegroundNone.cpp
        platform/LoginItemLinux.cpp platform/NotifierQt.cpp platform/TrayQt.cpp)
endif()

qt_add_resources(iec_core icons
    PREFIX /icons
    BASE "${PROJECT_SOURCE_DIR}/resources/icons"
    FILES
        "${PROJECT_SOURCE_DIR}/resources/icons/app.svg"
        "${PROJECT_SOURCE_DIR}/resources/icons/tray.svg"
        "${PROJECT_SOURCE_DIR}/resources/icons/tray-idle.svg"
        "${PROJECT_SOURCE_DIR}/resources/icons/tray-unread.svg"
        "${PROJECT_SOURCE_DIR}/resources/icons/tray-error.svg"
        "${PROJECT_SOURCE_DIR}/resources/icons/tray-mono.svg"
        "${PROJECT_SOURCE_DIR}/resources/icons/tray-mono-error.svg")

qt_add_executable(IconEmailCheck WIN32 MACOSX_BUNDLE main.cpp)
# The icon, and on macOS the bundle: cmake/platform/<system>.cmake.
iec_platform_app(IconEmailCheck)
target_link_libraries(IconEmailCheck PRIVATE iec_core)
iec_set_warnings(IconEmailCheck)
iec_add_bin_folder(IconEmailCheck)

# The install and the packages: cmake/Install.cmake.
iec_add_install(IconEmailCheck)
