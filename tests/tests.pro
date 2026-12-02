QT += core testlib
QT -= gui
CONFIG += c++11 testcase console
CONFIG -= app_bundle

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    test_fft.cpp \
    test_inversion.cpp \
    test_spectrum.cpp \
    ../fft.cpp \
    ../inversion.cpp \
    ../nnls.c

HEADERS += \
    ../fft.h \
    ../inversion.h \
    ../nnls.h \
    ../export.h \
    ../ndtmath.h

INCLUDEPATH += ..

*g++* {
    QMAKE_CXXFLAGS += -std=c++11 -Wno-unused-variable -Wno-unused-parameter
}

win32:CONFIG(release, debug|release): LIBS += -L$$PWD/../ -lexport
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/../ -lexport
