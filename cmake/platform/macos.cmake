# macOS: the parts of the build, the install and the package that only macOS
# has. cmake/platform/windows.cmake and linux.cmake define the same functions;
# the root CMakeLists.txt includes the one for the system.

# The app's folder in the install prefix.
set(IEC_APP_DIR .)
set(IEC_DEPLOY_OPTIONS)

# Qt 6.8's FindWrapOpenGL links the AGL framework, which Xcode 26 no longer
# ships. Nothing here uses AGL, so drop it.
if(TARGET WrapOpenGL::WrapOpenGL)
    get_target_property(_gl_libs WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
    list(FILTER _gl_libs EXCLUDE REGEX "AGL")
    set_target_properties(WrapOpenGL::WrapOpenGL PROPERTIES INTERFACE_LINK_LIBRARIES "${_gl_libs}")
endif()

# macOS keeps a list of the apps that may read each keychain entry. An ad hoc
# signature changes with every build, so macOS would ask again after each one.
# A certificate gives each build the same identity.
set(IEC_MACOS_SIGN_IDENTITY "$ENV{IEC_MACOS_SIGN_IDENTITY}" CACHE STRING
    "macOS: the certificate that signs the app bundle. Empty uses IEC_MACOS_DEFAULT_SIGN_IDENTITY when the keychain has it")
set(IEC_MACOS_DEFAULT_SIGN_IDENTITY "Apple Development: Rangel Reale (B6EDST9Q92)")
set(IEC_MACOS_SIGN_IDENTITY_USED "${IEC_MACOS_SIGN_IDENTITY}")
if(NOT IEC_MACOS_SIGN_IDENTITY_USED)
    execute_process(COMMAND security find-identity -v -p codesigning
        OUTPUT_VARIABLE _identities ERROR_QUIET)
    string(FIND "${_identities}" "\"${IEC_MACOS_DEFAULT_SIGN_IDENTITY}\"" _found)
    if(_found GREATER -1)
        set(IEC_MACOS_SIGN_IDENTITY_USED "${IEC_MACOS_DEFAULT_SIGN_IDENTITY}")
    endif()
endif()
if(IEC_MACOS_SIGN_IDENTITY_USED)
    message(STATUS "Signing the app bundle with ${IEC_MACOS_SIGN_IDENTITY_USED}")
else()
    message(STATUS "Signing the app bundle ad hoc")
endif()

# iec_platform_app(<target>): the bundle's icon and identifier. The Finder and
# keychain prompts show the icon, and the keychain and Login Items know the app
# by its identifier.
function(iec_platform_app target)
    set(bundle_icon "${PROJECT_SOURCE_DIR}/resources/app/app.icns")
    set_source_files_properties("${bundle_icon}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(${target} PRIVATE "${bundle_icon}")
    set_target_properties(${target} PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/cmake/Info.plist.in"
        MACOSX_BUNDLE_ICON_FILE app.icns
        MACOSX_BUNDLE_GUI_IDENTIFIER com.rrgmc.iconemailcheck
        MACOSX_BUNDLE_BUNDLE_NAME "Icon Email Check"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "Copyright (c) 2026 rrgmc")
endfunction()

# iec_add_bin_folder(<target>)
#
# After each link of <target>, copies the app bundle to <build>/bin and makes
# it self-contained with macdeployqt. With a certificate in
# IEC_MACOS_SIGN_IDENTITY_USED, both the built bundle and the copy are signed
# with it, so the keychain knows each build as the same app.
function(iec_add_bin_folder target)
    set(bin_dir "${CMAKE_BINARY_DIR}/bin")
    if(NOT TARGET Qt6::macdeployqt)
        message(WARNING "macdeployqt was not found, so ${bin_dir} is not made.")
        return()
    endif()
    set(bundle_dir "$<TARGET_FILE_DIR:${target}>/../..")
    set(bundle_name "$<TARGET_FILE_NAME:${target}>.app")
    set(sign_args)
    set(sign_built)
    if(IEC_MACOS_SIGN_IDENTITY_USED)
        set(sign_args "-codesign=${IEC_MACOS_SIGN_IDENTITY_USED}")
        set(sign_built COMMAND codesign --force --sign "${IEC_MACOS_SIGN_IDENTITY_USED}" "${bundle_dir}")
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        ${sign_built}
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${bin_dir}/${bundle_name}"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${bundle_dir}" "${bin_dir}/${bundle_name}"
        COMMAND Qt6::macdeployqt "${bin_dir}/${bundle_name}" -verbose=0 ${sign_args}
        COMMENT "Deploying ${target} to ${bin_dir}"
        VERBATIM)
endfunction()

# iec_platform_install(<target>): runs after Qt's deploy script.
#
# macdeployqt leaves the bundle's binaries unsigned, and macOS on Apple
# silicon does not start unsigned code. This comes last, since a file added
# after it would break the signature. The release workflow signs the
# installed bundle again with the Developer ID.
function(iec_platform_install target)
    set(IEC_MACOS_DISTRIBUTION_IDENTITY "" CACHE STRING
        "macOS: the certificate that signs the installed app, with the hardened runtime. Empty signs ad hoc")
    set(identity "${IEC_MACOS_DISTRIBUTION_IDENTITY}")
    if(NOT identity)
        set(identity -)
    endif()
    install(CODE "
        execute_process(
            COMMAND sh \"${PROJECT_SOURCE_DIR}/tools/sign-macos.sh\"
                \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${target}.app\" \"${identity}\"
            COMMAND_ERROR_IS_FATAL ANY)
    " COMPONENT App)
endfunction()

# iec_platform_package(<target>): the disk image. A macro, so the variables
# reach include(CPack) in iec_add_package.
macro(iec_platform_package target)
    set(CPACK_GENERATOR DragNDrop)
    set(CPACK_PACKAGE_FILE_NAME "icon-email-check-${PROJECT_VERSION}-macos")
    set(CPACK_DMG_VOLUME_NAME "Icon Email Check")
endmacro()
