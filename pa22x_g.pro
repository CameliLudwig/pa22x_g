QT       += core gui printsupport serialport opengl

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets network multimedia
CONFIG += c++17
#CONFIG += console

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS QCUSTOMPLOT_USE_OPENGL QT_MESSAGELOGCONTEXT
win32: LIBS += -lopengl32 -lglu32

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    app_config.cpp \
    evaluator.cpp \
    fft.cpp \
    imageview.cpp \
    inversion.cpp \
    logger.cpp \
    main.cpp \
    mtld/mtld.cpp \
    nnls.c \
    pa22x.cpp \
    pa22xclient.cpp \
    peimageview.cpp \
    qcustomplot/qcustomplot.cpp \
    ruler.cpp \
    sysserialport.cpp \
    xlsxhandle.cpp

HEADERS += \
    app_config.h \
    evaluator.h \
    export.h \
    fft.h \
    imageview.h \
    inversion.h \
    logger.h \
    mtld/mtld.h \
    ndtmath.h \
    nnls.h \
    pa22x.h \
    pa22xclient.h \
    peimageview.h \
    qcustomplot/qcustomplot.h \
    qtcompat.h \
    ruler.h \
    sysserialport.h \
    xlsxhandle.h

FORMS += \
    pa22x.ui


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

*g++* {
    QMAKE_CXXFLAGS += -std=c++17 -Wno-unused-variable -Wno-unused-parameter -Wno-unused-but-set-variable
}

*msvc* {
    QMAKE_CXXFLAGS_WARN_ON -= -w34100
}

RESOURCES += \
    resource.qrc \
    style.qrc

include($$PWD/QXlsx/QXlsx.pri)


# 注意：export.dll 只有 release 版本，debug 构建同样链接此 release 库
# （MSVC 下 debug/release CRT 混链可能产生告警，如遇问题需提供 debug 版 export 库）
win32:CONFIG(release, debug|release): LIBS += -L$$PWD/./ -lexport
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/./ -lexport

win32:contains(QT_ARCH, x86_64) {
    LIBS += -L$$PWD/./ -lDAM3000M_64
} else:win32 {
    LIBS += -L$$PWD/./ -lDAM3000M_32
}

win32 {
    CONFIG(debug, debug|release) {
        DEPLOY_DIR = $$OUT_PWD/debug
    } else {
        DEPLOY_DIR = $$OUT_PWD/release
    }
    #QMAKE_POST_LINK += $$quote(cmd /c copy /y \"$$PWD\\export.dll\" \"$$DEPLOY_DIR\\export.dll\") $$escape_expand(\\n\\t)
    #QMAKE_POST_LINK += $$quote(cmd /c copy /y \"$$PWD\\windeployqt\\0.txt\" \"$$DEPLOY_DIR\\0.txt\") $$escape_expand(\\n\\t)
}


