QT += widgets

CONFIG += c++17

SOURCES += \
    histogram.cpp \
    imagetransform.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    histogram.h \
    imagetransform.h \
    mainwindow.h

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target