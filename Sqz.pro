
QT       += core gui x11extras xml
#QT       += core gui network sql xml concurrent qml quick quickwidgets svg
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
#关闭编译警告提示 眼不见为净
CONFIG      += warn_off

#INCLUDEPATH += /opt/QtFluentWidgets/include/Fluent
#LIBS += -L/opt/QtFluentWidgets/lib -lQtFluentWidgets

VERSION = 1.0.4
DEFINES += APP_PRO_VERSION=\\\"$$VERSION\\\"

CONFIG(debug,debug|release){
    #debug专属配置
    TEMPLATE = app
    TARGET = SqzApp
    DEFINES += DEBUG_MODE
    message("Debug模式：生成可执行程序")
}else{
    #release 专属配置
    DEFINES += RELEASE_MODE
    TEMPLATE = lib
    CONFIG += shared create_pri #shared  staticlib
    CONFIG += plugin
    TARGET = Sqz
    DESTDIR = $$PWD/SqzLib
    message("Release模式：生成库文件,在当前目录SqzLib文件夹下")
}

OBJECTS_DIR     = $$OUT_PWD/obj
MOC_DIR         = $$OUT_PWD/moc
RCC_DIR         = $$OUT_PWD/rcc
UI_DIR          = $$OUT_PWD/ui

#LIBS += -lasound
INCLUDEPATH +=  $$PWD/Log \
                $$PWD/Core \
                $$PWD/Database \
                $$PWD/Utils/translator \
                $$PWD/Utils/utils \
                $$PWD/Utils/other \
                $$PWD/Utils/QHotkey \
                $$PWD/Widget \
                $$PWD/Config \
                $$PWD/NetWork \
                $$PWD/Business \
                $$PWD/Global \
                $$PWD/Net \
                $$PWD/Net/Base \
                $$PWD/Net/Channel \
                $$PWD/Net/Core \
                $$PWD/Net/Request \
                $$PWD/Net/Server

include(Business/Business.pri)
include(Config/Config.pri)
include(Core/Core.pri)
include(Widget/Widget.pri)
include(Database/Database.pri)
include(DataManager/DataManager.pri)
include(Log/Log.pri)
include(Style/Style.pri)
include(Utils/Utils.pri)
include(NetWork/NetWork.pri)
include(Global/Global.pri)
#include(Net/Net.pri)
include(Protocol/Protocol.pri)

SOURCES += \
    test/MenuBarTest.cpp \
    test/NavGlobalTest.cpp \
    test/SqzQuickTest.cpp \
    test/SqzServiceTest.cpp \
    test/SqzTest.cpp \
    test/TestModel.cpp \
    main.cpp \
    test/TreeWidgetTest.cpp \
    test/form.cpp

HEADERS += \
    test/MenuBarTest.h \
    test/NavGlobalTest.h \
    test/SqzQuickTest.h \
    test/SqzServiceTest.h \
    test/SqzTest.h \
    test/TestModel.h \
    test/TestWindow.h \
    test/TreeWidgetTest.h \
    test/form.h

FORMS += \
    test/SqzTest.ui \
    test/form.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

win32 {
#    QMAKE_CXXFLAGS += /utf-8
    LIBS += -ldbghelp
    DEFINES += SQZ_FRAMEWORK_BUILD_LIB
}

unix {
    QMAKE_CXXFLAGS += -Wall -Wextra
    QMAKE_LFLAGS += -rdynamic
    LIBS += -lX11 -lXext -lxcb

    QMAKE_POST_LINK += $$PWD/MakeRun.sh $$VERSION $$PWD

    QMAKE_CLEAN += \
        $$OBJECTS_DIR/* \
        $$MOC_DIR/* \
        $$RCC_DIR/* \
        $$UI_DIR/* \
        $$OUT_PWD/SqzAppConfig.json
    # 可选：强制UTF-8
    # QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

RESOURCES += \
    QML.qrc \
    image.qrc


DISTFILES += \
    NcpV2.json \
    README.md \
    SqzAppConfig.json \
    SqzData/translator/English.json \
    SqzData/translator/简体中文.json

#复制配置文件到输出目录

    config.files += $$PWD/SqzAppConfig.json \
                    $$PWD/NcpV2.json
    config.path = $$OUT_PWD
    COPIES += config

    translators.files += $$PWD/SqzData/translator
    translators.path = $$OUT_PWD/SqzData
    COPIES += translators




