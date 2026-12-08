# Linux: the parts of the build, the install and the package that only Linux
# has. cmake/platform/windows.cmake and macos.cmake define the same functions;
# the root CMakeLists.txt includes the one for the system.

# The app with its own Qt in /opt/icon-email-check, and the files the desktop
# needs under /usr. A Qt of the system cannot then clash with the one the app
# was built against.
set(IEC_LINUX_DIR opt/icon-email-check)
set(IEC_APP_DIR "${IEC_LINUX_DIR}")
set(IEC_DEPLOY_OPTIONS)

# iec_platform_app(<target>): nothing on Linux.
function(iec_platform_app target)
endfunction()

# iec_add_bin_folder(<target>)
#
# After each link of <target>, copies the executable to <build>/bin. It finds
# Qt through its RPATH.
function(iec_add_bin_folder target)
    set(bin_dir "${CMAKE_BINARY_DIR}/bin")
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${bin_dir}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${target}>" "${bin_dir}"
        COMMENT "Copying ${target} to ${bin_dir}"
        VERBATIM)
endfunction()

# iec_platform_install(<target>): runs after Qt's deploy script. The desktop
# entry, the icon, and a link in /usr/bin.
function(iec_platform_install target)
    install(FILES "${PROJECT_SOURCE_DIR}/resources/linux/icon-email-check.desktop"
        DESTINATION usr/share/applications COMPONENT App)
    install(FILES "${PROJECT_SOURCE_DIR}/resources/icons/app.svg"
        DESTINATION usr/share/icons/hicolor/scalable/apps RENAME icon-email-check.svg COMPONENT App)
    install(CODE "
        file(MAKE_DIRECTORY \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/usr/bin\")
        file(CREATE_LINK ../../${IEC_LINUX_DIR}/bin/${target}
            \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/usr/bin/icon-email-check\" SYMBOLIC)
    " COMPONENT App)
endfunction()

# iec_platform_package(<target>): the .deb package. A macro, so the variables
# reach include(CPack) in iec_add_package.
macro(iec_platform_package target)
    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGING_INSTALL_PREFIX /)
    # CPack stages the package in a folder of this name. The .deb itself
    # gets Debian's name, icon-email-check_<version>_amd64.deb.
    set(CPACK_PACKAGE_FILE_NAME "icon-email-check-${PROJECT_VERSION}-linux")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_SECTION mail)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    # dpkg-shlibdeps finds the bundled Qt libraries here, and leaves them
    # out of the dependencies.
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS_PRIVATE_DIRS
        "${CMAKE_BINARY_DIR}/_CPack_Packages/Linux/DEB/${CPACK_PACKAGE_FILE_NAME}/${IEC_LINUX_DIR}/lib")
    # Qt loads OpenSSL at run time for TLS, so dpkg-shlibdeps cannot see it.
    # libsecret holds the passwords, through qtkeychain.
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libssl3t64 | libssl3")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "gnome-keyring | kwalletmanager")
endmacro()
