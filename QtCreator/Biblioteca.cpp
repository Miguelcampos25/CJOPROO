// Biblioteca.cpp: contagem e arquivo do acervo

#include "Biblioteca.h"
#include <QFile>
#include <QTextStream>

int Biblioteca::Emprestados() const {
    int n = 0;
    for (const auto& item : acervo)
        if (item->EstaEmprestado()) n++;
    return n;
}

// salva uma linha por item
bool Biblioteca::Salvar(const QString& arquivo) const {
    QFile f(arquivo);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream out(&f);
    for (const auto& item : acervo) out << item->ParaLinha() << "\n";
    return true;
}

// le o arquivo e recria os objetos
bool Biblioteca::Carregar(const QString& arquivo) {
    QFile f(arquivo);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
    acervo.clear();
    QTextStream in(&f);
    while (!in.atEnd()) {
        auto item = Item::DeLinha(in.readLine());
        if (item) acervo.push_back(std::move(item));
    }
    return true;
}
