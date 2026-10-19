CMAKE_MINIMUM_REQUIRED (VERSION 3.16)

if(POLICY CMP0144)
    cmake_policy(SET CMP0144 NEW) # honour -DBOOST_ROOT when locating BoostConfig.cmake
endif()

PROJECT(pleview)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    SET(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
SET(CMAKE_AUTOMOC ON)
SET(CMAKE_AUTORCC ON)

# Builds against Qt6 if found, otherwise Qt5 (5.15 required).
# Force a version with -DQT_VERSION_MAJOR=5 or -DQT_VERSION_MAJOR=6.
if(QT_VERSION_MAJOR)
    find_package(QT NAMES Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)
else()
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Svg PrintSupport Concurrent Xml)
message(STATUS "Building against Qt ${QT_VERSION}")

# Boost is located via BOOST_ROOT or CMAKE_PREFIX_PATH given on the command line,
# e.g. -DBOOST_ROOT=C:/local/boost_1_85_0
find_package(Boost REQUIRED)
include_directories(${Boost_INCLUDE_DIRS})

# Optional HDF5 import format; point CMake at the library with -DHDF5_ROOT=...
option(PLEVIEW_WITH_HDF5 "Build the HDF5 import format (needs the HDF5 C library)" ON)
if(PLEVIEW_WITH_HDF5)
    find_package(HDF5 COMPONENTS C)
    if(HDF5_FOUND)
        message(STATUS "HDF5 import enabled (HDF5 ${HDF5_VERSION}: ${HDF5_C_LIBRARIES})")
    else()
        message(WARNING "HDF5 not found - building without HDF5 import. Set HDF5_ROOT, or pass -DPLEVIEW_WITH_HDF5=OFF to silence this.")
    endif()
endif()


INCLUDE_DIRECTORIES(
    ${pleview_SOURCE_DIR}/src
    ${pleview_SOURCE_DIR}/muparser/include
    ${pleview_SOURCE_DIR}/src/plugins/
    ${pleview_SOURCE_DIR}/voro
${pleview_SOURCE_DIR}/src/plugins/zeemanplugin
${pleview_SOURCE_DIR}/src/plugins/mapper
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter
${pleview_SOURCE_DIR}/src/plugins/simulator
${pleview_SOURCE_DIR}/src/plugins/comment
${pleview_SOURCE_DIR}/src/plugins/spikeremove
${pleview_SOURCE_DIR}/src/plugins/transformer
${pleview_SOURCE_DIR}/src/plugins/transpose
${pleview_SOURCE_DIR}/src/plugins/variabledef
${pleview_SOURCE_DIR}/src/plugins/differentiate
${pleview_SOURCE_DIR}/src/plugins/peakfinder
${pleview_SOURCE_DIR}/src/plugins/compareother
${pleview_SOURCE_DIR}/src/plugins/qdplugin
${pleview_SOURCE_DIR}/src/plugins/pointpicker
${pleview_SOURCE_DIR}/src/plugins/foldfilter
)

ADD_SUBDIRECTORY(qwt4pleview)
ADD_SUBDIRECTORY(muparser)

if(WIN32)
    # Windows has no system zlib: use the bundled copy
    ADD_SUBDIRECTORY(zlib)
    INCLUDE_DIRECTORIES(${pleview_SOURCE_DIR}/zlib/)
    SET(PLEVIEW_ZLIB zlib)
else()
    # Use the system zlib. A statically linked copy would, on Linux, also
    # replace the zlib functions used by system libraries such as libpng
    # (ELF symbol interposition), breaking PNG loading.
    find_package(ZLIB REQUIRED)
    SET(PLEVIEW_ZLIB ZLIB::ZLIB)
endif()

ADD_SUBDIRECTORY(voro)


SET(PLEVIEW_VERSION_MAJOR "0")
SET(PLEVIEW_VERSION_MINOR "20")
SET(PLEVIEW_VERSION "${PLEVIEW_VERSION_MAJOR}.${PLEVIEW_VERSION_MINOR}")
ADD_DEFINITIONS("-DPLEVIEW_VERSION=\"${PLEVIEW_VERSION}\"")

