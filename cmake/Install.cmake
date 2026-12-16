# The install and the packages.
#
# `cmake --install <build> --component App --prefix <folder>` makes a
# self-contained app: Qt's deploy script copies the Qt libraries and plugins
# next to it. `cpack` in the build folder then makes the package: an NSIS setup
# on Windows, a disk image on macOS and a .deb package on Linux. The release
# workflow makes the macOS disk image with tools/package-macos.sh instead,
# after it signs the installed bundle.
#
# Every rule here is in the component App, and the package holds only that
# component. qtkeychain's own install rules, for its library and headers, stay
# out of it.
#
# What differs by system is in cmake/platform/<system>.cmake: IEC_APP_DIR,
# IEC_DEPLOY_OPTIONS, iec_platform_install() and iec_platform_package().

# iec_add_install(<target>)
function(iec_add_install target)
    set(app_dir "${IEC_APP_DIR}")

    install(TARGETS ${target}
        BUNDLE DESTINATION . COMPONENT App
        RUNTIME DESTINATION "${app_dir}/bin" COMPONENT App)
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" DESTINATION "${app_dir}" COMPONENT App)

    qt_generate_deploy_app_script(
        TARGET ${target}
        OUTPUT_SCRIPT deploy_script
        NO_TRANSLATIONS
        NO_UNSUPPORTED_PLATFORM_ERROR
        DEPLOY_TOOL_OPTIONS ${IEC_DEPLOY_OPTIONS})
    # Qt's deploy script copies into the install prefix. When the app's folder
    # is below it (Linux), the prefix points there while the script runs.
    # CPack sets DESTDIR for the .deb, so it goes into the prefix for that time.
    if(NOT app_dir STREQUAL ".")
        install(CODE "
            set(iec_install_prefix \"\${CMAKE_INSTALL_PREFIX}\")
            set(iec_destdir \"\$ENV{DESTDIR}\")
            set(CMAKE_INSTALL_PREFIX \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${app_dir}\")
            set(ENV{DESTDIR} \"\")
        " COMPONENT App)
    endif()
    install(SCRIPT "${deploy_script}" COMPONENT App)
    if(NOT app_dir STREQUAL ".")
        install(CODE "
            set(ENV{DESTDIR} \"\${iec_destdir}\")
            set(CMAKE_INSTALL_PREFIX \"\${iec_install_prefix}\")
        " COMPONENT App)
    endif()

    iec_platform_install(${target})

    iec_add_package(${target})
endfunction()

# The package, made by `cpack` in the build folder.
function(iec_add_package target)
    set(CPACK_PACKAGE_NAME icon-email-check)
    set(CPACK_PACKAGE_VENDOR rrgmc)
    set(CPACK_PACKAGE_CONTACT "rrgmc <https://github.com/rrgmc>")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
    set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "Icon Email Check")
    set(CPACK_PACKAGE_EXECUTABLES ${target} "Icon Email Check")
    set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
    # The component App only, in one package.
    set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};${PROJECT_NAME};App;/")

    iec_platform_package(${target})

    include(CPack)
endfunction()
