// Sistema de Biblioteca - Miguel Teixeira Campos - CJOPROO
// Item.h: classe base Item e as classes filhas Livro e Revista

#ifndef ITEM_H
#define ITEM_H

#include <QString>
#include <QStringList>
#include <memory>

// classe base abstrata de tudo que existe no acervo
class Item {
protected:
    QString titulo;
    QString autor;
    int ano;
    bool emprestado = false;

public:
    Item(const QString& t, const QString& a, int an) : titulo(t), autor(a), ano(an) {}
    virtual ~Item() = default;

    // cada filha diz o seu tipo e os seus detalhes (polimorfismo)
    virtual QString Tipo() const = 0;
    virtual QString Detalhes() const = 0;
    virtual QString Extra() const = 0;   // campo proprio de cada tipo, usado no arquivo

    QString GetTitulo() const { return titulo; }
    QString GetAutor() const { return autor; }
    int GetAno() const { return ano; }
    bool EstaEmprestado() const { return emprestado; }
    void SetEmprestado(bool e) { emprestado = e; }

    // linha do arquivo: tipo;titulo;autor;ano;extra;emprestado
    QString ParaLinha() const {
        return QStringList{ Tipo(), titulo, autor, QString::number(ano), Extra(), emprestado ? "1" : "0" }.join(';');
    }

    // cria o objeto certo a partir de uma linha do arquivo
    static std::unique_ptr<Item> DeLinha(const QString& linha);
};

// livro: tem numero de paginas
class Livro : public Item {
    int paginas;
public:
    Livro(const QString& t, const QString& a, int an, int p) : Item(t, a, an), paginas(p) {}
    QString Tipo() const override { return "Livro"; }
    QString Detalhes() const override { return QString("%1 paginas").arg(paginas); }
    QString Extra() const override { return QString::number(paginas); }
};

// revista: tem numero da edicao
class Revista : public Item {
    int edicao;
public:
    Revista(const QString& t, const QString& a, int an, int e) : Item(t, a, an), edicao(e) {}
    QString Tipo() const override { return "Revista"; }
    QString Detalhes() const override { return QString("Edicao n. %1").arg(edicao); }
    QString Extra() const override { return QString::number(edicao); }
};

inline std::unique_ptr<Item> Item::DeLinha(const QString& linha) {
    QStringList p = linha.split(';');
    if (p.size() < 6) return nullptr;
    std::unique_ptr<Item> item;
    if (p[0] == "Livro") item = std::make_unique<Livro>(p[1], p[2], p[3].toInt(), p[4].toInt());
    else if (p[0] == "Revista") item = std::make_unique<Revista>(p[1], p[2], p[3].toInt(), p[4].toInt());
    if (item) item->SetEmprestado(p[5] == "1");
    return item;
}

#endif