SET(MOC_HDRS
  ${pleview_SOURCE_DIR}/src/mainwindow.h
  ${pleview_SOURCE_DIR}/src/axis.h
  ${pleview_SOURCE_DIR}/src/model.h
  ${pleview_SOURCE_DIR}/src/parserwidget.h
  ${pleview_SOURCE_DIR}/src/plotwithmarker.h
  ${pleview_SOURCE_DIR}/src/mapwithmarker.h
  ${pleview_SOURCE_DIR}/src/configdialog.h
  ${pleview_SOURCE_DIR}/src/plugins.h
  ${pleview_SOURCE_DIR}/src/datafilters.h
  ${pleview_SOURCE_DIR}/src/plotaddonsgui.h
  ${pleview_SOURCE_DIR}/src/datafiltersgui.h
  ${pleview_SOURCE_DIR}/src/plotaddons.h
  ${pleview_SOURCE_DIR}/src/qtiocompressor.h
  ${pleview_SOURCE_DIR}/src/log.h
  ${pleview_SOURCE_DIR}/src/dataexport.h
  ${pleview_SOURCE_DIR}/src/variable.h
  ${pleview_SOURCE_DIR}/src/plotrangesmanager.h
  ${pleview_SOURCE_DIR}/src/axistransformation.h
)

SET(plugin_HDRS
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/nonlinleastsq.h
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/xsectionfitter.h
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/lmmin.h
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/variablewidget.h
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/sectionedcurve.h
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/signalmerger.h
${pleview_SOURCE_DIR}/src/plugins/transpose/transposefilter.h
${pleview_SOURCE_DIR}/src/plugins/simulator/simulatorplugin.h
${pleview_SOURCE_DIR}/src/plugins/variabledef/rangevariablefilter.h
${pleview_SOURCE_DIR}/src/plugins/comment/comment.h
${pleview_SOURCE_DIR}/src/plugins/peakfinder/peakfinder.h
${pleview_SOURCE_DIR}/src/plugins/plotcurveext.h
${pleview_SOURCE_DIR}/src/plugins/qdplugin/qdplugin.h
${pleview_SOURCE_DIR}/src/plugins/pointpicker/pointpicker.h
${pleview_SOURCE_DIR}/src/plugins/mapper/mapperplugin.h
${pleview_SOURCE_DIR}/src/plugins/curvegroup.h
${pleview_SOURCE_DIR}/src/plugins/transformer/spectrumtransformer.h
${pleview_SOURCE_DIR}/src/plugins/differentiate/differentiate.h
${pleview_SOURCE_DIR}/src/plugins/differentiate/differentialmodel.h
${pleview_SOURCE_DIR}/src/plugins/compareother/compareother.h
${pleview_SOURCE_DIR}/src/plugins/compareother/doublemapitem.h
${pleview_SOURCE_DIR}/src/plugins/spikeremove/spikeremove.h
${pleview_SOURCE_DIR}/src/plugins/foldfilter/foldfilter.h
${pleview_SOURCE_DIR}/src/plugins/parserxml.h
${pleview_SOURCE_DIR}/src/plugins/zeemanplugin/linleastsq.h
${pleview_SOURCE_DIR}/src/plugins/zeemanplugin/zeemanplugin.h
)


