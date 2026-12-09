// Sistema de Biblioteca - Miguel Teixeira Campos - CJOPROO
// main.cpp: abre a janela do sistema

#include <QApplication>
#include "JanelaPrincipal.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    JanelaPrincipal janela;
    janela.show();
    return app.exec();
}
