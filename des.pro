TEMPLATE = app

CONFIG -= app_bundle
CONFIG -= qt
CONFIG += c++20

# SUMO path configuration
SUMO_HOME = $$(SUMO_HOME)
isEmpty(SUMO_HOME): SUMO_HOME = /home/sergiosvieira/Projects/sumo

INCLUDEPATH += $$PWD/lib/simcpp20/include \
        $$PWD/lib/spdlog/include \
        $$PWD/lib/argparse/include \
        $$SUMO_HOME/src

DEPENDPATH += $$PWD/lib/simcpp20/include \
        $$PWD/lib/spdlog/include \
        $$SUMO_HOME/src

LIBS += -L$$SUMO_HOME/bin -lsumocpp -larmadillo
QMAKE_LFLAGS += -Wl,-rpath,$$SUMO_HOME/bin

SOURCES += \
        main.cpp

HEADERS += \
    propagation-model.h \
    vehicle.h \
    network_5g_nr.h \
    sidelink_nr.h