SET(Pleview_SRCS
  ${pleview_SOURCE_DIR}/src/mainwindow.cpp
  ${pleview_SOURCE_DIR}/src/axis.cpp
  ${pleview_SOURCE_DIR}/src/model.cpp
  ${pleview_SOURCE_DIR}/src/parserwidget.cpp
  ${pleview_SOURCE_DIR}/src/plotwithmarker.cpp
  ${pleview_SOURCE_DIR}/src/mapwithmarker.cpp
  ${pleview_SOURCE_DIR}/src/main.cpp
  ${pleview_SOURCE_DIR}/src/configdialog.cpp
  ${pleview_SOURCE_DIR}/src/plugins.cpp
  ${pleview_SOURCE_DIR}/src/plotaddons.cpp
  ${pleview_SOURCE_DIR}/src/datafilters.cpp
  ${pleview_SOURCE_DIR}/src/datafiltersgui.cpp
  ${pleview_SOURCE_DIR}/src/plotaddonsgui.cpp
  ${pleview_SOURCE_DIR}/src/qtiocompressor.cpp
  ${pleview_SOURCE_DIR}/src/dataexport.cpp
  ${pleview_SOURCE_DIR}/src/dataimport.cpp
  ${pleview_SOURCE_DIR}/src/dataimport_hamamatsu.cpp
  ${pleview_SOURCE_DIR}/src/dataimport_pumpprobe.cpp
  ${pleview_SOURCE_DIR}/src/log.cpp
  ${pleview_SOURCE_DIR}/src/pleview.cpp
  ${pleview_SOURCE_DIR}/src/variable.cpp
  ${pleview_SOURCE_DIR}/src/plotrangesmanager.cpp
  ${pleview_SOURCE_DIR}/src/axistransformation.cpp
  ${pleview_SOURCE_DIR}/src/vectorwidget.cpp
)


SET(plugin_SRCS
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/lmmin.cpp
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/sectionedcurve.cpp
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/signalmerger.cpp
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/variablewidget.cpp
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/nonlinleastsq.cpp
${pleview_SOURCE_DIR}/src/plugins/xsectionfitter/xsectionfitter.cpp
${pleview_SOURCE_DIR}/src/plugins/transpose/transposefilter.cpp
${pleview_SOURCE_DIR}/src/plugins/plotcurveext.cpp
${pleview_SOURCE_DIR}/src/plugins/simulator/simulatorplugin.cpp
${pleview_SOURCE_DIR}/src/plugins/curvegroup.cpp
${pleview_SOURCE_DIR}/src/plugins/variabledef/rangevariablefilter.cpp
${pleview_SOURCE_DIR}/src/plugins/comment/comment.cpp
${pleview_SOURCE_DIR}/src/plugins/peakfinder/peakfinder.cpp
${pleview_SOURCE_DIR}/src/plugins/qdplugin/qdplugin.cpp
${pleview_SOURCE_DIR}/src/plugins/parserxml.cpp
${pleview_SOURCE_DIR}/src/plugins/pointpicker/pointpicker.cpp
${pleview_SOURCE_DIR}/src/plugins/mapper/mapperplugin.cpp
${pleview_SOURCE_DIR}/src/plugins/transformer/spectrumtransformer.cpp
${pleview_SOURCE_DIR}/src/plugins/differentiate/differentialmodel.cpp
${pleview_SOURCE_DIR}/src/plugins/differentiate/differentiate.cpp
${pleview_SOURCE_DIR}/src/plugins/compareother/doublemapitem.cpp
${pleview_SOURCE_DIR}/src/plugins/compareother/compareother.cpp
${pleview_SOURCE_DIR}/src/plugins/spikeremove/spikeremove.cpp
${pleview_SOURCE_DIR}/src/plugins/foldfilter/foldfilter.cpp
${pleview_SOURCE_DIR}/src/plugins/zeemanplugin/zeemanplugin.cpp
${pleview_SOURCE_DIR}/src/plugins/zeemanplugin/linleastsq.cpp
)


SET(RC_SRCS ${pleview_SOURCE_DIR}/img/resources.qrc)

# The resource compiler's dependencies are not scanned, so list the icons explicitly
SET_SOURCE_FILES_PROPERTIES(${pleview_SOURCE_DIR}/img/pleview.rc PROPERTIES
    OBJECT_DEPENDS "${pleview_SOURCE_DIR}/img/pleview.ico;${pleview_SOURCE_DIR}/img/pleview_file.ico")
