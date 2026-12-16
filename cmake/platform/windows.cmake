# Windows: the parts of the build, the install and the package that only
# Windows has. cmake/platform/macos.cmake and linux.cmake define the same
# functions; the root CMakeLists.txt includes the one for the system.

# The app's folder in the install prefix.
set(IEC_APP_DIR .)
# Qt Widgets on Direct3D needs neither the shader compilers nor the software
# OpenGL. The Visual C++ runtime comes from InstallRequiredSystemLibraries.
set(IEC_DEPLOY_OPTIONS --no-compiler-runtime --no-system-d3d-compiler
    --no-system-dxc-compiler --no-opengl-sw)

# iec_platform_app(<target>): the executable's icon.
function(iec_platform_app target)
    set(IEC_ICO_PATH "${PROJECT_SOURCE_DIR}/resources/app/app.ico")
    configure_file("${PROJECT_SOURCE_DIR}/resources/app/app.rc.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/app.rc" @ONLY)
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated/app.rc")
endfunction()

# iec_add_bin_folder(<target>)
#
# After each link of <target>, copies it to <build>/bin with the Qt libraries
# and plugins it needs (windeployqt), so the copy starts without Qt's bin
# folder on PATH. The Visual C++ runtime is not copied.
function(iec_add_bin_folder target)
    set(bin_dir "${CMAKE_BINARY_DIR}/bin")
    if(NOT TARGET Qt6::windeployqt)
        message(WARNING "windeployqt was not found, so ${bin_dir} is not made.")
        return()
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${bin_dir}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${target}>" "${bin_dir}"
        COMMAND Qt6::windeployqt --no-compiler-runtime --verbose 0
            "${bin_dir}/$<TARGET_FILE_NAME:${target}>"
        COMMENT "Deploying ${target} to ${bin_dir}"
        VERBATIM)
endfunction()

# iec_platform_install(<target>): runs after Qt's deploy script. The Visual
# C++ runtime.
function(iec_platform_install target)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION bin)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT App)
    include(InstallRequiredSystemLibraries)
endfunction()

# iec_platform_package(<target>): the NSIS setup. A macro, so the variables
# reach include(CPack) in iec_add_package.
macro(iec_platform_package target)
    set(CPACK_GENERATOR NSIS)
    set(CPACK_PACKAGE_FILE_NAME "icon-email-check-${PROJECT_VERSION}-win64")
    set(CPACK_NSIS_PACKAGE_NAME "Icon Email Check")
    set(CPACK_NSIS_DISPLAY_NAME "Icon Email Check")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\${target}.exe")
    # One key for every version, so a new setup finds and removes the old
    # version, and the setup's script can read it.
    set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "Icon Email Check")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_URL_INFO_ABOUT "${PROJECT_HOMEPAGE_URL}")
    iec_add_nsis_finish_options(${target})
endmacro()

