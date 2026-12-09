// Biblioteca.h: guarda o acervo e faz as operacoes

#ifndef BIBLIOTECA_H
#define BIBLIOTECA_H

#include "Item.h"
#include <vector>

class Biblioteca {
    std::vector<std::unique_ptr<Item>> acervo;   // unique_ptr libera a memoria sozinho

public:
    void Adicionar(std::unique_ptr<Item> item) { acervo.push_back(std::move(item)); }
    void Remover(int i) { if (Valido(i)) acervo.erase(acervo.begin() + i); }
    void AlternarEmprestimo(int i) { if (Valido(i)) acervo[i]->SetEmprestado(!acervo[i]->EstaEmprestado()); }

    const Item* Get(int i) const { return Valido(i) ? acervo[i].get() : nullptr; }
    int Total() const { return static_cast<int>(acervo.size()); }
    int Emprestados() const;

    bool Salvar(const QString& arquivo) const;
    bool Carregar(const QString& arquivo);

private:
    bool Valido(int i) const { return i >= 0 && i < Total(); }
};

#endif