if(APPLE)
    # Application bundle: icon in Contents/Resources, Info.plist from install/
    SET(PLEVIEW_ICNS ${pleview_SOURCE_DIR}/img/pleview.icns)
    SET_SOURCE_FILES_PROPERTIES(${PLEVIEW_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()
ADD_EXECUTABLE(pleview WIN32 MACOSX_BUNDLE ${Pleview_SRCS} ${RC_SRCS} ${pleview_SOURCE_DIR}/img/pleview.rc ${PLEVIEW_ICNS} ${plugin_SRCS})
if(APPLE)
    SET_TARGET_PROPERTIES(pleview PROPERTIES
        OUTPUT_NAME PLEview
        MACOSX_BUNDLE_INFO_PLIST ${pleview_SOURCE_DIR}/install/Info.plist.in
        MACOSX_BUNDLE_BUNDLE_NAME PLEview
        MACOSX_BUNDLE_GUI_IDENTIFIER pl.edu.fuw.pleview
        MACOSX_BUNDLE_ICON_FILE pleview.icns
        MACOSX_BUNDLE_INFO_STRING "PLEview ${PLEVIEW_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PLEVIEW_VERSION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PLEVIEW_VERSION}
        MACOSX_BUNDLE_COPYRIGHT "Tomasz Kazimierczuk, GPL v2")
endif()
if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    # Qt6 defines both UNICODE and _UNICODE; _UNICODE would switch muParser to
    # wide strings, which PLEview does not use. Keep the Qt5 behaviour.
    qt_disable_unicode_defines(pleview)
    target_compile_definitions(pleview PRIVATE UNICODE)
endif()
TARGET_LINK_LIBRARIES(pleview Qt::Widgets Qt::Svg Qt::PrintSupport Qt::Concurrent Qt::Xml qwt4pleview muparser ${PLEVIEW_ZLIB} voro)
if(PLEVIEW_WITH_HDF5 AND HDF5_FOUND)
    target_sources(pleview PRIVATE ${pleview_SOURCE_DIR}/src/dataimport_hdf5.cpp)
    target_include_directories(pleview PRIVATE ${HDF5_C_INCLUDE_DIRS} ${HDF5_INCLUDE_DIRS})
    target_compile_definitions(pleview PRIVATE PLEVIEW_WITH_HDF5 ${HDF5_C_DEFINITIONS} ${HDF5_DEFINITIONS})
    TARGET_LINK_LIBRARIES(pleview ${HDF5_C_LIBRARIES})
endif()


#ADD_SUBDIRECTORY(src/plugins)


if(WIN32)
    INSTALL(TARGETS pleview DESTINATION .)
elseif(APPLE)
    INSTALL(TARGETS pleview BUNDLE DESTINATION .)
else()
    include(GNUInstallDirs)
    INSTALL(TARGETS pleview RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    INSTALL(FILES ${pleview_SOURCE_DIR}/install/pleview.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    INSTALL(FILES ${pleview_SOURCE_DIR}/img/logo.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/48x48/apps
            RENAME pleview.png)
endif()

if(WIN32 OR APPLE)
    # Directory of the Qt tools (windeployqt, macdeployqt)
    get_target_property(_qmake_executable Qt::qmake IMPORTED_LOCATION)
    if(NOT _qmake_executable)
        get_target_property(_qmake_executable Qt::qmake IMPORTED_LOCATION_RELEASE)
    endif()
    get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)
endif()



SET(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Application to visualize PLE-type data")
SET(CPACK_PACKAGE_VENDOR "Tomasz Kazimierczuk")
SET(CPACK_RESOURCE_FILE_LICENSE "${pleview_SOURCE_DIR}/Copyright.txt")
SET(CPACK_PACKAGE_VERSION_MAJOR ${PLEVIEW_VERSION_MAJOR})
SET(CPACK_PACKAGE_VERSION_MINOR ${PLEVIEW_VERSION_MINOR})
SET(CPACK_PACKAGE_VERSION_PATCH "0")
SET(CPACK_PACKAGE_INSTALL_DIRECTORY "pleview-${PLEVIEW_VERSION}")



IF(UNIX AND NOT APPLE)
    # DEB always; RPM too when rpmbuild is available
    SET(CPACK_GENERATOR "DEB")
    find_program(RPMBUILD_EXECUTABLE rpmbuild)
    if(RPMBUILD_EXECUTABLE)
        LIST(APPEND CPACK_GENERATOR "RPM")
    endif()
    SET(CPACK_PACKAGE_NAME "pleview")
    SET(CPACK_PACKAGE_CONTACT "Tomasz Kazimierczuk <Tomasz.Kazimierczuk@fuw.edu.pl>")
    SET(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/tkazimierczuk-fuw/pleview")
    SET(CPACK_STRIP_FILES TRUE)

    SET(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    SET(CPACK_DEBIAN_PACKAGE_SECTION "science")
    SET(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    # Qt platform plugins are loaded at run time, so dpkg-shlibdeps misses them
    if(QT_VERSION_MAJOR GREATER_EQUAL 6)
        SET(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
    endif()

    SET(CPACK_RPM_FILE_NAME RPM-DEFAULT)
    SET(CPACK_RPM_PACKAGE_LICENSE "GPLv2")
    SET(CPACK_RPM_PACKAGE_GROUP "Applications/Engineering")
    SET(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
        /usr/share/applications /usr/share/icons /usr/share/icons/hicolor
        /usr/share/icons/hicolor/48x48 /usr/share/icons/hicolor/48x48/apps)
ENDIF(UNIX AND NOT APPLE)


IF(APPLE)
    # Copy the Qt frameworks and plugins, and other non-system libraries such
    # as HDF5, into the installed bundle. macdeployqt changes the binaries, so
    # sign the result again (ad hoc), as Apple Silicon refuses unsigned code.
    find_program(MACDEPLOYQT_EXECUTABLE macdeployqt HINTS "${_qt_bin_dir}")
    if(NOT MACDEPLOYQT_EXECUTABLE)
        message(FATAL_ERROR "macdeployqt not found next to qmake (${_qt_bin_dir})")
    endif()
    INSTALL(CODE "
        set(_bundle \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/PLEview.app\")
        execute_process(COMMAND \"${MACDEPLOYQT_EXECUTABLE}\" \"\${_bundle}\" -always-overwrite
                        COMMAND_ERROR_IS_FATAL ANY)
        execute_process(COMMAND codesign --force --deep --sign - \"\${_bundle}\"
                        COMMAND_ERROR_IS_FATAL ANY)
        # In the disk image, offer a link to drag the application to
        if(\"\${_bundle}\" MATCHES \"/_CPack_Packages/\")
            execute_process(COMMAND ln -sfn /Applications \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/Applications\")
        endif()
    ")

    SET(CPACK_GENERATOR "DragNDrop")
    SET(CPACK_PACKAGE_FILE_NAME "PLEview-${PLEVIEW_VERSION}-macOS-${CMAKE_SYSTEM_PROCESSOR}")
    SET(CPACK_DMG_VOLUME_NAME "PLEview ${PLEVIEW_VERSION}")
    # The license agreement window needs tools removed from recent macOS
    SET(CPACK_DMG_SLA_USE_RESOURCE_FILE_LICENSE OFF)
ENDIF(APPLE)


IF(WIN32)
     # Copy the Qt runtime (DLLs and plugins) next to the installed executable
     find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")
     SET(_windeployqt_flags --release --no-translations --no-system-d3d-compiler --no-opengl-sw --no-compiler-runtime)
     if(QT_VERSION_MAJOR GREATER_EQUAL 6)
         LIST(APPEND _windeployqt_flags --no-system-dxc-compiler) # ~16 MB, not needed by a widgets app
     endif()
     STRING(REPLACE ";" " " _windeployqt_flags "${_windeployqt_flags}")
     INSTALL(CODE "execute_process(COMMAND \"${WINDEPLOYQT_EXECUTABLE}\" ${_windeployqt_flags} \"\${CMAKE_INSTALL_PREFIX}/pleview.exe\")")

     # HDF5 runtime, which windeployqt does not handle: hdf5.dll and the
     # compression libraries it may depend on, from the same directory
     if(PLEVIEW_WITH_HDF5 AND HDF5_FOUND)
         SET(_hdf5_dll "")
         foreach(_lib ${HDF5_C_LIBRARIES})
             if(TARGET ${_lib})
                 get_target_property(_hdf5_dll ${_lib} IMPORTED_LOCATION_RELEASE)
                 if(NOT _hdf5_dll)
                     get_target_property(_hdf5_dll ${_lib} IMPORTED_LOCATION)
                 endif()
             elseif(_lib MATCHES "hdf5\\.lib$")
                 get_filename_component(_lib_dir "${_lib}" DIRECTORY)
                 SET(_hdf5_dll "${_lib_dir}/../bin/hdf5.dll")
             endif()
         endforeach()
         if(_hdf5_dll MATCHES "\\.dll$" AND EXISTS "${_hdf5_dll}")
             get_filename_component(_hdf5_bin_dir "${_hdf5_dll}" DIRECTORY)
             SET(_hdf5_runtime "${_hdf5_dll}")
             foreach(_dep zlib.dll zlib1.dll szip.dll aec.dll libaec.dll)
                 if(EXISTS "${_hdf5_bin_dir}/${_dep}")
                     LIST(APPEND _hdf5_runtime "${_hdf5_bin_dir}/${_dep}")
                 endif()
             endforeach()
             INSTALL(FILES ${_hdf5_runtime} DESTINATION .)
         else()
             message(WARNING "HDF5 DLL not found; the installed package will lack HDF5 support files")
         endif()
     endif()

     # Ship the MSVC runtime DLLs next to pleview.exe, so that the Visual C++
     # Redistributable does not have to be installed separately
     SET(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ".")
     INCLUDE(InstallRequiredSystemLibraries)

    # Our path for customization of install procedure
    set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/install" ${CMAKE_MODULE_PATH})

    SET(CPACK_GENERATOR "NSIS;ZIP") # installer and a portable zip
    SET(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
    SET(CPACK_PACKAGE_EXECUTABLES "pleview;PLEview-${PLEVIEW_VERSION}")
    SET(CPACK_PACKAGE_ICON "${pleview_SOURCE_DIR}/img\\\\icon-installer.gif")
    SET (CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/img/icon-installer.ico")
    SET (CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/img/icon-uninstaller.ico")
    #SET (CPACK_PACKAGE_ICON "${CMAKE_CURRENT_SOURCE_DIR}/packaging/NSIS\\\\qpid-install-banner.bmp")

    # There is a bug in NSI that does not handle full unix paths properly. Make
    # sure there is at least one set of four (4) backlasshes.
    SET(CPACK_NSIS_INSTALLED_ICON_NAME "pleview.exe")
    SET(CPACK_NSIS_DISPLAY_NAME "PLEview ${PLEVIEW_VERSION}")
    SET(CPACK_NSIS_HELP_LINK "http:\\\\\\\\www.fuw.edu.pl/~tkaz/pleview")
    SET(CPACK_NSIS_URL_INFO_ABOUT "http:\\\\\\\\www.fuw.edu.pl/~tkaz/pleview")
    SET(CPACK_NSIS_CONTACT "Tomasz.Kazimierczuk@fuw.edu.pl")
    SET(CPACK_NSIS_MODIFY_PATH ON)
ENDIF(WIN32)
INCLUDE(CPack)

CONFIGURE_FILE(
  ${pleview_SOURCE_DIR}/install/NSIS.PleviewOptions.ini.in
  ${CMAKE_CURRENT_BINARY_DIR}/install/NSIS.PleviewOptions.ini
)