# The setup's icon, and two checkboxes on its last page: "Run Icon Email
# Check", and "Start Icon Email Check when I sign in". CPack has no hook for
# finish page options, so they go in with the icon code, which comes right
# before the pages; CPack then ignores CPACK_NSIS_MUI_ICON. The sign-in value
# goes in the per-user Run key, as the app's own setting writes it in
# src/platform/LoginItemWin.cpp; --hidden starts the app in the tray.
#
# The sign-in checkbox starts ticked on a first install, since a tray app is
# meant to run all the time, and keeps the installed version's choice on an
# upgrade. The old version's uninstaller removes the Run value before the new
# files go in, so IecReadStartAtSignIn reads it first, in .onInit.
#
# CPack's template uses Modern UI 1, which writes the last page into
# ioSpecial.ini before it calls the page's PRE function, so IecFinishPre sets
# the sign-in checkbox, Field 5, in that file.
# A macro, so the variables reach include(CPack) in the caller's scope.
macro(iec_add_nsis_finish_options target)
    file(TO_NATIVE_PATH "${PROJECT_SOURCE_DIR}/resources/app/app.ico" _iec_ico)
    set(_iec_nsis_code [=[
!define MUI_ICON "@ICO@"
!define MUI_UNICON "@ICO@"
!define MUI_FINISHPAGE_RUN ""
!define MUI_FINISHPAGE_RUN_TEXT "Run Icon Email Check"
!define MUI_FINISHPAGE_RUN_FUNCTION IecRun
!define MUI_FINISHPAGE_SHOWREADME ""
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Start Icon Email Check when I sign in"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION IecAutostart
Var IecStartAtSignIn
; Ticked on a first install, and on an upgrade of a version that started at sign-in.
Function IecReadStartAtSignIn
  Push $0
  StrCpy $IecStartAtSignIn 1
  ReadRegStr $0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Icon Email Check" "UninstallString"
  StrCmp $0 "" done
  StrCpy $IecStartAtSignIn 0
  ClearErrors
  ReadRegStr $0 HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "IconEmailCheck"
  IfErrors done
  StrCpy $IecStartAtSignIn 1
done:
  Pop $0
FunctionEnd
Function IecFinishPre
  !insertmacro INSTALLOPTIONS_WRITE "ioSpecial.ini" "Field 5" "State" $IecStartAtSignIn
FunctionEnd
Function IecAutostart
  WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "IconEmailCheck" '"$INSTDIR\bin\@EXE@.exe" --hidden'
FunctionEnd
; The setup runs elevated; Explorer starts the app as the signed-in user instead.
Function IecRun
  Exec '"$WINDIR\explorer.exe" "$INSTDIR\bin\@EXE@.exe"'
FunctionEnd
]=])
    string(REPLACE "@ICO@" "${_iec_ico}" _iec_nsis_code "${_iec_nsis_code}")
    string(REPLACE "@EXE@" "${target}" CPACK_NSIS_INSTALLER_MUI_ICON_CODE "${_iec_nsis_code}")
    # A running app holds its .exe open, and the setup could not replace it, so
    # the setup and the uninstaller end it first. The old version's uninstaller,
    # which the setup runs, may not, so the setup does it again before the files.
    # The app keeps nothing unsaved, so taskkill /F loses nothing. nsExec leaves
    # taskkill's exit code on the stack, which $0 takes.
    set(_iec_end_running [=[
  Push $0
  nsExec::Exec 'taskkill /F /IM @EXE@.exe'
  Pop $0
  Pop $0
]=])
    string(REPLACE "@EXE@" "${target}" _iec_end_running "${_iec_end_running}")
    # The Run value may point at an old folder, so it goes before the files.
    # The finish page writes it again; a silent install has no finish page, so
    # it writes the value here.
    string(CONCAT CPACK_NSIS_EXTRA_PREINSTALL_COMMANDS "${_iec_end_running}" [=[
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "IconEmailCheck"
  ${If} ${Silent}
  ${AndIf} $IecStartAtSignIn == 1
    Call IecAutostart
  ${EndIf}
]=])
    string(CONCAT CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS "${_iec_end_running}" [=[
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "IconEmailCheck"
]=])
    # CPack's NSIS template has no hook in .onInit or on the finish page, so
    # CPack gets a copy that calls IecReadStartAtSignIn and IecFinishPre.
    file(READ "${CMAKE_ROOT}/Modules/Internal/CPack/NSIS.template.in" _iec_template)
    set(_iec_oninit "Function .onInit\n")
    set(_iec_finish "!insertmacro MUI_PAGE_FINISH\n")
    foreach(_anchor IN ITEMS _iec_oninit _iec_finish)
        string(FIND "${_iec_template}" "${${_anchor}}" _pos)
        if(_pos EQUAL -1)
            message(FATAL_ERROR "CPack's NSIS template has no \"${${_anchor}}\"; update cmake/Install.cmake.")
        endif()
    endforeach()
    string(REPLACE "${_iec_oninit}" "${_iec_oninit}  Call IecReadStartAtSignIn\n" _iec_template "${_iec_template}")
    string(REPLACE "${_iec_finish}" "!define MUI_PAGE_CUSTOMFUNCTION_PRE IecFinishPre\n  ${_iec_finish}"
        _iec_template "${_iec_template}")
    file(WRITE "${PROJECT_BINARY_DIR}/cpack/NSIS.template.in" "${_iec_template}")
    list(PREPEND CMAKE_MODULE_PATH "${PROJECT_BINARY_DIR}/cpack")
    # Pass the NSIS code above through unchanged; without this CPack strips its quotes.
    set(CPACK_VERBATIM_VARIABLES ON)
endmacro()
