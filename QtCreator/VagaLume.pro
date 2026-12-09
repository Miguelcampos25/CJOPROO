# Projeto do Vaga-lume para o Qt Creator
# Abra este arquivo no Qt Creator (File > Open File or Project)

TEMPLATE = app
TARGET = VagaLume
CONFIG += c++17 console
CONFIG -= qt app_bundle

SOURCES += main.cpp

# caminho da Raylib (instalador do raylib.com no Windows)
RAYLIB = C:/raylib/raylib/src

win32 {
    INCLUDEPATH += $$RAYLIB
    LIBS += -L$$RAYLIB -lraylib -lopengl32 -lgdi32 -lwinmm
}

unix {
    LIBS += -lraylib -lGL -lm -lpthread -ldl -lX11
}
